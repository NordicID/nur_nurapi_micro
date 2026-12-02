FROM debian:bookworm-slim

ARG ARDUINO_CLI_VERSION=1.1.1
ARG ARDUINO_LINT_VERSION=1.3.0
ARG ARDUINO_CORES="arduino:avr"

# Cores live outside $HOME so the container can run as the host user.
ENV ARDUINO_DIRECTORIES_DATA=/opt/arduino15 \
    ARDUINO_DIRECTORIES_DOWNLOADS=/opt/arduino15/staging \
    ARDUINO_DIRECTORIES_USER=/tmp/Arduino

RUN apt-get update \
    && apt-get install -y --no-install-recommends ca-certificates curl \
    && rm -rf /var/lib/apt/lists/* \
    && curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh \
        | BINDIR=/usr/local/bin sh -s "$ARDUINO_CLI_VERSION" \
    && curl -fsSL https://raw.githubusercontent.com/arduino/arduino-lint/main/etc/install.sh \
        | BINDIR=/usr/local/bin sh -s "$ARDUINO_LINT_VERSION" \
    && arduino-cli core update-index \
    && arduino-cli core install $ARDUINO_CORES \
    && chmod -R a+rwX /opt/arduino15
