#include "cone-data.hpp"
#include "angle-calculator.hpp"
#include "pid.hpp"
#include <iostream>
#include <cstdint>
#include <cmath>

double getAngleWithYAxis(double x1, double y1, double x2, double y2)
{
    double deltaY = y2 - y1;
    double deltaX = x2 - x1;
    if (deltaX == 0)
    {
        return 90;
    }
    double angleInRadians = atan(deltaY / deltaX);
    double angleInDegrees = angleInRadians * 180 / M_PI;
    if (angleInDegrees < 0)
    {
        angleInDegrees = (90 + angleInDegrees) * -1;
    }
    else
    {
        angleInDegrees = 90 - angleInDegrees;
    }
    /*
    if (angleInDegrees < 60 && angleInDegrees > -60)
    {
        angleInDegrees = 0;
    }
    */
    return angleInDegrees;
}

double AngleCalculator::calculateAngle(std::vector<ConeData> &blueConeInfo, std::vector<ConeData> &yellowConeInfo, double carX, double carY, PID &pid)
{
    double error;
    int blueSize = blueConeInfo.size();
    int yellowSize = yellowConeInfo.size();
    if (blueSize >= 2 || yellowSize >= 2)
    {
        ConeData cone1 = blueSize >= 2 ? blueConeInfo[0] : yellowConeInfo[0];
        ConeData cone2 = blueSize >= 2 ? blueConeInfo[1] : yellowConeInfo[1];
        error = getAngleWithYAxis(cone1.centroid.x, cone1.centroid.y, cone2.centroid.x, cone2.centroid.y);
    }
    else if (blueSize >= 1 && yellowSize >= 1)
    {
        double midX = (blueConeInfo[0].centroid.x + yellowConeInfo[0].centroid.x) / 2;
        double midY = (blueConeInfo[0].centroid.y + yellowConeInfo[0].centroid.y) / 2;
        error = getAngleWithYAxis(midX, midY, carX, carY);
    }
    else if (blueSize >= 1 || yellowSize >= 1)
    {
        ConeData cone = blueSize >= 1 ? blueConeInfo[0] : yellowConeInfo[0];
        error = getAngleWithYAxis(cone.centroid.x, cone.centroid.y, carX, carY);
        if (error < 0)
        {
            error = (90 + error) * -1;
        }
        else
        {
            error = 90 - error;
        }
    }
    else
    {
        error = 0;
    }
    return pid.update(error);
}