# wepdl (modified copy)

Driver for Waveshare UART e-paper modules, by Tadeusz Miszczyk: <https://github.com/8tm/wepdl>.

This folder is licensed under the **GNU General Public License v3.0** (see [`LICENSE`](LICENSE)),
unlike the rest of MeghPatra, which is MIT.

Changes made for MeghPatra:

- Uses hardware `Serial` (UART0) instead of `SoftwareSerial`, because WiFi interrupts on the ESP8266
  corrupt bit-banged serial. The `rx`/`tx` constructor arguments are kept but ignored.
- `drawLine()` thickness: parallel lines are stacked horizontally or vertically depending on the slope,
  so thick diagonal lines have no gaps, and the stroke is centred on the requested line.
- Removed the unused `SoftSerial` member and tidied the file headers.
