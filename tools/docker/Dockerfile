# Build environment for MeghPatra: arduino-cli + esp8266 core + libraries.
# Works on x86_64 and arm64 hosts (including Apple Silicon, no Rosetta needed).
FROM debian:bookworm-slim

RUN apt-get update \
 && apt-get install -y --no-install-recommends curl ca-certificates python3 \
 && rm -rf /var/lib/apt/lists/*

RUN curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh \
    | BINDIR=/usr/local/bin sh

ARG ESP8266_URL=https://arduino.esp8266.com/stable/package_esp8266com_index.json
RUN arduino-cli config init \
 && arduino-cli config add board_manager.additional_urls ${ESP8266_URL} \
 && arduino-cli core update-index \
 && arduino-cli core install esp8266:esp8266@3.1.2 \
 && arduino-cli lib install "ArduinoJson@7.4.3" "QRCode@0.0.1"

WORKDIR /work
