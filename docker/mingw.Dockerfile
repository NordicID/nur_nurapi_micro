FROM debian:bookworm-slim

RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        cmake ninja-build gcc-mingw-w64-i686 gcc-mingw-w64-x86-64 \
    && rm -rf /var/lib/apt/lists/*
