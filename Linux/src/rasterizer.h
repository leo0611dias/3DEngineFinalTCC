#ifndef RASTERIZER_H
#define RASTERIZER_H

#include <stdint.h>

#include "./abstract_data_types.h"

typedef struct frameTarget {
    uint32_t* color;
    float* depth;
    int width;
    int height;
} FrameTarget;

uint32_t PackColor(uint8_t r, uint8_t g, uint8_t b);
int RasterizeTriangle(const Triangle* triangle, const Material* material, FrameTarget* target);

#endif
