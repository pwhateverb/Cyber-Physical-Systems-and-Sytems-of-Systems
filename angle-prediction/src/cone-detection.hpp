#ifndef CONE_DETECTION_H
#define CONE_DETECTION_H

#include "cone-data.hpp"

#include <opencv2/highgui/highgui.hpp>
#include <opencv2/imgproc/imgproc.hpp>

#include <cstdint>

using namespace cv;
using namespace std;

class ConeDetection
{
public:
    bool compareDistance(const ConeData &cone1, const ConeData &cone2);
    int radiusFromArea(double area);
    void drawSizeLegend(cv::Mat &img, double minArea, double maxArea);
    void processCones(const cv::Mat &mask, cv::Mat &img, std::vector<ConeData> &coneInfo, double minArea, double maxArea, bool isBlue, bool verbose);
    void detectCones(cv::Mat &img, std::vector<ConeData> &blueConeInfo, std::vector<ConeData> &yellowConeInfo, double minArea, double maxArea, bool verbose);
};
#endif