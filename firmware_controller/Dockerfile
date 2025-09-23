# ---- build stage ----
FROM ubuntu:24.04 AS builder

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential cmake pkg-config \
    protobuf-compiler libprotobuf-dev libprotoc-dev \
    libgrpc++-dev libgrpc-dev grpc-proto \
    libgpiod-dev \
    ca-certificates \
 && rm -rf /var/lib/apt/lists/*

# Create app directory
WORKDIR /workspace
COPY . /workspace

# Configure & build
RUN mkdir -p build && cd build \
 && cmake -D CMAKE_BUILD_TYPE=Release .. \
 && cmake --build . -- -j$(nproc)

# ---- runtime stage ----
FROM ubuntu:24.04 AS runtime

RUN apt-get update && apt-get install -y --no-install-recommends \
    libprotobuf23 libgrpc++1 libgpiod2 ca-certificates \
 && rm -rf /var/lib/apt/lists/*

# copy binary (adjust path if executable name or location differs)
COPY --from=builder /workspace/build/ThreadManager /usr/local/bin/ThreadManager

# non-root user (optional)
RUN useradd -m appuser || true
USER appuser

ENTRYPOINT ["/usr/local/bin/ThreadManager"]
