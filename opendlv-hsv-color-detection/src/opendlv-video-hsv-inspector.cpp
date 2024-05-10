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

#include "cluon-complete.hpp"
#include "pid.hpp"
#include "angle-calculator.hpp"
#include "cone-data.hpp"

#include <opencv2/highgui/highgui.hpp>
#include <opencv2/imgproc/imgproc.hpp>

#include "opendlv-standard-message-set.hpp"

#include <cstdint>
#include <iostream>
#include <algorithm>
#include <memory>
#include <mutex>
#include <fstream>

// Initialize global HSV thresholds for blue
cv::Scalar minBlue = cv::Scalar(100, 100, 16);
cv::Scalar maxBlue = cv::Scalar(130, 255, 130);

// Initialize global HSV thresholds for yellow
cv::Scalar minYellow = cv::Scalar(20, 98, 125);
cv::Scalar maxYellow = cv::Scalar(45, 232, 255);

// Initalize global variables that change the execution of the program
bool showAllContours = false;
bool printInfo = true;
bool addLegend = true;
bool calculateTimeTaken = true;
bool plotGraph = false;

using namespace cv;
using namespace std;

bool compareDistance(const ConeData &cone1, const ConeData &cone2)
{
    return cone1.distance < cone2.distance;
}

// Function to calculate the radius from the area of a circle
int radiusFromArea(double area) {
    return static_cast<int>(std::sqrt(area / CV_PI));
}

void drawSizeLegend(cv::Mat& img, double minArea, double maxArea) {

    // Calculate the radii from the areas
    int minRadius = radiusFromArea(minArea);
    int maxRadius = radiusFromArea(maxArea);

    // Margins to keep the circles from the edge of the frame
    int margin = 30;

    // Ensure the circles will fit within the image dimensions
    if (maxRadius * 2 + margin > img.rows || maxRadius * 2 + margin > img.cols) {
        std::cout << "Circles might be too large for this image." << std::endl;
        return; // Stop drawing if the circles don't fit the image
    }

    // Calculate the center of the circles
    cv::Point center(margin + maxRadius, margin + maxRadius);

    // Draw the maxArea circle
    circle(img, center, maxRadius, Scalar(0, 255, 0), CV_FILLED);

    // Draw the minArea circle inside the maxArea circle
    circle(img, center, minRadius, Scalar(255, 0, 0), CV_FILLED);

    // Place text 
    cv::Point textCenter(margin, margin);
    putText(img, "minArea & maxArea", textCenter, cv::FONT_HERSHEY_SIMPLEX, 0.5, cv::Scalar(0, 0, 0), 1);
}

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
        if (commandlineArguments.count("plotGraph"))
        {
            plotGraph = true;
        }

        PID pid(1.0, 1.0, 1.0);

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
            auto onGroundSteeringRequest = [&gsr, &gsrMutex](cluon::data::Envelope &&env){
                // The envelope data structure provide further details, such as sampleTimePoint as shown in this test case:
                // https://github.com/chrberger/libcluon/blob/master/libcluon/testsuites/TestEnvelopeConverter.cpp#L31-L40
                std::lock_guard<std::mutex> lck(gsrMutex);
                gsr = cluon::extractMessage<opendlv::proxy::GroundSteeringRequest>(std::move(env));
            };

            od4.dataTrigger(opendlv::proxy::GroundSteeringRequest::ID(), onGroundSteeringRequest);

            // cv::namedWindow("Inspector", CV_WINDOW_AUTOSIZE);
            // int minH{0};
            // int maxH{179};
            // cvCreateTrackbar("Hue (min)", "Inspector", &minH, 179);
            // cvCreateTrackbar("Hue (max)", "Inspector", &maxH, 179);

            // int minS{0};
            // int maxS{66};
            // cvCreateTrackbar("Sat (min)", "Inspector", &minS, 255);
            // cvCreateTrackbar("Sat (max)", "Inspector", &maxS, 255);

            // int minV{21};
            // int maxV{255};
            // cvCreateTrackbar("Val (min)", "Inspector", &minV, 255);
            // cvCreateTrackbar("Val (max)", "Inspector", &maxV, 255);
            
            // Declare variables for time measurement and frame processing
            int frameCount = 0;
            double timeSum = 0.0;
            double averageTime = 0.0;

            // Endless loop; end the program by pressing Ctrl-C.
            while (cv::waitKey(10))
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

                //initialize HSV image
                cv::Mat imgHSV;
                cvtColor(img, imgHSV, cv::COLOR_BGR2HSV);

                //if we want to show all contours, we need to create a copy of the image
                cv::Mat imgAllContours; 
                imgAllContours = img.clone();

                //initialize masks for blue and yellow and apply them to the HSV image
                cv::Mat maskBlue, maskYellow;
                cv::inRange(imgHSV, minBlue, maxBlue, maskBlue);
                cv::inRange(imgHSV, minYellow, maxYellow, maskYellow);

                //combine the masks
                cv::Mat imgColorSpace = maskBlue | maskYellow;

                // Setting the top half of the image to black
                int halfHeight = imgColorSpace.rows / 2;
                cv::Mat topHalf = imgColorSpace(cv::Rect(0, 0, imgColorSpace.cols, halfHeight));
                topHalf.setTo(cv::Scalar(0)); // Set all values in the top half to 0 (black)

                // Setting the bottom of the image (where the car is) to black. 
                //(TODO: This is a good enough solution, to make it better, create a mask which traces the car in the frame and ignores any contours in that area.)
                int car = imgColorSpace.rows / 5;
                cv::Mat carH = imgColorSpace(cv::Rect(0, imgColorSpace.rows - car, imgColorSpace.cols, car));
                carH.setTo(cv::Scalar(0));

                // Morphological operations
                cv::Mat kernel5 = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(5, 5));
                cv::Mat kernel7 = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(7, 7));
                cv::Mat kernel8 = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(8, 8));

                // remove noise
                cv::dilate(imgColorSpace, imgColorSpace, kernel8);
                cv::erode(imgColorSpace, imgColorSpace, kernel8);
                
                // remove noise differently
                cv::erode(imgColorSpace, imgColorSpace, kernel5);
                cv::dilate(imgColorSpace, imgColorSpace, kernel7);

                // some experiments - will fine tune more

                // cv::Mat edges;
                // cv::Canny(imgColorSpace, edges, 50, 150);
                // cv::dilate(edges, edges, cv::Mat(), cv::Point(-1, -1), 2);

                // cv::Mat grayImage;
                // // cv::cvtColor(edges, grayImage, cv::COLOR_BGR2GRAY);
                // cv::GaussianBlur(grayImage, grayImage, cv::Size(5, 5), 0);
                // cv::adaptiveThreshold(grayImage, grayImage, 255, cv::ADAPTIVE_THRESH_GAUSSIAN_C, cv::THRESH_BINARY_INV, 11, 2);
                // cv::GaussianBlur(grayImage, grayImage, cv::Size(5, 5), 0);
                // cv::Mat kernel = cv::getStructuringElement(cv::MORPH_RECT, cv::Size(3, 3));
                // cv::morphologyEx(grayImage, grayImage, cv::MORPH_CLOSE, kernel);

                std::vector<std::vector<cv::Point>> contours;
                std::vector<cv::Vec4i> hierarchy;
                cv::findContours(imgColorSpace, contours, hierarchy, cv::RETR_TREE, cv::CHAIN_APPROX_TC89_L1);

                //initialize vector to store cone information
                vector<ConeData> coneInfo;

                //lower and upper bounds for contours to be considered as cones
                double minArea = 100;
                double maxArea = 1000;

                //add legend to the image
                if (addLegend)
                {
                    drawSizeLegend(img, minArea, maxArea);
                }
                int referencePointX = img.cols / 2;
                int referencePointY = (img.rows / 4) * 3;

                //iterate through all contours and draw bounding boxes if it passes the conditions
                for (size_t i = 0; i < contours.size(); i++)
                {
                    //calculate area and approxPolyDP
                    double area = cv::contourArea(contours[i]);
                    std::vector<cv::Point> approx;
                    cv::approxPolyDP(contours[i], approx, cv::arcLength(contours[i], true) * 0.1, true);

                    // cout << "Cone Area: " << area << "size: " << approx.size() << endl;

                    //draw bounding boxes if the area is within the range
                    if (area > minArea && area < maxArea && hierarchy[i][3] == -1 && approx.size() == 3)
                    {
                        Rect rect = boundingRect(contours[i]);
                        rectangle(img, rect.tl(), rect.br(), Scalar(0, 255, 0), 3);
                        Moments M = moments(contours[i]);
                        Point2f centroid = Point2f(static_cast<float>(M.m10 / M.m00), static_cast<float>(M.m01 / M.m00));
                        cv::Mat roi = imgColorSpace(rect); // roi should be extracted from imgColorSpace, not img
                        cv::Scalar color = cv::mean(roi);
                        double avgHue = color[0];
                        bool isBlue = false;
                        if (avgHue < 130 && avgHue > 90)
                        {
                            isBlue = true;
                        }
                        double distance = sqrt(pow(centroid.x - referencePointX, 2) + pow(centroid.y - referencePointY, 2));
                        coneInfo.push_back(ConeData{centroid, isBlue, distance});
                    }

                    //draw all contours if the flag is set
                    if (showAllContours)
                    {
                        Rect rectAllContours = boundingRect(contours[i]);
                        rectangle(imgAllContours, rectAllContours.tl(), rectAllContours.br(), Scalar(0, 255, 0), 3);
                    }
                    
                }

                //sort the cones by distance
                sort(coneInfo.begin(), coneInfo.end(), compareDistance);

                // Calculate the angle
                AngleCalculator angleCalc;
                double steeringWheelAngle;
                if (coneInfo.size() < 2) {
                    steeringWheelAngle = 0;
                    
                } else {
                    steeringWheelAngle = angleCalc.calculateAngle(coneInfo[0], coneInfo[1], referencePointX, referencePointY, pid);
                }
                
                if (printInfo) {
                    cout << sampleTimeStamp << ", " << steeringWheelAngle << ", " << gsr.groundSteering() << endl;
                }

                //open a window to show all contours if the flag is set
                if (showAllContours)
                {
                    cv::imshow("All Contours", imgAllContours);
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
                    if (frameCount == 10) {
                        averageTime = timeSum / 10; // average time in seconds
                        timeSum = 0; // Reset sum of times
                        frameCount = 0; // Reset frame counter
                    }

                    // Format the average time for display
                    double procTime = 1000.0 * averageTime; // Convert time to milliseconds
                    stringstream ss;
                    ss << "Proc. Time: " << fixed << setprecision(2) << procTime << " ms";

                    // Draw processing time on the image
                    cv::putText(img, ss.str(), Point(img.cols - 200 - margin, margin), FONT_HERSHEY_SIMPLEX, 0.5, Scalar(0, 0, 0), 1);

                    // Print processing time to console
                    /*if (printInfo) {
                        cout << ss.str() << endl;
                    }*/
                }

                if (plotGraph)
                {
                    // Add the data to the csv file (create if it doesn't exist)
                    ofstream csvFile;
                    csvFile.open("data.csv", ios::app);
                    csvFile << sampleTimeStamp << ", " << steeringWheelAngle << ", "  << endl;
                    csvFile.close();
                }

                //open the windows
                cv::imshow("Color-Space Image", imgColorSpace);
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
