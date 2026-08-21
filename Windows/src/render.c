#include <stdio.h>
#include <SDL2/SDL.h>
#include <math.h>

#include "./constants.h"
#include "./globals.h"
#include "./abstract_data_types.h"
#include "./geometry_operations.h"
#include "./hierarchy_editor.h"
#include "./render.h"
#include "./texture_assets.h"

#define DEPTH_CLEAR_VALUE 1000000.0F
#define FRAMEBUFFER_PITCH (WINDOW_WIDTH * (int)sizeof(Uint32))

static float zBuffer[WINDOW_WIDTH * WINDOW_HEIGHT];
static Uint32 colorBuffer[WINDOW_WIDTH * WINDOW_HEIGHT];
static SDL_Texture* colorBufferTexture = NULL;
static int screenshotIndex = 0;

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

static Uint32 PackColor(Uint8 r, Uint8 g, Uint8 b) {
    return (255u << 24) | ((Uint32)r << 16) | ((Uint32)g << 8) | (Uint32)b;
}

static void DrawPointMarker(int x, int y) {
    SDL_Rect rect;
    rect.x = x - 2;
    rect.y = y - 2;
    rect.w = 5;
    rect.h = 5;
    SDL_RenderFillRect(my_renderer, &rect);
}

static float EdgeFunction(float ax, float ay, float bx, float by, float cx, float cy) {
    return (cx - ax) * (by - ay) - (cy - ay) * (bx - ax);
}

static int EnsureColorBufferTexture() {
    if(colorBufferTexture != NULL) {
        return TRUE;
    }

    colorBufferTexture = SDL_CreateTexture(
        my_renderer,
        SDL_PIXELFORMAT_ARGB8888,
        SDL_TEXTUREACCESS_STREAMING,
        WINDOW_WIDTH,
        WINDOW_HEIGHT
    );

    if(colorBufferTexture == NULL) {
        fprintf(stderr, "Error creating color buffer texture: %s\n", SDL_GetError());
        return FALSE;
    }

    return TRUE;
}

static void ClearFrameBuffers() {
    Uint32 backgroundColor = PackColor(30, 30, 30);

    for(int i = 0; i < WINDOW_WIDTH * WINDOW_HEIGHT; i++) {
        colorBuffer[i] = backgroundColor;
        zBuffer[i] = DEPTH_CLEAR_VALUE;
    }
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
    float firstWeight,
    float secondWeight,
    float thirdWeight
) {
    return (Vector3){
        first.x * firstWeight + second.x * secondWeight + third.x * thirdWeight,
        first.y * firstWeight + second.y * secondWeight + third.y * thirdWeight,
        first.z * firstWeight + second.z * secondWeight + third.z * thirdWeight
    };
}

static Vector3 FlatTriangleDiffuse(Triangle triangle) {
    Vector3 total = {0};
    for(int index = 0; index < 3; index++) {
        total = AddColor(total, triangle.vertex[index].diffuseLight);
    }
    return ScaleColor(total, 1.0F / 3.0F);
}

static void PerspectiveWeights(
    Triangle triangle,
    float barycentric0,
    float barycentric1,
    float barycentric2,
    float* perspective0,
    float* perspective1,
    float* perspective2
) {
    const float epsilon = 0.000001F;
    float w0 = triangle.vertex[0].w;
    float w1 = triangle.vertex[1].w;
    float w2 = triangle.vertex[2].w;
    if(fabsf(w0) <= epsilon || fabsf(w1) <= epsilon || fabsf(w2) <= epsilon) {
        *perspective0 = barycentric0;
        *perspective1 = barycentric1;
        *perspective2 = barycentric2;
        return;
    }

    float weighted0 = barycentric0 / w0;
    float weighted1 = barycentric1 / w1;
    float weighted2 = barycentric2 / w2;
    float denominator = weighted0 + weighted1 + weighted2;
    if(fabsf(denominator) <= epsilon) {
        *perspective0 = barycentric0;
        *perspective1 = barycentric1;
        *perspective2 = barycentric2;
        return;
    }

    *perspective0 = weighted0 / denominator;
    *perspective1 = weighted1 / denominator;
    *perspective2 = weighted2 / denominator;
}

static Vector3 ShadePixel(
    Triangle triangle,
    const Material* material,
    float weight0,
    float weight1,
    float weight2
) {
    Vector3 diffuse;
    Vector3 specular;
    if(renderMode == RENDER_MODE_UNLIT) {
        diffuse = (Vector3){1.0F, 1.0F, 1.0F};
        specular = (Vector3){0.0F, 0.0F, 0.0F};
    } else if(debugKey4 > 0) {
        diffuse = FlatTriangleDiffuse(triangle);
        specular = (Vector3){0.0F, 0.0F, 0.0F};
    } else {
        diffuse = InterpolateColor(
            triangle.vertex[0].diffuseLight,
            triangle.vertex[1].diffuseLight,
            triangle.vertex[2].diffuseLight,
            weight0,
            weight1,
            weight2
        );
        specular = InterpolateColor(
            triangle.vertex[0].specularLight,
            triangle.vertex[1].specularLight,
            triangle.vertex[2].specularLight,
            weight0,
            weight1,
            weight2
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
            triangle.vertex[0].uv.x * weight0 +
            triangle.vertex[1].uv.x * weight1 +
            triangle.vertex[2].uv.x * weight2;
        float v =
            triangle.vertex[0].uv.y * weight0 +
            triangle.vertex[1].uv.y * weight1 +
            triangle.vertex[2].uv.y * weight2;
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

static void RenderDebugOverlay(Triangle triangle) {
    SDL_Point p1 = {(int)triangle.vertex[0].x, (int)triangle.vertex[0].y};
    SDL_Point p2 = {(int)triangle.vertex[1].x, (int)triangle.vertex[1].y};
    SDL_Point p3 = {(int)triangle.vertex[2].x, (int)triangle.vertex[2].y};
    SDL_Point points[4] = {p1, p2, p3, p1};

    if(debugKey1 > 0) {
        SDL_SetRenderDrawColor(my_renderer, 255, 0, 0, 255);
        SDL_RenderDrawLine(
            my_renderer,
            (int)triangle.center.x,
            (int)triangle.center.y,
            (int)triangle.normal.x,
            (int)triangle.normal.y
        );
    }

    if(debugKey2 > 0) {
        SDL_SetRenderDrawColor(my_renderer, 0, 255, 0, 255);
        SDL_RenderDrawPoint(my_renderer, (int)triangle.center.x, (int)triangle.center.y);
    }

    if(debugKey3 > 0 || renderMode == RENDER_MODE_WIREFRAME) {
        SDL_SetRenderDrawColor(my_renderer, 210, 210, 210, 255);
        SDL_RenderDrawLines(my_renderer, points, 4);
    }

    if(renderMode == RENDER_MODE_VERTICES) {
        SDL_SetRenderDrawColor(my_renderer, 230, 230, 230, 255);
        DrawPointMarker((int)triangle.vertex[0].x, (int)triangle.vertex[0].y);
        DrawPointMarker((int)triangle.vertex[1].x, (int)triangle.vertex[1].y);
        DrawPointMarker((int)triangle.vertex[2].x, (int)triangle.vertex[2].y);
    }
}

static void RenderTriangle(Triangle triangle, const Material* material) {
    float x0 = triangle.vertex[0].x;
    float y0 = triangle.vertex[0].y;
    float z0 = triangle.vertex[0].z;
    float x1 = triangle.vertex[1].x;
    float y1 = triangle.vertex[1].y;
    float z1 = triangle.vertex[1].z;
    float x2 = triangle.vertex[2].x;
    float y2 = triangle.vertex[2].y;
    float z2 = triangle.vertex[2].z;

    float area = EdgeFunction(x0, y0, x1, y1, x2, y2);
    if(fabsf(area) <= 0.00001F) {
        return;
    }

    int minX = ClampInt((int)floorf(fminf(fminf(x0, x1), x2)), 0, WINDOW_WIDTH - 1);
    int maxX = ClampInt((int)ceilf(fmaxf(fmaxf(x0, x1), x2)), 0, WINDOW_WIDTH - 1);
    int minY = ClampInt((int)floorf(fminf(fminf(y0, y1), y2)), 0, WINDOW_HEIGHT - 1);
    int maxY = ClampInt((int)ceilf(fmaxf(fmaxf(y0, y1), y2)), 0, WINDOW_HEIGHT - 1);

    for(int y = minY; y <= maxY; y++) {
        for(int x = minX; x <= maxX; x++) {
            float px = (float)x + 0.5F;
            float py = (float)y + 0.5F;

            float w0 = EdgeFunction(x1, y1, x2, y2, px, py) / area;
            float w1 = EdgeFunction(x2, y2, x0, y0, px, py) / area;
            float w2 = EdgeFunction(x0, y0, x1, y1, px, py) / area;

            if(w0 >= 0.0F && w1 >= 0.0F && w2 >= 0.0F) {
                float depth = (w0 * z0) + (w1 * z1) + (w2 * z2);
                int bufferIndex = y * WINDOW_WIDTH + x;

                if(depth < zBuffer[bufferIndex]) {
                    float perspective0;
                    float perspective1;
                    float perspective2;
                    PerspectiveWeights(
                        triangle,
                        w0,
                        w1,
                        w2,
                        &perspective0,
                        &perspective1,
                        &perspective2
                    );
                    Vector3 color = ShadePixel(
                        triangle,
                        material,
                        perspective0,
                        perspective1,
                        perspective2
                    );
                    Uint8 r = (Uint8)color.x;
                    Uint8 g = (Uint8)color.y;
                    Uint8 b = (Uint8)color.z;

                    zBuffer[bufferIndex] = depth;
                    colorBuffer[bufferIndex] = PackColor(r, g, b);
                    metricRasterizedPixels++;
                }
            }
        }
    }
}

static void RenderObj(Obj3D* obj) {
    if(obj == NULL) {
        return;
    }

    if(renderMode == RENDER_MODE_WIREFRAME || renderMode == RENDER_MODE_VERTICES) {
        return;
    }

    for(int i = 0; i < obj->mesh2DWindowSpace->triangleCount; i++) {
        RenderTriangle(obj->mesh2DWindowSpace->triangle[i], &obj->material);
    }
}

static void RenderDebugObj(Obj3D* obj) {
    if(obj == NULL) {
        return;
    }

    for(int i = 0; i < obj->mesh2DWindowSpace->triangleCount; i++) {
        RenderDebugOverlay(obj->mesh2DWindowSpace->triangle[i]);
    }
}

static void RenderComponentNode(ComponentNode* node, void* userData) {
    (void)userData;

    if(node == NULL) {
        return;
    }

    RenderObj(node->obj);
}

static void RenderDebugComponentNode(ComponentNode* node, void* userData) {
    (void)userData;

    if(node == NULL) {
        return;
    }

    RenderDebugObj(node->obj);
}

static int ProjectHierarchyPoint(Vector4 worldPoint, int* x, int* y) {
    if(worldPoint.z <= zNear) {
        return FALSE;
    }

    Vector4 projected = MulMatrix4Vector3(worldPoint, projectionMatrix);

    *x = (int)((projected.x + 1.0F) * 0.5F * (float)WINDOW_WIDTH);
    *y = (int)((projected.y + 1.0F) * 0.5F * (float)WINDOW_HEIGHT);

    if(*x < 0 || *x >= WINDOW_WIDTH || *y < 0 || *y >= WINDOW_HEIGHT) {
        return FALSE;
    }

    return TRUE;
}

static void RenderHierarchyLink(ComponentNode* parent, ComponentNode* child, void* userData) {
    (void)userData;

    if(parent == NULL || child == NULL) {
        return;
    }

    Vector4 parentPoint = GetTransformWorldPosition(&parent->transform);
    Vector4 childPoint = GetTransformWorldPosition(&child->transform);
    int parentX;
    int parentY;
    int childX;
    int childY;

    if(
        ProjectHierarchyPoint(parentPoint, &parentX, &parentY) &&
        ProjectHierarchyPoint(childPoint, &childX, &childY)
    ) {
        SDL_SetRenderDrawColor(my_renderer, 255, 230, 80, 255);
        SDL_RenderDrawLine(my_renderer, parentX, parentY, childX, childY);
        SDL_SetRenderDrawColor(my_renderer, 80, 230, 255, 255);
        DrawPointMarker(childX, childY);
    }
}

static void RenderSelectedComponent(void) {
    ComponentNode* selected = HierarchyEditorGetSelectedNode();
    if(selected == NULL) {
        return;
    }

    Vector4 worldPoint = GetTransformWorldPosition(&selected->transform);
    int x;
    int y;
    if(!ProjectHierarchyPoint(worldPoint, &x, &y)) {
        return;
    }

    SDL_SetRenderDrawColor(my_renderer, 255, 72, 166, 255);
    SDL_RenderDrawLine(my_renderer, x - 8, y, x + 8, y);
    SDL_RenderDrawLine(my_renderer, x, y - 8, x, y + 8);
    SDL_Rect marker = {x - 5, y - 5, 11, 11};
    SDL_RenderDrawRect(my_renderer, &marker);
}

static void SaveScreenshot() {
    char fileName[64];
    snprintf(fileName, sizeof(fileName), "engine_capture_%03d.bmp", screenshotIndex);
    while(screenshotIndex < 1000) {
        FILE* existingFile;
        snprintf(fileName, sizeof(fileName), "engine_capture_%03d.bmp", screenshotIndex++);
        existingFile = fopen(fileName, "rb");
        if(existingFile == NULL) {
            break;
        }
        fclose(existingFile);
    }

    SDL_Surface* surface = SDL_CreateRGBSurfaceWithFormat(
        0,
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        32,
        SDL_PIXELFORMAT_ARGB8888
    );

    if(surface == NULL) {
        fprintf(stderr, "Error creating screenshot surface: %s\n", SDL_GetError());
        return;
    }

    if(SDL_RenderReadPixels(my_renderer, NULL, SDL_PIXELFORMAT_ARGB8888, surface->pixels, surface->pitch) != 0) {
        fprintf(stderr, "Error reading renderer pixels: %s\n", SDL_GetError());
        SDL_FreeSurface(surface);
        return;
    }

    if(SDL_SaveBMP(surface, fileName) != 0) {
        fprintf(stderr, "Error saving screenshot: %s\n", SDL_GetError());
    } else {
        fprintf(stderr, "Saved screenshot: %s\n", fileName);
    }

    SDL_FreeSurface(surface);
}

void render(void) {
    Uint64 renderStart = SDL_GetPerformanceCounter();

    if(!EnsureColorBufferTexture()) {
        return;
    }

    metricRasterizedPixels = 0;

    ClearFrameBuffers();
    if(my_scene_root != NULL) {
        TraverseComponentTree(my_scene_root, RenderComponentNode, NULL);
    } else {
        RenderObj(my_obj);
    }

    SDL_UpdateTexture(colorBufferTexture, NULL, colorBuffer, FRAMEBUFFER_PITCH);

    SDL_SetRenderDrawColor(my_renderer, 30, 30, 30, 255);
    SDL_RenderClear(my_renderer);
    SDL_RenderCopy(my_renderer, colorBufferTexture, NULL, NULL);
    if(my_scene_root != NULL) {
        TraverseComponentTree(my_scene_root, RenderDebugComponentNode, NULL);
    } else {
        RenderDebugObj(my_obj);
    }

    if(debugHierarchy > 0 && my_scene_root != NULL) {
        TraverseComponentLinks(my_scene_root, RenderHierarchyLink, NULL);
    }
    RenderSelectedComponent();

    if(requestScreenshot) {
        SaveScreenshot();
        requestScreenshot = FALSE;
    }

    SDL_RenderPresent(my_renderer);

    Uint64 renderEnd = SDL_GetPerformanceCounter();
    metricRenderMs = (float)((double)(renderEnd - renderStart) * 1000.0 / (double)SDL_GetPerformanceFrequency());
}

void DestroyRenderResources(void) {
    if(colorBufferTexture != NULL) {
        SDL_DestroyTexture(colorBufferTexture);
        colorBufferTexture = NULL;
    }
}
