#include "cone-data.hpp"
#include "angle-calculator.hpp"
#include "pid.hpp"
#include "cte-calculator.hpp"
#include <iostream>
#include <cstdint>
#include <cmath>

double AngleCalculator::calculateAngle(const ConeData &cone1, const ConeData &cone2, double carX, double carY, PID &pid) {
    if (cone1.isBlue == cone2.isBlue) {
        double slope = (cone2.centroid.y - cone1.centroid.y) / (cone2.centroid.x - cone1.centroid.x);
        double angle = atan(slope);
        double angleDegrees = angle * 180 / M_PI;
        double finalAngle = angleDegrees * (0.3 / 90);
        return finalAngle;
    } else {
        //CTECalculator cteCalculator;
        //double cte = cteCalculator.calculateCTE(cone1.centroid.x, cone1.centroid.y, cone2.centroid.x, cone2.centroid.y, carX, carY);
        //return pid.update(cte);
        return 0;
    }
}