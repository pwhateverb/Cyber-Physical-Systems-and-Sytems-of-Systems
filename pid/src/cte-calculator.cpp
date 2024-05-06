#include "cte-calculator.hpp"
#include <cmath>

double calculateCTE(double x1, double y1, double x2, double y2) {
    double currentX = 0; //TODO: replace with actual current x
    double currentY = 0; //TODO: replace with actual current y
    double midY = y2/2 + y1/2;
    double midX = x2/2 + x1/2;
    double slope = (x1 - x2) / (y2 - y1);
    double a = slope;
    double b = -1;
    double c = midY - slope * midX;
    return (a * currentX + b * currentY + c) / std::sqrt(a * a + b * b);
}