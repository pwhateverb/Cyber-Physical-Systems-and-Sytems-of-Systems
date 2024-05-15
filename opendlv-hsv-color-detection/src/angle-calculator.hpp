// Steering angle calculator header file

#ifndef ANGLE_CALCULATOR_H
#define ANGLE_CALCULATOR_H

#include "cone-data.hpp"
#include <cstdint>

class AngleCalculator
{
public:
    double getAngle(double x1, double y1, double x2, double y2);
    std::pair<double, char> calculateAngle(std::vector<ConeData> &blueConeInfo, std::vector<ConeData> &yellowConeInfo, double carX, double carY);
};

#endif