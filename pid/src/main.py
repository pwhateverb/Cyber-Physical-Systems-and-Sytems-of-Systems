import pid

# Create a PID controller
controller = pid.PID(1, 0.1, 0.01)  # TODO: Tune constants

# Update the controller with an example error
output = controller.update(10)

# Print the output
print(output)
