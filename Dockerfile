# Build cef-component.so for open.mp (Linux x86_64)
# Credit: ArSheeranDev
#
# Usage:
#   docker build -t cef-component-build .
#   docker run --rm -v $(pwd)/out:/out cef-component-build

FROM ubuntu:22.04

RUN apt-get update && apt-get install -y \
    cmake ninja-build g++ git ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /build
COPY . /build/

# Clone SDK if not present
RUN if [ ! -f open.mp-sdk/CMakeLists.txt ]; then \
    git clone --recursive https://github.com/openmultiplayer/open.mp-sdk open.mp-sdk; \
    fi

RUN cmake -S . -B build-linux \
    -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DOMP_SDK_DIR=/build/open.mp-sdk

RUN cmake --build build-linux --config Release

RUN mkdir -p /out && cp build-linux/cef-component.so /out/

CMD ["sh", "-c", "echo 'Build complete: /out/cef-component.so'"]
