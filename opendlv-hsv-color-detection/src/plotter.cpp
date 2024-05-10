#include "matplotlibcpp.h"
#include <fstream>
#include <sstream>

namespace plt = matplotlibcpp;

int main() {
    std::ifstream file("data.csv");
    std::string line;
    std::vector<double> time;
    std::vector<double> angle;
    std::vector<double> desired_angle;
    while (std::getline(file, line)) {
        std::stringstream ss(line);
        std::string token;
        std::getline(ss, token, ',');
        time.push_back(std::stod(token));
        std::getline(ss, token, ',');
        angle.push_back(std::stod(token));
        std::getline(ss, token, ',');
        desired_angle.push_back(std::stod(token));
    }
    plt::plot(time, angle, "r-");
    plt::plot(time, desired_angle, "b-");
    plt::save("/opt/sources/plot.png");
    plt::show();
}
