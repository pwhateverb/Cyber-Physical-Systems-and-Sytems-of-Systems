// Steering angle calculator header file

#ifndef ANGLE_CALCULATOR_H
#define ANGLE_CALCULATOR_H

#include "cone-data.hpp"
#include "pid.hpp"
#include <cstdint>

class AngleCalculator
{
public:
    double calculateAngle(std::vector<ConeData> &blueConeInfo, std::vector<ConeData> &yellowConeInfo, double carX, double carY, PID &pid);
};

#endif