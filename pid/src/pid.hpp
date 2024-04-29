// PID controller header file
// The PID class is a simple implementation of a PID controller.
// It has three parameters: kp, ki, and kd, which are the proportional, integral, and derivative gains.
// The update method takes an error as input and returns the output of the controller.

#ifndef PID_H
#define PID_H


class PID {

private:
    double kp;          // Proportional gain
    double ki;          // Integral gain
    double kd;          // Derivative gain
    double prev_error;  // Previous error
    double integral;    // Sum of errors

public:

    // Constructor
    PID(double kp, double ki, double kd);

    // Update method
    double update(double error, double dt);

    // Reset method
    void reset();
};

#endif