// Steering angle calculator header file

#ifndef ANGLE_CALCULATOR_H
#define ANGLE_CALCULATOR_H

#include "cone-data.hpp"
#include "pid.hpp"

class AngleCalculator {
    public:
        double calculateAngle(const ConeData &cone1, const ConeData &cone2, double carX, double carY, PID &pid);
};

#endif