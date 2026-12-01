#include <stdio.h>
#include <SDL2/SDL.h>
#include <math.h>

#include "./constants.h"
#include "./globals.h"
#include "./abstract_data_types.h"
#include "./geometry_operations.h"
#include "./hierarchy_editor.h"
#include "./motion_panel.h"
#include "./rasterizer.h"
#include "./render.h"
#include "./scene_registry.h"

#define DEPTH_CLEAR_VALUE 1000000.0F
#define FRAMEBUFFER_PITCH (WINDOW_WIDTH * (int)sizeof(Uint32))

static float zBuffer[WINDOW_WIDTH * WINDOW_HEIGHT];
static Uint32 colorBuffer[WINDOW_WIDTH * WINDOW_HEIGHT];
static SDL_Texture* colorBufferTexture = NULL;
static int screenshotIndex = 0;

static void DrawPointMarker(int x, int y) {
    SDL_Rect rect;
    rect.x = x - 2;
    rect.y = y - 2;
    rect.w = 5;
    rect.h = 5;
    SDL_RenderFillRect(my_renderer, &rect);
}

static int EnsureColorBufferTexture(void) {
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

static void ClearFrameBuffers(void) {
    Uint32 backgroundColor = PackColor(30, 30, 30);

    for(int i = 0; i < WINDOW_WIDTH * WINDOW_HEIGHT; i++) {
        colorBuffer[i] = backgroundColor;
        zBuffer[i] = DEPTH_CLEAR_VALUE;
    }
}

static void RenderDebugOverlay(const Triangle* triangle) {
    SDL_Point p1 = {(int)triangle->vertex[0].x, (int)triangle->vertex[0].y};
    SDL_Point p2 = {(int)triangle->vertex[1].x, (int)triangle->vertex[1].y};
    SDL_Point p3 = {(int)triangle->vertex[2].x, (int)triangle->vertex[2].y};
    SDL_Point points[4] = {p1, p2, p3, p1};

    if(showNormals) {
        SDL_SetRenderDrawColor(my_renderer, 255, 0, 0, 255);
        SDL_RenderDrawLine(
            my_renderer,
            (int)triangle->center.x,
            (int)triangle->center.y,
            (int)triangle->normal.x,
            (int)triangle->normal.y
        );
    }

    if(showTriangleCenters) {
        SDL_SetRenderDrawColor(my_renderer, 0, 255, 0, 255);
        SDL_RenderDrawPoint(my_renderer, (int)triangle->center.x, (int)triangle->center.y);
    }

    if(showWireframeOverlay || renderMode == RENDER_MODE_WIREFRAME) {
        SDL_SetRenderDrawColor(my_renderer, 210, 210, 210, 255);
        SDL_RenderDrawLines(my_renderer, points, 4);
    }

    if(renderMode == RENDER_MODE_VERTICES) {
        SDL_SetRenderDrawColor(my_renderer, 230, 230, 230, 255);
        DrawPointMarker((int)triangle->vertex[0].x, (int)triangle->vertex[0].y);
        DrawPointMarker((int)triangle->vertex[1].x, (int)triangle->vertex[1].y);
        DrawPointMarker((int)triangle->vertex[2].x, (int)triangle->vertex[2].y);
    }
}

static void RenderComponentNode(ComponentNode* node, void* userData) {
    FrameTarget* target = (FrameTarget*)userData;
    Obj3D* obj = node->obj;

    if(obj == NULL || renderMode == RENDER_MODE_WIREFRAME || renderMode == RENDER_MODE_VERTICES) {
        return;
    }

    for(int i = 0; i < obj->mesh2DWindowSpace->triangleCount; i++) {
        metricRasterizedPixels += RasterizeTriangle(&obj->mesh2DWindowSpace->triangle[i], &obj->material, target);
    }
}

static void RenderDebugComponentNode(ComponentNode* node, void* userData) {
    (void)userData;

    if(node->obj == NULL) {
        return;
    }

    for(int i = 0; i < node->obj->mesh2DWindowSpace->triangleCount; i++) {
        RenderDebugOverlay(&node->obj->mesh2DWindowSpace->triangle[i]);
    }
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

    int parentX;
    int parentY;
    int childX;
    int childY;

    if(
        ProjectHierarchyPoint(GetComponentWorldPosition(parent), &parentX, &parentY) &&
        ProjectHierarchyPoint(GetComponentWorldPosition(child), &childX, &childY)
    ) {
        SDL_SetRenderDrawColor(my_renderer, 255, 230, 80, 255);
        SDL_RenderDrawLine(my_renderer, parentX, parentY, childX, childY);
        SDL_SetRenderDrawColor(my_renderer, 80, 230, 255, 255);
        DrawPointMarker(childX, childY);
    }
}

static void RenderSelectedComponent(void) {
    ComponentNode* selected = HierarchyEditorGetSelectedNode();
    if(selected == NULL || !HierarchyEditorIsVisible()) {
        return;
    }

    int x;
    int y;
    if(!ProjectHierarchyPoint(GetComponentWorldPosition(selected), &x, &y)) {
        return;
    }

    SDL_SetRenderDrawColor(my_renderer, 255, 72, 166, 255);
    SDL_RenderDrawLine(my_renderer, x - 8, y, x + 8, y);
    SDL_RenderDrawLine(my_renderer, x, y - 8, x, y + 8);
    SDL_Rect marker = {x - 5, y - 5, 11, 11};
    SDL_RenderDrawRect(my_renderer, &marker);
}

static const char* CurrentSceneName(void) {
    const SceneDescriptor* descriptor = FindSceneDescriptorByMode(sceneDemoMode);
    return descriptor != NULL ? descriptor->displayName : "Mesh";
}

static void SaveScreenshot(void) {
    char fileName[64];
    do {
        snprintf(fileName, sizeof(fileName), "engine_capture_%03d.bmp", screenshotIndex++);
        FILE* existingFile = fopen(fileName, "rb");
        if(existingFile == NULL) {
            break;
        }
        fclose(existingFile);
    } while(screenshotIndex < 1000);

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
    FrameTarget target = {colorBuffer, zBuffer, WINDOW_WIDTH, WINDOW_HEIGHT};
    TraverseComponentTree(my_scene_root, RenderComponentNode, &target);

    if(showMotionPanel) {
        MotionPanelDraw(
            colorBuffer,
            WINDOW_WIDTH,
            WINDOW_HEIGHT,
            my_scene_root,
            HierarchyEditorGetSelectedNode(),
            CurrentSceneName()
        );
    }

    SDL_UpdateTexture(colorBufferTexture, NULL, colorBuffer, FRAMEBUFFER_PITCH);

    SDL_SetRenderDrawColor(my_renderer, 30, 30, 30, 255);
    SDL_RenderClear(my_renderer);
    SDL_RenderCopy(my_renderer, colorBufferTexture, NULL, NULL);
    TraverseComponentTree(my_scene_root, RenderDebugComponentNode, NULL);

    if(showHierarchyLinks) {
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
