#include "cone-data.hpp"
#include "angle-calculator.hpp"
#include <iostream>
#include <cstdint>
#include <cmath>

double AngleCalculator::getAngle(double x1, double y1, double x2, double y2)
{
    double deltaY = y2 - y1;
    double deltaX = x2 - x1;
    if (deltaY == 0)
    {
        return 0;
    }
    double angleInRadians = atan(deltaX / deltaY);
    double angleInDegrees = angleInRadians * 180 / M_PI;
    return angleInDegrees;
}

std::pair<double, char> AngleCalculator::calculateAngle(std::vector<ConeData> &blueConeInfo, std::vector<ConeData> &yellowConeInfo, double carX, double carY)
{
    double error;
    char type;
    int blueSize = blueConeInfo.size();
    int yellowSize = yellowConeInfo.size();
    if (blueSize >= 2 || yellowSize >= 2)
    {
        type = '@';
        ConeData cone1 = blueSize >= 2 ? blueConeInfo[0] : yellowConeInfo[0];
        ConeData cone2 = blueSize >= 2 ? blueConeInfo[1] : yellowConeInfo[1];
        error = getAngle(cone1.centroid.x, cone1.centroid.y, cone2.centroid.x, cone2.centroid.y);
    }
    else if (blueSize >= 1 && yellowSize >= 1)
    {
        type = '^';
        double angle1 = getAngle(blueConeInfo[0].centroid.x, blueConeInfo[0].centroid.y, carX, carY);
        ;
        double angle2 = getAngle(yellowConeInfo[0].centroid.x, yellowConeInfo[0].centroid.y, carX, carY);
        error = (angle1 + angle2) / 2;
    }
    else
    {
        type = '&';
        error = 0;
    }
    if (error <= 15 && error >= -15)
    {
        error = 0;
    }

    return std::make_pair(error, type);
}