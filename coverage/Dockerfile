# Use an Ubuntu base image
FROM ubuntu:latest

RUN apt-get update && apt-get upgrade -y

RUN apt-get install -y make autoconf gcc g++ gcovr ggcov lcov

WORKDIR /app

COPY src /app/src

# Compile the code with coverage flags
RUN g++ -Wall --coverage -fprofile-arcs -ftest-coverage /app/src/helloworld.cpp -o /app/helloWorldBinary

# Run the binary
RUN /app/helloWorldBinary

# Generate the coverage report
RUN cd /app/src && gcov helloworld.cpp
RUN lcov --directory /app/src --capture --output-file /app/coverage.info
RUN lcov --list /app/coverage.info
