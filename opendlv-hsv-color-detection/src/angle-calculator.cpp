#include "cone-data.hpp"
#include "angle-calculator.hpp"
#include "pid.hpp"
#include "cte-calculator.hpp"
#include <iostream>
#include <cstdint>

double AngleCalculator::calculateAngle(const ConeData &cone1, const ConeData &cone2, double carX, double carY, PID &pid) {
    if (cone1.isBlue == cone2.isBlue) {
        std::cout << "Same color" << std::endl;
        return 0; // TODO: add calculation for two cones of the same color
    } else {
        std::cout << "Different color" << std::endl;
        CTECalculator cteCalculator;
        double cte = cteCalculator.calculateCTE(cone1.centroid.x, cone1.centroid.y, cone2.centroid.x, cone2.centroid.y, carX, carY);
        std::cout << "CTE: " << cte << std::endl;
        return pid.update(cte);
    }
}