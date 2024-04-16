##################################################
# Section 1: Build the application
FROM ubuntu:22.04 as builder
MAINTAINER Christian Berger christian.berger@gu.se

ARG DEBIAN_FRONTEND=noninteractive

RUN apt-get update -y && \
    apt-get upgrade -y && \
    apt-get dist-upgrade -y

RUN apt-get install -y --no-install-recommends \
        cmake \
        build-essential && \
        apt install gcovr -y

ADD ./src /opt/sources
WORKDIR /opt/sources

RUN cd /opt/sources && \
    ls -la && \
    mkdir build && \
    cd build && \
    cmake -D CMAKE_BUILD_TYPE=Release .. && \
    make && make test && cp helloworld /tmp && \
    gcovr --html --html-details --exclude-unreachable-branches --exclude='.*\.hpp' --exclude='.*usr/include/.*' --exclude='.*Test[A-Z|a-z]*\.cpp' --print-summary -o coverage.html --root .. && \
    cp coverage.xml /tmp

##################################################
# Section 2: Create a new image.

FROM scratch as copy 

COPY --from=builder /tmp/coverage.xml .

##################################################
# Section 3: Bundle the application.
FROM ubuntu:22.04
MAINTAINER Christian Berger christian.berger@gu.se

RUN apt-get update -y && \
    apt-get upgrade -y && \
    apt-get dist-upgrade -y

WORKDIR /opt
COPY --from=builder /tmp/helloworld .
ENTRYPOINT ["/opt/helloworld"]