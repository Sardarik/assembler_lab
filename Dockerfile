FROM --platform=linux/amd64 ubuntu:24.04

RUN apt-get update \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
        build-essential \
        nasm \
        gdb \
        valgrind \
        clang \
        python3 \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /lab

CMD ["bash"]
