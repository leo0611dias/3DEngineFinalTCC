#include <math.h>
#include <stdint.h>

#include "./abstract_data_types.h"
#include "./constants.h"
#include "./globals.h"
#include "./rasterizer.h"
#include "./texture_assets.h"

/* Vertices are snapped to 1/16 pixel so edge functions are exact integers. */
#define SUBPIXEL_BITS 4
#define SUBPIXEL_SCALE (1 << SUBPIXEL_BITS)
#define SUBPIXEL_HALF (SUBPIXEL_SCALE / 2)
#define GUARD_BAND_LIMIT 4194304.0F

static float ClampFloat(float value, float min, float max) {
    if(value < min) return min;
    if(value > max) return max;
    return value;
}

static int ClampInt(int value, int min, int max) {
    if(value < min) return min;
    if(value > max) return max;
    return value;
}

uint32_t PackColor(uint8_t r, uint8_t g, uint8_t b) {
    return (255u << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

static Vector3 AddColor(Vector3 first, Vector3 second) {
    return (Vector3){first.x + second.x, first.y + second.y, first.z + second.z};
}

static Vector3 ScaleColor(Vector3 color, float amount) {
    return (Vector3){color.x * amount, color.y * amount, color.z * amount};
}

static Vector3 MultiplyColor(Vector3 first, Vector3 second) {
    return (Vector3){first.x * second.x, first.y * second.y, first.z * second.z};
}

static Vector3 InterpolateColor(
    Vector3 first,
    Vector3 second,
    Vector3 third,
    const float weights[3]
) {
    return (Vector3){
        first.x * weights[0] + second.x * weights[1] + third.x * weights[2],
        first.y * weights[0] + second.y * weights[1] + third.y * weights[2],
        first.z * weights[0] + second.z * weights[1] + third.z * weights[2]
    };
}

static Vector3 FlatTriangleDiffuse(const Triangle* triangle) {
    Vector3 total = {0};
    for(int index = 0; index < 3; index++) {
        total = AddColor(total, triangle->vertex[index].diffuseLight);
    }
    return ScaleColor(total, 1.0F / 3.0F);
}

/* Screen-space barycentrics -> perspective-correct weights (w holds the view-space depth). */
static void PerspectiveWeights(const Triangle* triangle, const float screenWeights[3], float weights[3]) {
    const float epsilon = 0.000001F;
    float weighted[3];
    float denominator = 0.0F;

    for(int index = 0; index < 3; index++) {
        float w = triangle->vertex[index].w;
        if(fabsf(w) <= epsilon) {
            weights[0] = screenWeights[0];
            weights[1] = screenWeights[1];
            weights[2] = screenWeights[2];
            return;
        }
        weighted[index] = screenWeights[index] / w;
        denominator += weighted[index];
    }

    if(fabsf(denominator) <= epsilon) {
        weights[0] = screenWeights[0];
        weights[1] = screenWeights[1];
        weights[2] = screenWeights[2];
        return;
    }

    for(int index = 0; index < 3; index++) {
        weights[index] = weighted[index] / denominator;
    }
}

static Vector3 ShadePixel(const Triangle* triangle, const Material* material, const float weights[3]) {
    Vector3 diffuse;
    Vector3 specular;
    if(renderMode == RENDER_MODE_UNLIT) {
        diffuse = (Vector3){1.0F, 1.0F, 1.0F};
        specular = (Vector3){0.0F, 0.0F, 0.0F};
    } else if(useFlatShading) {
        diffuse = FlatTriangleDiffuse(triangle);
        specular = (Vector3){0.0F, 0.0F, 0.0F};
    } else {
        diffuse = InterpolateColor(
            triangle->vertex[0].diffuseLight,
            triangle->vertex[1].diffuseLight,
            triangle->vertex[2].diffuseLight,
            weights
        );
        specular = InterpolateColor(
            triangle->vertex[0].specularLight,
            triangle->vertex[1].specularLight,
            triangle->vertex[2].specularLight,
            weights
        );
    }

    float shadowBoost = renderShadowLowLimit > 0.0F ? renderShadowLowLimit : 0.0F;
    diffuse = AddColor(diffuse, (Vector3){shadowBoost, shadowBoost, shadowBoost});
    float specularThreshold = renderSpecLowLimit > 0.0F ? renderSpecLowLimit : 0.0F;
    if((specular.x + specular.y + specular.z) / 3.0F < specularThreshold) {
        specular = (Vector3){0.0F, 0.0F, 0.0F};
    }
    float specularScale = 0.35F + renderSpecAmount;
    if(specularScale < 0.0F) {
        specularScale = 0.0F;
    }

    Vector3 textureColor = {1.0F, 1.0F, 1.0F};
    if(material->textureEnabled && material->texture != NULL) {
        float u =
            triangle->vertex[0].uv.x * weights[0] +
            triangle->vertex[1].uv.x * weights[1] +
            triangle->vertex[2].uv.x * weights[2];
        float v =
            triangle->vertex[0].uv.y * weights[0] +
            triangle->vertex[1].uv.y * weights[1] +
            triangle->vertex[2].uv.y * weights[2];
        textureColor = TextureSampleBilinear(material->texture, u, v);
    }

    Vector3 albedo = MultiplyColor(material->color, textureColor);
    Vector3 shaded = MultiplyColor(albedo, diffuse);
    shaded = AddColor(shaded, ScaleColor(specular, specularScale));
    return (Vector3){
        ClampFloat(shaded.x * 255.0F, 0.0F, 255.0F),
        ClampFloat(shaded.y * 255.0F, 0.0F, 255.0F),
        ClampFloat(shaded.z * 255.0F, 0.0F, 255.0F)
    };
}

static int64_t ToFixed(float value) {
    return (int64_t)llrintf(value * (float)SUBPIXEL_SCALE);
}

static int64_t EdgeFunction(int64_t ax, int64_t ay, int64_t bx, int64_t by, int64_t px, int64_t py) {
    return (px - ax) * (by - ay) - (py - ay) * (bx - ax);
}

/*
 * Top-left fill rule: a pixel centre exactly on an edge belongs to the triangle only
 * when that edge is a top or left edge, so two triangles sharing an edge never both
 * skip (holes) or both draw (overdraw) that pixel.
 */
static int64_t TopLeftBias(int64_t ax, int64_t ay, int64_t bx, int64_t by) {
    int64_t dx = bx - ax;
    int64_t dy = by - ay;
    int isTopLeft = dy > 0 || (dy == 0 && dx < 0);
    return isTopLeft ? 0 : -1;
}

int RasterizeTriangle(const Triangle* triangle, const Material* material, FrameTarget* target) {
    if(triangle == NULL || material == NULL || target == NULL) {
        return 0;
    }

    for(int index = 0; index < 3; index++) {
        if(
            fabsf(triangle->vertex[index].x) > GUARD_BAND_LIMIT ||
            fabsf(triangle->vertex[index].y) > GUARD_BAND_LIMIT
        ) {
            return 0;
        }
    }

    int64_t fixedX[3];
    int64_t fixedY[3];
    for(int index = 0; index < 3; index++) {
        fixedX[index] = ToFixed(triangle->vertex[index].x);
        fixedY[index] = ToFixed(triangle->vertex[index].y);
    }

    /* Reorder (not copy) the vertices so the signed area is always positive. */
    int order[3] = {0, 1, 2};
    int64_t area = EdgeFunction(fixedX[0], fixedY[0], fixedX[1], fixedY[1], fixedX[2], fixedY[2]);
    if(area == 0) {
        return 0;
    }
    if(area < 0) {
        order[1] = 2;
        order[2] = 1;
        area = -area;
    }

    int64_t x0 = fixedX[order[0]];
    int64_t y0 = fixedY[order[0]];
    int64_t x1 = fixedX[order[1]];
    int64_t y1 = fixedY[order[1]];
    int64_t x2 = fixedX[order[2]];
    int64_t y2 = fixedY[order[2]];

    int64_t bias0 = TopLeftBias(x1, y1, x2, y2);
    int64_t bias1 = TopLeftBias(x2, y2, x0, y0);
    int64_t bias2 = TopLeftBias(x0, y0, x1, y1);
    int64_t stepX0 = (y2 - y1) * SUBPIXEL_SCALE;
    int64_t stepX1 = (y0 - y2) * SUBPIXEL_SCALE;
    int64_t stepX2 = (y1 - y0) * SUBPIXEL_SCALE;

    float minimumX = fminf(fminf(triangle->vertex[0].x, triangle->vertex[1].x), triangle->vertex[2].x);
    float maximumX = fmaxf(fmaxf(triangle->vertex[0].x, triangle->vertex[1].x), triangle->vertex[2].x);
    float minimumY = fminf(fminf(triangle->vertex[0].y, triangle->vertex[1].y), triangle->vertex[2].y);
    float maximumY = fmaxf(fmaxf(triangle->vertex[0].y, triangle->vertex[1].y), triangle->vertex[2].y);
    int minX = ClampInt((int)floorf(minimumX), 0, target->width - 1);
    int maxX = ClampInt((int)ceilf(maximumX), 0, target->width - 1);
    int minY = ClampInt((int)floorf(minimumY), 0, target->height - 1);
    int maxY = ClampInt((int)ceilf(maximumY), 0, target->height - 1);

    float inverseArea = 1.0F / (float)area;
    int pixelsWritten = 0;

    for(int y = minY; y <= maxY; y++) {
        int64_t pixelY = (int64_t)y * SUBPIXEL_SCALE + SUBPIXEL_HALF;
        int64_t pixelX = (int64_t)minX * SUBPIXEL_SCALE + SUBPIXEL_HALF;
        int64_t edge0 = EdgeFunction(x1, y1, x2, y2, pixelX, pixelY);
        int64_t edge1 = EdgeFunction(x2, y2, x0, y0, pixelX, pixelY);
        int64_t edge2 = EdgeFunction(x0, y0, x1, y1, pixelX, pixelY);

        for(int x = minX; x <= maxX; x++, edge0 += stepX0, edge1 += stepX1, edge2 += stepX2) {
            if(edge0 + bias0 < 0 || edge1 + bias1 < 0 || edge2 + bias2 < 0) {
                continue;
            }

            float screenWeights[3];
            screenWeights[order[0]] = (float)edge0 * inverseArea;
            screenWeights[order[1]] = (float)edge1 * inverseArea;
            screenWeights[order[2]] = (float)edge2 * inverseArea;

            float depth =
                screenWeights[0] * triangle->vertex[0].z +
                screenWeights[1] * triangle->vertex[1].z +
                screenWeights[2] * triangle->vertex[2].z;
            int bufferIndex = y * target->width + x;
            if(depth >= target->depth[bufferIndex]) {
                continue;
            }

            float weights[3];
            PerspectiveWeights(triangle, screenWeights, weights);
            Vector3 color = ShadePixel(triangle, material, weights);

            target->depth[bufferIndex] = depth;
            target->color[bufferIndex] = PackColor((uint8_t)color.x, (uint8_t)color.y, (uint8_t)color.z);
            pixelsWritten++;
        }
    }

    return pixelsWritten;
}
