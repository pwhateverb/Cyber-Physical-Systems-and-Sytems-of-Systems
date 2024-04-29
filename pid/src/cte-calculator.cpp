#include <cmath>

double calculateDistance(double x1, double y1, double x2, double y2);

double calculateCTE(double x1, double y1, double x2, double y2);

int main() {
    return 0;
}

double calculateDistance(double x1, double y1, double x2, double y2) {
    double midX = x2 - x1;
    double midY = y2 - y1;
    return std::sqrt(midX * midX + midY * midY);
}

double calculateCTE(double x1, double y1, double x2, double y2) {
    double currentX = 0; //TODO: replace with actual current x
    double currentY = 0; //TODO: replace with actual current y
    double midX = x2 - x1;
    double midY = y2 - y1;
    double distance = std::sqrt(midX * midX + midY * midY);
    double cte = ((currentX - x1) * midY - (currentY - y1) * midX) / distance;
    return cte;
}