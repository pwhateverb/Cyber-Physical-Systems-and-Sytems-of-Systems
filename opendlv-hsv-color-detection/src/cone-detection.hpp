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
    void detectCones(cv::Mat &img, std::vector<ConeData> &blueConeInfo, std::vector<ConeData> &yellowConeInfo, double minArea, double maxArea);
};
#endif