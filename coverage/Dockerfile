# Use an Ubuntu base image
FROM ubuntu:22.04
ARG DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get upgrade -y

RUN apt-get install -y make cmake autoconf gcc g++ gcovr lcov

ADD ./src /app
WORKDIR /app
# Compile the code with coverage flags
RUN mkdir build && \
    cd build && \
    cmake -D CMAKE_BUILD_TYPE=Release .. && \
    make && make test

# Run the binary
RUN /app/helloWorldBinary

# Generate the coverage report
RUN cd /app/src && gcov helloworld.cpp
RUN lcov --directory /app/src --capture --output-file /app/coverage.info
RUN lcov --list /app/coverage.info
