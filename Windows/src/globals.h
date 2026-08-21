#ifndef GLOBALS
#define GLOBALS

#include <stdio.h>
#include <SDL2/SDL.h>

#include "./constants.h"
#include "./abstract_data_types.h"

extern SDL_Window* my_window;
extern SDL_Renderer* my_renderer;

extern int game_is_running;

extern Mesh* my_mesh;
extern Obj3D* my_obj;
extern ComponentNode* my_scene_root;
extern SceneDemoMode sceneDemoMode;
extern float sceneElapsedTime;

extern Matrix4 projectionMatrix;
extern Vector4 vector4Null;


extern float zNear;
extern float zFar;
extern float fov;
extern float aspectRatio;
extern float fovRad;

extern float inputMoveX;
extern float inputMoveY;
extern float inputMoveZ;
extern float inputRotateX;
extern float inputRotateY;
extern float inputRotateZ;
extern int debugKey1;
extern int debugKey2;
extern int debugKey3;
extern int debugKey4;
extern int debugHierarchy;
extern RenderMode renderMode;
extern int requestScreenshot;
extern int autoScreenshotDelayMs;
extern int autoScreenshotTaken;
extern int autoExitDelayMs;

extern int slider1;
extern int slider2;
extern int slider3;

extern float renderSpecAmount;
extern float renderSpecLowLimit;
extern float renderShadowLowLimit;

extern float metricUpdateMs;
extern float metricRenderMs;
extern float metricSetupMs;
extern float metricTransformMs;
extern float metricProjectionMs;
extern float metricLightingMs;
extern float metricVisibilityMs;
extern int metricVisibleTriangles;
extern int metricTotalTriangles;
extern int metricRasterizedPixels;
extern FILE* metricLogFile;

#endif
