// cone-data.hpp

#ifndef CONE_DATA_HPP
#define CONE_DATA_HPP

#include <opencv2/core/core.hpp>

struct ConeData
{
    cv::Point2f centroid;
    bool isBlue;
    double distance; // Distance from camera
};

#endif // CONE_DATA_HPP