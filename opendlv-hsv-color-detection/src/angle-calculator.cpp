#include "cone-data.hpp"
#include "angle-calculator.hpp"
#include "pid.hpp"
#include <iostream>
#include <cstdint>
#include <cmath>

double getAngle(double x1, double y1, double x2, double y2)
{
    double deltaY = y2 - y1;
    double deltaX = x2 - x1;
    if (deltaX == 0)
    {
        return 90;
    }
    double angleInRadians = atan((deltaY / deltaX) / 960);
    double angleInDegrees = angleInRadians * 180 / M_PI;
    return angleInDegrees;
}

std::pair<double, char> AngleCalculator::calculateAngle(std::vector<ConeData> &blueConeInfo, std::vector<ConeData> &yellowConeInfo, double carX, double carY, PID &pid)
{
    double error;
    char type;
    int blueSize = blueConeInfo.size();
    int yellowSize = yellowConeInfo.size();
    if (blueSize >= 2 && yellowSize >= 2)
    {
        type = '*';
        ConeData cone1 = blueConeInfo[0];
        ConeData cone2 = blueConeInfo[1];
        ConeData cone3 = yellowConeInfo[0];
        ConeData cone4 = yellowConeInfo[1];
        double angle1 = getAngle(cone1.centroid.x, cone1.centroid.y, cone2.centroid.x, cone2.centroid.y);
        double angle2 = getAngle(cone3.centroid.x, cone3.centroid.y, cone4.centroid.x, cone4.centroid.y);
        error = (angle1 + angle2) / 2;
    } /*
     else if (blueSize >= 2 || yellowSize >= 2)
     {
         type = '@';
         ConeData cone1 = blueSize >= 2 ? blueConeInfo[0] : yellowConeInfo[0];
         ConeData cone2 = blueSize >= 2 ? blueConeInfo[1] : yellowConeInfo[1];
         error = getAngle(cone1.centroid.x, cone1.centroid.y, cone2.centroid.x, cone2.centroid.y);
     }*/
    else if (blueSize >= 1 && yellowSize >= 1)
    {
        type = '#';
        double midX = (blueConeInfo[0].centroid.x + yellowConeInfo[0].centroid.x) / 2;
        double midY = (blueConeInfo[0].centroid.y + yellowConeInfo[0].centroid.y) / 2;
        error = getAngle(midX, midY, carX, carY);
    }
    else
    {
        type = '&';
        error = 0;
    }

    return std::make_pair(error, type);
}