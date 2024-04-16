# Use an Ubuntu base image
FROM ubuntu:22.04
ARG DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get upgrade -y

RUN apt-get install -y make cmake autoconf gcc g++ gcovr lcov

WORKDIR /app

COPY src /app/src

# Compile the code with coverage flags
RUN cmake . && make

# Run the binary
RUN /app/helloWorldBinary

# Generate the coverage report
RUN cd /app/src && gcov helloworld.cpp
RUN lcov --directory /app/src --capture --output-file /app/coverage.info
RUN lcov --list /app/coverage.info
