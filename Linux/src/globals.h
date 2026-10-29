#ifndef GLOBALS
#define GLOBALS

#include <stdio.h>
#include <SDL2/SDL.h>

#include "./constants.h"
#include "./abstract_data_types.h"

extern SDL_Window* my_window;
extern SDL_Renderer* my_renderer;

extern int game_is_running;

extern ComponentNode* my_scene_root;
extern SceneDemoMode sceneDemoMode;
extern float sceneElapsedTime;
/* Scene asked by the editor buttons or F2-F9, applied by the main loop (-1 = none). */
extern int requestedSceneMode;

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

/* Debug toggles (keys 1-7). */
extern int showNormals;
extern int showTriangleCenters;
extern int showWireframeOverlay;
extern int useFlatShading;
extern int showHierarchyLinks;
extern int showMotionPanel;
extern RenderMode renderMode;
extern int requestScreenshot;
extern int autoScreenshotDelayMs;
extern int autoScreenshotTaken;
extern int autoExitDelayMs;

/* Render tuning axes (-1, 0 or 1) driven by Z/X, C/V and B/N. */
extern int specularAmountInput;
extern int specularThresholdInput;
extern int shadowLiftInput;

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
