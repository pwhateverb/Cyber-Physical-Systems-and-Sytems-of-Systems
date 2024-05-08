// PID controller class
// The PID class is a simple implementation of a PID controller.
// It has three parameters: kp, ki, and kd, which are the proportional, integral, and derivative gains.
// The update method takes an error as input and returns the output of the controller.

#include "pid.hpp"
#include <cstdint>
#include <iostream>

PID::PID(double p, double i, double d) {
    this->kp = p;
    this->ki = i;
    this->kd = d;
    prev_error = 0;
    integral = 0;
}

double PID::update(double error) {
    integral += error;
    double derivative = (error - prev_error);
    prev_error = error;
    std::cout << "PID" << std::endl;
    return kp * error + ki * integral + kd * derivative;
}

void PID::reset() {
    prev_error = 0;
    integral = 0;
}
