#include "cone-data.hpp"
#include "angle-calculator.hpp"
#include "pid.hpp"
#include "cte-calculator.hpp"
#include <iostream>
#include <cstdint>
#include <cmath>

double AngleCalculator::calculateAngle(std::vector<ConeData> &blueConeInfo, std::vector<ConeData> &yellowConeInfo, double carX, double carY, PID &pid)
{
    if (blueConeInfo.size() >= 1 || yellowConeInfo.size() >= 1)
    {
        /*
        CTECalculator cteCalculator;
        ConeData cone1 = blueConeInfo[0];
        ConeData cone2 = yellowConeInfo[0];
        double cte = cteCalculator.calculateCTE(cone1.centroid.x, cone1.centroid.y, cone2.centroid.x, cone2.centroid.y, carX, carY);
        return pid.update(cte);
        return 0;
        */
    }
    else if (blueConeInfo.size() >= 2)
    {
        ConeData cone1 = blueConeInfo[0];
        ConeData cone2 = blueConeInfo[1];
        double slope = (cone2.centroid.y - cone1.centroid.y) / (cone2.centroid.x - cone1.centroid.x);
        double angle = atan(slope);
        double angleDegrees = angle * 180 / M_PI;
        double finalAngle = angleDegrees * (0.3 / 90);
        return finalAngle;
    }
    else if (yellowConeInfo.size() >= 2)
    {
        ConeData cone1 = yellowConeInfo[0];
        ConeData cone2 = yellowConeInfo[1];
        double slope = (cone2.centroid.y - cone1.centroid.y) / (cone2.centroid.x - cone1.centroid.x);
        double angle = atan(slope);
        double angleDegrees = angle * 180 / M_PI;
        double finalAngle = angleDegrees * (0.3 / 90);
        return finalAngle;
    }
    else
    {
        return 0;
    }
}