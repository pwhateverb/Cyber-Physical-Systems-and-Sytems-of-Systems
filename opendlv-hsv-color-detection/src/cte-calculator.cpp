#include "cte-calculator.hpp"
#include <cmath>

double CTECalculator::calculateCTE(double x1, double y1, double x2, double y2, double carX, double carY) {
    double midY = (y2 + y1) / 2;
    double midX = (x2 + x1) / 2;
    double slope = (x1 - x2) / (y2 - y1);
    double a = slope;
    double b = -1;
    double c = midY - slope * midX;
    double cte = (a * carX + b * carY + c) / std::sqrt(a * a + b * b);
    if (carX < midX) {
        cte = -cte;
    }
    return cte;
}