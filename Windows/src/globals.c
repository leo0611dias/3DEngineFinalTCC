#include <stdio.h>
#include <SDL2/SDL.h>

#include "./abstract_data_types.h"
#include "./constants.h"
#include "./globals.h"

SDL_Window* my_window = NULL;
SDL_Renderer* my_renderer = NULL;

int game_is_running = FALSE;

Mesh* my_mesh = NULL;
Obj3D* my_obj = NULL;
ComponentNode* my_scene_root = NULL;
SceneDemoMode sceneDemoMode = SCENE_DEMO_MESH;
float sceneElapsedTime = 0.0F;

Matrix4 projectionMatrix = {{{0}}};
Vector4 vector4Null = {0};

float zNear = 0.0F;
float zFar = 0.0F;
float fov = 0.0F;
float aspectRatio = 0.0F;
float fovRad = 0.0F;

float inputMoveX = 0.0F;
float inputMoveY = 0.0F;
float inputMoveZ = 0.0F;
float inputRotateX = 0.0F;
float inputRotateY = 0.0F;
float inputRotateZ = 0.0F;

int debugKey1 = -1;
int debugKey2 = -1;
int debugKey3 = -1;
int debugKey4 = -1;
int debugHierarchy = -1;
RenderMode renderMode = RENDER_MODE_SHADED;

int requestScreenshot = FALSE;
int autoScreenshotDelayMs = -1;
int autoScreenshotTaken = FALSE;
int autoExitDelayMs = -1;

int slider1 = 0;
int slider2 = 0;
int slider3 = 0;

float renderSpecAmount = 0.0F;
float renderSpecLowLimit = 0.0F;
float renderShadowLowLimit = 0.0F;

float metricUpdateMs = 0.0F;
float metricRenderMs = 0.0F;
float metricSetupMs = 0.0F;
float metricTransformMs = 0.0F;
float metricProjectionMs = 0.0F;
float metricLightingMs = 0.0F;
float metricVisibilityMs = 0.0F;
int metricVisibleTriangles = 0;
int metricTotalTriangles = 0;
int metricRasterizedPixels = 0;
FILE* metricLogFile = NULL;
