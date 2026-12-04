#pragma once
#include <qrcode.h>
#include "wepdl/wepdl.h"

extern wepdl* EPD;

// Render a QR code at (x, y) with the given per-module pixel size.
// `version` 1-40; higher = more data capacity, larger grid.
// `ecc` one of ECC_LOW, ECC_MEDIUM, ECC_QUARTILE, ECC_HIGH.
static void qrRender(int x, int y, int moduleSize, const char* payload,
                     int version = 4, int ecc = ECC_MEDIUM) {
    QRCode qr;
    uint8_t buf[qrcode_getBufferSize(version)];
    qrcode_initText(&qr, buf, version, ecc, payload);

    // Quiet zone background (white)
    int side = qr.size * moduleSize;
    EPD->setColor(WHITE, WHITE);
    EPD->drawRectangle(x - moduleSize * 2, y - moduleSize * 2,
                       x + side + moduleSize * 2, y + side + moduleSize * 2, true);

    EPD->setColor(BLACK, WHITE);
    for (uint8_t py = 0; py < qr.size; py++) {
        for (uint8_t px = 0; px < qr.size; px++) {
            if (qrcode_getModule(&qr, px, py)) {
                int x0 = x + px * moduleSize;
                int y0 = y + py * moduleSize;
                EPD->drawRectangle(x0, y0, x0 + moduleSize - 1, y0 + moduleSize - 1, true);
            }
        }
    }
}
