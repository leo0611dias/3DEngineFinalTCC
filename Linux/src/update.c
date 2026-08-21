#include <math.h>
#include <stdio.h>
#include <SDL2/SDL.h>

#include "./abstract_data_types.h"
#include "./constants.h"
#include "./geometry_operations.h"
#include "./globals.h"
#include "./hierarchy_editor.h"
#include "./scene_lighting.h"
#include "./scene_registry.h"
#include "./update.h"

#define TITLE_UPDATE_INTERVAL_MS 500
#define KEYBOARD_ROTATION_SPEED 0.9F
#define KEYBOARD_TRANSLATION_SPEED 1.0F

static const char* GetSceneModeName(SceneDemoMode sceneMode) {
    const SceneDescriptor* descriptor = FindSceneDescriptorByMode(sceneMode);
    return descriptor != NULL ? descriptor->displayName : "Mesh";
}

static SceneAnimator SelectAnimation(SceneDemoMode sceneMode) {
    const SceneDescriptor* descriptor = FindSceneDescriptorByMode(sceneMode);
    return descriptor != NULL ? descriptor->animate : NULL;
}

static void UpdateComponentTreePose(
    ComponentNode* node,
    float time,
    SceneAnimator animation,
    int animationEnabled
) {
    if(node == NULL) {
        return;
    }

    ResetComponentToBindPose(node);
    if(animationEnabled && animation != NULL) {
        animation(node, time);
    }
    ApplyComponentManualTransform(node);

    ComponentNode* child = node->firstChild;
    while(child != NULL) {
        UpdateComponentTreePose(child, time, animation, animationEnabled);
        child = child->nextSibling;
    }
}

static void UpdateSceneComponentPoses(
    ComponentNode* root,
    SceneDemoMode sceneMode,
    float elapsedTime,
    int animationEnabled
) {
    UpdateComponentTreePose(root, elapsedTime, SelectAnimation(sceneMode), animationEnabled);
}

static int lastFrameTime = 0;
static int lastTitleUpdateTime = 0;
static int framesSinceTitleUpdate = 0;

static float CounterDeltaMs(Uint64 start, Uint64 end) {
    return (float)((double)(end - start) * 1000.0 / (double)SDL_GetPerformanceFrequency());
}

static float BeginFrame(void) {
    int elapsedSinceLastFrame = SDL_GetTicks() - lastFrameTime;
    int timeToWait = FRAME_TARGET_TIME - elapsedSinceLastFrame;

    if(timeToWait > 0 && timeToWait <= FRAME_TARGET_TIME) {
        SDL_Delay(timeToWait);
    }

    int currentTime = SDL_GetTicks();
    float deltaTime = (currentTime - lastFrameTime) / 1000.0F;
    lastFrameTime = currentTime;
    return deltaTime;
}

static void ApplyInputToScene(float deltaTime) {
    ComponentNode* controlledNode = my_scene_root;
    if((SDL_GetModState() & KMOD_SHIFT) != 0) {
        ComponentNode* selectedNode = HierarchyEditorGetSelectedNode();
        if(selectedNode != NULL) {
            controlledNode = selectedNode;
        }
    }

    if(controlledNode != NULL) {
        RotateComponentManually(
            controlledNode,
            (KEYBOARD_ROTATION_SPEED * deltaTime) * inputRotateX,
            (KEYBOARD_ROTATION_SPEED * deltaTime) * inputRotateY,
            (KEYBOARD_ROTATION_SPEED * deltaTime) * inputRotateZ
        );
        TranslateComponentManually(
            controlledNode,
            KEYBOARD_TRANSLATION_SPEED * inputMoveX * deltaTime,
            KEYBOARD_TRANSLATION_SPEED * inputMoveY * deltaTime,
            KEYBOARD_TRANSLATION_SPEED * inputMoveZ * deltaTime
        );
        return;
    }

    if(my_obj != NULL) {
        my_obj->transform.rotation.x += (0.7F * deltaTime) * inputRotateX;
        my_obj->transform.rotation.y += (0.7F * deltaTime) * inputRotateY;
        my_obj->transform.rotation.z += (0.7F * deltaTime) * inputRotateZ;
        my_obj->transform.position.x += inputMoveX * deltaTime;
        my_obj->transform.position.y += inputMoveY * deltaTime;
        my_obj->transform.position.z += inputMoveZ * deltaTime;
    }
}

static void ApplyRenderTuning(float deltaTime) {
    renderSpecAmount += (0.5F * deltaTime) * slider1;
    renderSpecLowLimit += (0.5F * deltaTime) * slider2;
    renderShadowLowLimit += (0.5F * deltaTime) * slider3;
}

static void PrepareObject(Obj3D* object, void* userData) {
    (void)userData;

    if(object == NULL) {
        return;
    }

    CopyMesh(object->meshBufferOut, object->meshImported);
    SyncObjPivotToTransform(object);
}

static void TransformObject(Obj3D* object, void* userData) {
    (void)userData;

    if(object == NULL) {
        return;
    }

    Matrix4 worldMatrix = GetTransformWorldMatrix(&object->transform);
    ApplyMatrixToObj(object, worldMatrix);
    UpdateTriangleCenter(object);
    SyncObjPivotToTransform(object);
}

static void ProjectObject(Obj3D* object, void* userData) {
    (void)userData;

    if(object != NULL) {
        ProjectObjMesh(object, projectionMatrix);
    }
}

static void LightObject(Obj3D* object, void* userData) {
    (void)userData;

    if(object == NULL) {
        return;
    }

    SceneLightingApply(object);
}

static void CalculateObjectVisibility(Obj3D* object, void* userData) {
    (void)userData;

    if(object == NULL) {
        return;
    }

    BackfaceCullingMesh2D(object);
    ResizeMesh2D(object);
}

static void AccumulateObjectMetrics(Obj3D* object, void* userData) {
    (void)userData;

    if(object == NULL) {
        return;
    }

    metricTotalTriangles += object->triangleCount;
    metricVisibleTriangles += object->mesh2DWindowSpace->triangleCount;
}

static void ForEachSceneObject(Obj3DCallback callback) {
    if(my_scene_root != NULL) {
        ForEachComponentObj(my_scene_root, callback, NULL);
    } else {
        callback(my_obj, NULL);
    }
}

static Uint64 RunTimedPipelineStage(
    Obj3DCallback stage,
    float* elapsedMilliseconds,
    Uint64 stageStart
) {
    ForEachSceneObject(stage);
    Uint64 stageEnd = SDL_GetPerformanceCounter();
    *elapsedMilliseconds = CounterDeltaMs(stageStart, stageEnd);
    return stageEnd;
}

static void UpdateTriangleMetrics(void) {
    metricVisibleTriangles = 0;
    metricTotalTriangles = 0;
    ForEachSceneObject(AccumulateObjectMetrics);
}

static void HandleAutomatedActions(int currentTime) {
    if(autoScreenshotDelayMs >= 0 && !autoScreenshotTaken && currentTime >= autoScreenshotDelayMs) {
        requestScreenshot = TRUE;
        autoScreenshotTaken = TRUE;
    }

    if(autoExitDelayMs >= 0 && currentTime >= autoExitDelayMs) {
        game_is_running = FALSE;
    }
}

static void WriteMetricsRow(int currentTime, float framesPerSecond) {
    if(metricLogFile == NULL) {
        return;
    }

    fprintf(
        metricLogFile,
        "%d,%.2f,%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f\n",
        currentTime,
        framesPerSecond,
        metricVisibleTriangles,
        metricTotalTriangles,
        metricRasterizedPixels,
        metricUpdateMs,
        metricRenderMs,
        metricSetupMs,
        metricTransformMs,
        metricProjectionMs,
        metricLightingMs,
        metricVisibilityMs
    );
    fflush(metricLogFile);
}

static void UpdateWindowTitle(int currentTime) {
    framesSinceTitleUpdate++;
    int titleElapsedTime = currentTime - lastTitleUpdateTime;
    if(titleElapsedTime < TITLE_UPDATE_INTERVAL_MS) {
        return;
    }

    float framesPerSecond =
        (float)framesSinceTitleUpdate * 1000.0F /
        (float)titleElapsedTime;
    char title[384];

    snprintf(
        title,
        sizeof(title),
        "3D Engine | %s | FPS %.1f | Nodes %d | Lights %d | Depth %d | Tri %d/%d | Pix %d | Upd %.2f | Ren %.2f | Prep %.2f | Geo %.2f | Prj %.2f | Luz %.2f | Vis %.2f",
        GetSceneModeName(sceneDemoMode),
        framesPerSecond,
        CountComponentNodes(my_scene_root),
        CountComponentLights(my_scene_root),
        GetComponentTreeDepth(my_scene_root),
        metricVisibleTriangles,
        metricTotalTriangles,
        metricRasterizedPixels,
        metricUpdateMs,
        metricRenderMs,
        metricSetupMs,
        metricTransformMs,
        metricProjectionMs,
        metricLightingMs,
        metricVisibilityMs
    );

    SDL_SetWindowTitle(my_window, title);
    WriteMetricsRow(currentTime, framesPerSecond);

    lastTitleUpdateTime = currentTime;
    framesSinceTitleUpdate = 0;
}

void update(void) {
    float deltaTime = BeginFrame();
    Uint64 updateStart = SDL_GetPerformanceCounter();
    int animationEnabled = !HierarchyEditorIsAnimationPaused();

    ApplyInputToScene(deltaTime);
    if(animationEnabled) {
        sceneElapsedTime += deltaTime;
    }
    UpdateSceneComponentPoses(my_scene_root, sceneDemoMode, sceneElapsedTime, animationEnabled);
    ApplyRenderTuning(deltaTime);
    SceneLightingBeginFrame(my_scene_root);

    Uint64 stageStart = updateStart;
    stageStart = RunTimedPipelineStage(PrepareObject, &metricSetupMs, stageStart);
    stageStart = RunTimedPipelineStage(TransformObject, &metricTransformMs, stageStart);
    stageStart = RunTimedPipelineStage(ProjectObject, &metricProjectionMs, stageStart);
    stageStart = RunTimedPipelineStage(LightObject, &metricLightingMs, stageStart);
    RunTimedPipelineStage(CalculateObjectVisibility, &metricVisibilityMs, stageStart);

    UpdateTriangleMetrics();
    metricUpdateMs = CounterDeltaMs(updateStart, SDL_GetPerformanceCounter());

    int currentTime = SDL_GetTicks();
    HandleAutomatedActions(currentTime);
    UpdateWindowTitle(currentTime);
}
