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
#include "cone-detection.hpp"
#include "cluon-complete.hpp"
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
bool addLegend = true;

using namespace cv;
using namespace std;

bool compareDistance(const ConeData &cone1, const ConeData &cone2)
{
    return cone1.distance < cone2.distance;
}

// Function to calculate the radius from the area of a circle
int radiusFromArea(double area)
{
    return static_cast<int>(std::sqrt(area / CV_PI));
}

void drawSizeLegend(cv::Mat &img, double minArea, double maxArea)
{

    // Calculate the radii from the areas
    int minRadius = radiusFromArea(minArea);
    int maxRadius = radiusFromArea(maxArea);

    // Margins to keep the circles from the edge of the frame
    int margin = 30;

    // Ensure the circles will fit within the image dimensions
    if (maxRadius * 2 + margin > img.rows || maxRadius * 2 + margin > img.cols)
    {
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

void processCones(const cv::Mat &mask, cv::Mat &img, std::vector<ConeData> &coneInfo, double minArea, double maxArea, bool isBlue)
{

    cv::Mat processedMask = mask.clone();
    // Setting the top half of the image to black
    int halfHeight = processedMask.rows / 2;
    cv::Mat topHalf = processedMask(cv::Rect(0, 0, processedMask.cols, halfHeight));
    topHalf.setTo(cv::Scalar(0)); // Set all values in the top half to 0 (black)

    // Setting the bottom of the image (where the car is) to black.
    //(TODO: This is a good enough solution, to make it better, create a mask which traces the car in the frame and ignores any contours in that area.)
    int car = processedMask.rows / 5;
    cv::Mat carH = processedMask(cv::Rect(0, processedMask.rows - car, processedMask.cols, car));
    carH.setTo(cv::Scalar(0));

    // Morphological operations
    cv::Mat kernel5 = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(5, 5));
    cv::Mat kernel7 = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(7, 7));
    cv::Mat kernel8 = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(8, 8));
    cv::dilate(processedMask, processedMask, kernel8);
    cv::erode(processedMask, processedMask, kernel8);
    cv::erode(processedMask, processedMask, kernel5);
    cv::dilate(processedMask, processedMask, kernel7);

    std::vector<std::vector<cv::Point>> contours;
    std::vector<cv::Vec4i> hierarchy;
    cv::findContours(processedMask, contours, hierarchy, cv::RETR_TREE, cv::CHAIN_APPROX_TC89_L1);

    for (size_t i = 0; i < contours.size(); ++i)
    {
        double area = cv::contourArea(contours[i]);
        std::vector<cv::Point> approx;
        cv::approxPolyDP(contours[i], approx, cv::arcLength(contours[i], true) * 0.1, true);

        if (area > minArea && area < maxArea && hierarchy[i][3] == -1 && approx.size() == 3)
        {
            cv::Rect rect = cv::boundingRect(contours[i]);
            cv::Moments M = cv::moments(contours[i]);
            cv::Point2f centroid(static_cast<float>(M.m10 / M.m00), static_cast<float>(M.m01 / M.m00));
            cv::Mat roi = processedMask(rect);
            cv::Scalar color = cv::mean(roi);
            double avgHue = color[0];

            cv::Scalar rectColor = isBlue ? cv::Scalar(0, 0, 255) : cv::Scalar(0, 255, 0);
            cv::rectangle(img, rect.tl(), rect.br(), rectColor, 3);

            int referencePointX = img.cols / 2;
            int referencePointY = (img.rows / 4) * 3;

            double distance = std::sqrt(std::pow(centroid.x - referencePointX, 2) + std::pow(centroid.y - referencePointY, 2));
            coneInfo.push_back(ConeData{centroid, distance});
        }

        if (showAllContours)
        {
            cv::Rect rectAllContours = cv::boundingRect(contours[i]);
            cv::rectangle(img, rectAllContours.tl(), rectAllContours.br(), cv::Scalar(0, 255, 0), 3);
        }
    }
}

void ConeDetection::detectCones(cv::Mat &img, std::vector<ConeData> &blueConeInfo, std::vector<ConeData> &yellowConeInfo, double minArea, double maxArea)
{
    // initialize HSV image
    cv::Mat imgHSV;
    cvtColor(img, imgHSV, cv::COLOR_BGR2HSV);

    // if we want to show all contours, we need to create a copy of the image
    cv::Mat imgAllContours;
    imgAllContours = img.clone();

    // initialize masks for blue and yellow and apply them to the HSV image
    cv::Mat maskBlue, maskYellow;
    cv::inRange(imgHSV, minBlue, maxBlue, maskBlue);
    cv::inRange(imgHSV, minYellow, maxYellow, maskYellow);

    // Setting the top half of the image to black
    int halfHeight = img.rows / 2;
    cv::Mat topHalfBlue = maskBlue(cv::Rect(0, 0, maskBlue.cols, halfHeight));
    topHalfBlue.setTo(cv::Scalar(0)); // Set all values in the top half to 0 (black)
    cv::Mat topHalfYellow = maskYellow(cv::Rect(0, 0, maskYellow.cols, halfHeight));
    topHalfYellow.setTo(cv::Scalar(0)); // Set all values in the top half to 0 (black)

    // Setting the bottom of the image (where the car is) to black.
    //(TODO: This is a good enough solution, to make it better, create a mask which traces the car in the frame and ignores any contours in that area.)
    int car = img.rows / 5;
    cv::Mat carHBlue = maskBlue(cv::Rect(0, maskBlue.rows - car, maskBlue.cols, car));
    carHBlue.setTo(cv::Scalar(0));
    cv::Mat carHYellow = maskYellow(cv::Rect(0, maskYellow.rows - car, maskYellow.cols, car));
    carHYellow.setTo(cv::Scalar(0));

    processCones(maskBlue, img, blueConeInfo, minArea, maxArea, true);
    processCones(maskYellow, img, yellowConeInfo, minArea, maxArea, false);

    if (showAllContours)
    {
        cv::imshow("All Contours", imgAllContours);
    }

    // sort the cones by distance
    sort(blueConeInfo.begin(), blueConeInfo.end(), compareDistance);
    sort(yellowConeInfo.begin(), yellowConeInfo.end(), compareDistance);

    // add legend to the image
    if (addLegend)
    {
        drawSizeLegend(img, minArea, maxArea);
    }

    cv::imshow("Color-Space Image Blue", maskBlue);
    cv::imshow("Color-Space Image Yellow", maskYellow);
}
