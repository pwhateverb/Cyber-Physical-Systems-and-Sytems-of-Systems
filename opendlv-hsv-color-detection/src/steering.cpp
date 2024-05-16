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

// Initalize global variables that change the execution of the program
bool printInfo = true;
bool calculateTimeTaken = true;
bool plotGraph = false;

double frames = 0;
double accuracy = 0;
double e = 0;
double constant = 0;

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

            opendlv::proxy::AccelerationReading ar;
            std::mutex arMutex;
            auto onAccelerationReading = [&ar, &arMutex](cluon::data::Envelope &&env)
            {
                // The envelope data structure provide further details, such as sampleTimePoint as shown in this test case:
                // https://github.com/chrberger/libcluon/blob/master/libcluon/testsuites/TestEnvelopeConverter.cpp#L31-L40
                std::lock_guard<std::mutex> lck(arMutex);
                ar = cluon::extractMessage<opendlv::proxy::AccelerationReading>(std::move(env));
            };

            od4.dataTrigger(opendlv::proxy::GroundSteeringRequest::ID(), onGroundSteeringRequest);
            od4.dataTrigger(opendlv::proxy::AngularVelocityReading::ID(), onAngularVelocityReading);
            od4.dataTrigger(opendlv::proxy::AccelerationReading::ID(), onAccelerationReading);

            // Declare variables for time measurement and frame processing
            int frameCount = 0;
            double timeSum = 0.0;
            double averageTime = 0.0;

            // Endless loop; end the program by pressing Ctrl-C.
            while (od4.isRunning() && cv::waitKey(10))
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

                // initialize vector to store cone information
                vector<ConeData> blueConeInfo;
                vector<ConeData> yellowConeInfo;
                double minArea = 50;
                double maxArea = 2000;

                // Detect cones in the image
                ConeDetection coneDetection;
                coneDetection.detectCones(img, blueConeInfo, yellowConeInfo, minArea, maxArea);

                int referencePointX = img.cols / 2;
                int referencePointY = (img.rows / 4) * 3;

                // Calculate the angle
                AngleCalculator angleCalc;
                pair<double, char> p = angleCalc.calculateAngle(blueConeInfo, yellowConeInfo, referencePointX, referencePointY);
                double deviationAngle;
                deviationAngle = p.first;
                double steeringWheelAngle;
                steeringWheelAngle = deviationAngle * 0.0003 + avr.angularVelocityZ() * 0.003;

                if (steeringWheelAngle > 0.3)
                {
                    steeringWheelAngle = 0.24;
                }
                else if (steeringWheelAngle < -0.3)
                {
                    steeringWheelAngle = -0.24;
                }
                else if (steeringWheelAngle > 0.04 && steeringWheelAngle < 0.12)
                {
                    steeringWheelAngle = 0.075;
                }

                if (printInfo)
                {
                    if (gsr.groundSteering() >= 0 && gsr.groundSteering() <= 0)
                    {
                    }
                    else
                    {
                        frames = frames + 1.0;
                        double difference = std::abs((steeringWheelAngle - gsr.groundSteering()) / gsr.groundSteering()) * 100;

                        if (difference <= 25.0 && difference >= -25.0)
                        {
                            accuracy = accuracy + 1.0;
                        }
                        cout << "Accuracy: " << accuracy << "/" << frames << " = " << (accuracy / frames) * 100 << "%" << endl;
                    }
                }

                if (calculateTimeTaken)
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
                    /*
                    if (printInfo) {
                        cout << ss.str() << endl;
                    }
                    */
                }

                if (plotGraph)
                {
                    // Add the data to the csv file (create if it doesn't exist)
                    ofstream csvFile;
                    csvFile.open("data.csv", ios::app);
                    csvFile << sampleTimeStamp << ", " << steeringWheelAngle << ", " << endl;
                    csvFile.close();
                }
                cv::imshow(sharedMemory->name().c_str(), img);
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