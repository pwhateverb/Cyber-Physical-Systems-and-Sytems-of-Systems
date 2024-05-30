/*
 * Copyright (C) 2018  Christian Berger
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "angle-calculator.hpp"
#include "opendlv-standard-message-set.hpp"
#include "cluon-complete.hpp"
#include "cone-detection.hpp"

// Set the flags to false by default
bool printAccuracy = false;
bool getPerformance = false;
bool plotGraph = false;

// Declare variables for the accuracy of the steering wheel angle
double frames = 0;
double accuracy = 0;

int32_t main(int32_t argc, char **argv)
{
    int32_t retCode{1};
    auto commandlineArguments = cluon::getCommandlineArguments(argc, argv);
    if ((0 == commandlineArguments.count("name")) ||
        (0 == commandlineArguments.count("width")) ||
        (0 == commandlineArguments.count("height")))
    {
        std::cerr << argv[0] << " attaches to a shared memory area containing an ARGB image and transform it to HSV color space for inspection." << std::endl;
        std::cerr << "Usage:   " << argv[0] << " --name=<name of shared memory area> --width=<W> --height=<H>" << std::endl;
        std::cerr << "         --name:   name of the shared memory area to attach" << std::endl;
        std::cerr << "         --width:  width of the frame" << std::endl;
        std::cerr << "         --height: height of the frame" << std::endl;
        std::cerr << "Example: " << argv[0] << " --name=img.argb --width=640 --height=480" << std::endl;
    }
    else
    {
        const std::string NAME{commandlineArguments["name"]};
        const uint32_t WIDTH{static_cast<uint32_t>(std::stoi(commandlineArguments["width"]))};
        const uint32_t HEIGHT{static_cast<uint32_t>(std::stoi(commandlineArguments["height"]))};
        const bool VERBOSE{commandlineArguments.count("verbose") != 0};

        // Check if the user has set any flags for the program
        if (commandlineArguments.count("printAccuracy"))
        {
            printAccuracy = true;
        }
        if (commandlineArguments.count("getPerformance"))
        {
            getPerformance = true;
        }
        if (commandlineArguments.count("plotGraph"))
        {
            plotGraph = true;
        }

        // Attach to the shared memory.
        std::unique_ptr<cluon::SharedMemory> sharedMemory{new cluon::SharedMemory{NAME}};
        if (sharedMemory && sharedMemory->valid())
        {
            std::clog << argv[0] << ": Attached to shared memory '" << sharedMemory->name() << " (" << sharedMemory->size() << " bytes)." << std::endl;

            // Create an OpenCV image header using the data in the shared memory.
            IplImage *iplimage{nullptr};
            CvSize size;
            size.width = WIDTH;
            size.height = HEIGHT;

            iplimage = cvCreateImageHeader(size, IPL_DEPTH_8U, 4 /* four channels: ARGB */);
            sharedMemory->lock();
            {
                iplimage->imageData = sharedMemory->data();
                iplimage->imageDataOrigin = iplimage->imageData;
            }
            sharedMemory->unlock();

            cluon::OD4Session od4{static_cast<uint16_t>(std::stoi(commandlineArguments["cid"]))};

            opendlv::proxy::GroundSteeringRequest gsr;
            std::mutex gsrMutex;
            auto onGroundSteeringRequest = [&gsr, &gsrMutex](cluon::data::Envelope &&env)
            {
                // The envelope data structure provide further details, such as sampleTimePoint as shown in this test case:
                // https://github.com/chrberger/libcluon/blob/master/libcluon/testsuites/TestEnvelopeConverter.cpp#L31-L40
                std::lock_guard<std::mutex> lck(gsrMutex);
                gsr = cluon::extractMessage<opendlv::proxy::GroundSteeringRequest>(std::move(env));
            };

            opendlv::proxy::AngularVelocityReading avr;
            std::mutex avrMutex;
            auto onAngularVelocityReading = [&avr, &avrMutex](cluon::data::Envelope &&env)
            {
                // The envelope data structure provide further details, such as sampleTimePoint as shown in this test case:
                // https://github.com/chrberger/libcluon/blob/master/libcluon/testsuites/TestEnvelopeConverter.cpp#L31-L40
                std::lock_guard<std::mutex> lck(avrMutex);
                avr = cluon::extractMessage<opendlv::proxy::AngularVelocityReading>(std::move(env));
            };

            od4.dataTrigger(opendlv::proxy::GroundSteeringRequest::ID(), onGroundSteeringRequest);
            od4.dataTrigger(opendlv::proxy::AngularVelocityReading::ID(), onAngularVelocityReading);

            // Declare variables for time measurement and frame processing
            int frameCount = 0;
            double timeSum = 0.0;
            double averageTime = 0.0;

            // Endless loop; end the program by pressing Ctrl-C.
            // Waits for 10 ms to allow the cone detection to be visible when running the program
            while (od4.isRunning() && sharedMemory->valid())
            {
                cv::Mat img;

                // Don't wait for a notification of a new frame so that the sender can pause while we are still inspection
                sharedMemory->wait();

                // Start time measurement
                double t = (double)cv::getTickCount();

                // Lock the shared memory.
                sharedMemory->lock();
                {
                    // Copy image into cvMat structure.
                    // Be aware of that any code between lock/unlock is blocking
                    // the camera to provide the next frame. Thus, any
                    // computationally heavy algorithms should be placed outside
                    // lock/unlock.
                    img = cv::cvarrToMat(iplimage);
                }
                int64_t sampleTimeStamp = cluon::time::toMicroseconds(sharedMemory->getTimeStamp().second);
                sharedMemory->unlock();

                // Initialize vector to store cone information
                vector<ConeData> blueConeInfo;
                vector<ConeData> yellowConeInfo;
                double minArea = 50;
                double maxArea = 2000;

                // Detect cones in the image
                ConeDetection coneDetection;
                coneDetection.detectCones(img, blueConeInfo, yellowConeInfo, minArea, maxArea, VERBOSE);

                int referencePointX = img.cols / 2;
                int referencePointY = (img.rows / 4) * 3;

                // Calculate the angle of the deviation based on the detected cones
                AngleCalculator angleCalc;
                double steeringWheelAngle = angleCalc.calculateAngle(blueConeInfo, yellowConeInfo, referencePointX, referencePointY, avr.angularVelocityZ());

                // Print the accuracy of the steering wheel angle
                if (printAccuracy)
                {
                    double gsrSteering = gsr.groundSteering();

                    // If the ground steering is 0, don't count it as a frame
                    if (gsrSteering >= 0 && gsrSteering <= 0)
                    {
                    }
                    else
                    {
                        // Count the number of frames
                        frames = frames + 1.0;

                        // Check if the steering wheel angle is within 25% of the ground steering
                        if (gsrSteering < 0)
                        {
                            if (steeringWheelAngle >= 1.25 * gsrSteering && steeringWheelAngle <= 0.75 * gsrSteering)
                            {
                                accuracy = accuracy + 1.0;
                            }
                        }
                        else
                        {
                            if (steeringWheelAngle <= 1.25 * gsrSteering && steeringWheelAngle >= 0.75 * gsrSteering)
                            {
                                accuracy = accuracy + 1.0;
                            }
                        }

                        // Print the accuracy of the steering wheel angle
                        cout << "Accuracy: " << accuracy << "/" << frames << " = " << (accuracy / frames) * 100 << "%" << endl;
                    }
                }

                // cout << "group_05;" << sampleTimeStamp << ";" << steeringWheelAngle << endl;

                // Display the average processing time
                if (getPerformance)
                {
                    // Overlay processing time
                    int margin = 30;

                    // Stop time measurement
                    t = ((double)cv::getTickCount() - t) / cv::getTickFrequency();
                    timeSum += t;
                    frameCount++;

                    // Every 10 frames, calculate the average processing time
                    if (frameCount == 10)
                    {
                        averageTime = timeSum / 10; // average time in seconds
                        timeSum = 0;                // Reset sum of times
                        frameCount = 0;             // Reset frame counter
                    }

                    // Format the average time for display
                    double procTime = 1000.0 * averageTime; // Convert time to milliseconds
                    stringstream ss;
                    ss << "Proc. Time: " << fixed << setprecision(2) << procTime << " ms";

                    // Draw processing time on the image
                    cv::putText(img, ss.str(), Point(img.cols - 200 - margin, margin), FONT_HERSHEY_SIMPLEX, 0.5, Scalar(0, 0, 0), 1);

                    // Print processing time to console
                    cout << ss.str() << endl;
                }

                // Plot a graph of the steering wheel angle
                if (plotGraph)
                {
                    int video = 0;
                    if (commandlineArguments.count("video"))
                    {
                        video = std::stoi(commandlineArguments["video"]);
                    }
                    // Add the data to the csv file (create if it doesn't exist)
                    ofstream csvFile;
                    csvFile.open("../../host/data" + std::to_string(video) + ".csv", std::ios::app);
                    csvFile << sampleTimeStamp << ", " << steeringWheelAngle << ", " << endl;
                    csvFile.close();
                }

                if (VERBOSE)
                {
                    cv::imshow(sharedMemory->name().c_str(), img);
                    cv::waitKey(1);
                }
            }
            if (nullptr != iplimage)
            {
                cvReleaseImageHeader(&iplimage);
            }
        }
        retCode = 0;
    }
    return retCode;
}