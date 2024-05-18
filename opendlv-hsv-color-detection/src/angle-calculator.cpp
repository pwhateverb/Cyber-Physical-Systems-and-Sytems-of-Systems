#include "cone-data.hpp"
#include "angle-calculator.hpp"
#include <iostream>
#include <cstdint>
#include <cmath>

// Constructor
double AngleCalculator::getAngle(double x1, double y1, double x2, double y2)
{
    double deltaY = y2 - y1;
    double deltaX = x2 - x1;
    
    // If the change in x is 0, return 0 to prevent division by 0
    if (deltaY == 0)
    {
        return 0;
    }
    double angleInRadians = atan(deltaX / deltaY);
    double angleInDegrees = angleInRadians * 180 / M_PI;
    return angleInDegrees;
}

double AngleCalculator::calculateAngle(std::vector<ConeData> &blueConeInfo, std::vector<ConeData> &yellowConeInfo, double carX, double carY, double angularVelocity)
{
    double error;
    int blueSize = blueConeInfo.size();
    int yellowSize = yellowConeInfo.size();

    // If there are at least 2 cones of the same color, calculate the angle between them
    if (blueSize >= 2 || yellowSize >= 2)
    {
        ConeData cone1 = blueSize >= 2 ? blueConeInfo[0] : yellowConeInfo[0];
        ConeData cone2 = blueSize >= 2 ? blueConeInfo[1] : yellowConeInfo[1];
        error = getAngle(cone1.centroid.x, cone1.centroid.y, cone2.centroid.x, cone2.centroid.y);
    }

    // If there is only 1 cone of each color, calculate the angle between them
    else if (blueSize >= 1 && yellowSize >= 1)
    {
        double angle1 = getAngle(blueConeInfo[0].centroid.x, blueConeInfo[0].centroid.y, carX, carY);
        ;
        double angle2 = getAngle(yellowConeInfo[0].centroid.x, yellowConeInfo[0].centroid.y, carX, carY);
        error = (angle1 + angle2) / 2;
    }
    // If there is only one cone or less set the error to 0
    else
    {
        error = 0;
    }
    // If the error is within the range of -15 to 15, set the error to 0
    // This is to prevent the car from making unnecessary turns if the change in the angle is too small
    if (error <= 15 && error >= -15)
    {
        error = 0;
    }

    double finalAngle;

    // Constants derived with the use of linear regression
    finalAngle = error * 0.0003 + angularVelocity * 0.003;

    // Limit the steering wheel angle to the maximum and minimum values.
    // Set the new value to catch +/-25% around the edges
    if (finalAngle > 0.3)
    {
        finalAngle = 0.24;
    }
    else if (finalAngle < -0.3)
    {
        finalAngle = -0.24;
    }
    // Set angle to catch the most common values
    else if (finalAngle > 0.04 && finalAngle < 0.12)
    {
        finalAngle = 0.075;
    }
    else if (finalAngle < -0.04 && finalAngle > -0.12)
    {
        finalAngle = -0.075;
    }

    return finalAngle;
}