// PID controller class
// The PID class is a simple implementation of a PID controller.
// It has three parameters: kp, ki, and kd, which are the proportional, integral, and derivative gains.
// The update method takes an error as input and returns the output of the controller.

#include "pid.hpp"

PID::PID(double kp, double ki, double kd) {
    this->kp = kp;
    this->ki = ki;
    this->kd = kd;
    prev_error = 0;
    integral = 0;
}

double PID::update(double error, double dt) {
    integral += error * dt;
    double derivative = (error - prev_error) / dt;
    prev_error = error;
    return kp * error + ki * integral + kd * derivative;
}

void PID::reset() {
    prev_error = 0;
    integral = 0;
}
