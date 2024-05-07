#include "cone-data.hpp"
#include "angle-calculator.hpp"
#include "pid.hpp"
#include "cte-calculator.hpp"


double AngleCalculator::calculateAngle(const ConeData &cone1, const ConeData &cone2, double carX, double carY, PID &pid) {
    if (cone1.isBlue == cone2.isBlue) {
        return 0; // TODO: add calculation for two cones of the same color
    } else {
        CTECalculator cteCalculator;
        double cte = cteCalculator.calculateCTE(cone1.centroid.x, cone1.centroid.y, cone2.centroid.x, cone2.centroid.y, carX, carY);
        return pid.update(cte);
    }
}