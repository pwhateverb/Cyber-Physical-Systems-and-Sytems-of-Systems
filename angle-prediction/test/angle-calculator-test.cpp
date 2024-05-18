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

TEST_CASE("Test calculate angle with two cones on each side.")
{
    AngleCalculator angleCalc;
    std::vector<ConeData> blueConeInfo = {ConeData{cv::Point2f(10, 20), 0.0}, ConeData{cv::Point2f(30, 40), 0.0}};
    std::vector<ConeData> yellowConeInfo = {ConeData{cv::Point2f(15, 25), 0.0}, ConeData{cv::Point2f(35, 45), 0.0}};
    REQUIRE(angleCalc.calculateAngle(blueConeInfo, yellowConeInfo, 25, 35, 0.1) == Approx(0.075).epsilon(0.001));
}