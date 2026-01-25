#ifndef BMP_STRUCTURES_H
#define BMP_STRUCTURES_H

#include <cstdint>

#pragma pack(push, 1)

struct BmpHeader {
    uint16_t signature;      // "BM"
    uint32_t fileSize;       // Total file size
    uint16_t reserved1;
    uint16_t reserved2;
    uint32_t dataOffset;     // Offset to image data
};

struct DIBHeader {
    uint32_t headerSize;     // DIB Header size (40 bytes for BITMAPINFOHEADER)
    int32_t  width;
    int32_t  height;
    uint16_t planes;         // Must be 1
    uint16_t bitsPerPixel;   // 24 for this project
    uint32_t compression;    // 0 = BI_RGB
    uint32_t imageSize;      // Can be 0 for BI_RGB
    int32_t  xPixelsPerMeter;
    int32_t  yPixelsPerMeter;
    uint32_t colorsUsed;
    uint32_t colorsImportant;
};

struct Pixel {
    uint8_t blue;
    uint8_t green;
    uint8_t red;
};

#pragma pack(pop)

#endif // BMP_STRUCTURES_H
