# PID controller class
# The PID class is a simple implementation of a PID controller.
# It has three parameters: kp, ki, and kd, which are the proportional, integral, and derivative gains.
# The update method takes an error as input and returns the output of the controller.
class PID:
    def __init__(self, kp, ki, kd):
        self.kp = kp
        self.ki = ki
        self.kd = kd
        self.prev = 0
        self.sum = 0

    def update(self, error):
        self.sum += error
        derivative = error - self.prev
        self.prev = error
        return self.kp * error + self.ki * self.sum + self.kd * derivative
