#define CATCH_CONFIG_MAIN

#include "catch.hpp"
#include "../src/angle-calculator.hpp"
#include "../src/cone-data.hpp"
#include <opencv2/core/core.hpp>

TEST_CASE("Test calculate angle with one cone on each side.")
{
    AngleCalculator angleCalc;
    std::vector<ConeData> blueConeInfo = {ConeData{cv::Point2f(-1, 1), 1.0}};
    std::vector<ConeData> yellowConeInfo = {ConeData{cv::Point2f(1, 1), 1.0}};
    REQUIRE(angleCalc.calculateAngle(blueConeInfo, yellowConeInfo, 0, 0, 0) == Approx(0).epsilon(0.001));
}