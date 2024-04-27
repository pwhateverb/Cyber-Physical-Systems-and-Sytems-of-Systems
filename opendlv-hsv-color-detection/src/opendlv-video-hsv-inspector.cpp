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

#include <opencv2/highgui/highgui.hpp>
#include <opencv2/imgproc/imgproc.hpp>

#include <cstdint>
#include <iostream>
#include <memory>
#include <mutex>

// Initialize global HSV thresholds for blue
cv::Scalar minBlue = cv::Scalar(100, 100, 16);
cv::Scalar maxBlue = cv::Scalar(130, 255, 130);

// Initialize global HSV thresholds for yellow
cv::Scalar minYellow = cv::Scalar(20, 98, 125);
cv::Scalar maxYellow = cv::Scalar(45, 232, 255);

using namespace cv;
using namespace std;

struct ConeData
{
    Point2f centroid;
    bool isBlue;
    double distance; // Distance from camera
};

bool compareDistance(const ConeData &cone1, const ConeData &cone2)
{
    return cone1.distance < cone2.distance;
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

            // Endless loop; end the program by pressing Ctrl-C.
            while (cv::waitKey(10))
            {
                cv::Mat img;

                // Don't wait for a notification of a new frame so that the sender can pause while we are still inspection
                // sharedMemory->wait();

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
                sharedMemory->unlock();

                cv::Mat imgHSV;
                cvtColor(img, imgHSV, cv::COLOR_BGR2HSV);

                cv::Mat maskBlue, maskYellow;
                cv::inRange(imgHSV, minBlue, maxBlue, maskBlue);
                cv::inRange(imgHSV, minYellow, maxYellow, maskYellow);

                cv::Mat imgColorSpace = maskBlue | maskYellow;
                // Setting the top half of the image to black
                int halfHeight = imgColorSpace.rows / 2;
                cv::Mat topHalf = imgColorSpace(cv::Rect(0, 0, imgColorSpace.cols, halfHeight));
                topHalf.setTo(cv::Scalar(0)); // Set all values in the top half to 0 (black)

                int car = imgColorSpace.rows / 5;
                cv::Mat carH = imgColorSpace(cv::Rect(0, imgColorSpace.rows - car, imgColorSpace.cols, car));
                carH.setTo(cv::Scalar(0));

                cv::Mat kernel5 = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(5, 5));
                cv::Mat kernel7 = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(7, 7));
                cv::Mat kernel8 = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(8, 8));

                cv::dilate(imgColorSpace, imgColorSpace, kernel8);
                cv::erode(imgColorSpace, imgColorSpace, kernel8);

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
                double minArea = 10;
                double maxArea = 1000;

                vector<ConeData> coneInfo;
                for (size_t i = 0; i < contours.size(); i++)
                {
                    double area = cv::contourArea(contours[i]);
                    std::vector<cv::Point> approx;
                    cv::approxPolyDP(contours[i], approx, cv::arcLength(contours[i], true) * 0.1, true);
                    // cout << "Cone Area: " << area << "size: " << approx.size() << endl;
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
                        int referencePointX = img.cols / 2;
                        int referencePointY = (img.rows / 4) * 3;
                        double distance = sqrt(pow(centroid.x - referencePointX, 2) + pow(centroid.y - referencePointY, 2));
                        coneInfo.push_back(ConeData{centroid, isBlue, distance});
                    }
                }
                sort(coneInfo.begin(), coneInfo.end(), compareDistance);
                for (const auto &cone : coneInfo)
                {
                    cout << "Centroid: " << cone.centroid << " Distance: " << cone.distance << " Color: " << cone.isBlue << endl;
                }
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
