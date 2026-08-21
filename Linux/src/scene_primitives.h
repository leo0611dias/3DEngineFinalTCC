#ifndef SCENE_PRIMITIVES_H
#define SCENE_PRIMITIVES_H

#include "./abstract_data_types.h"

Vector4 SceneVector(float x, float y, float z);
ComponentNode* CreateSceneCuboid(
    const char* name,
    ComponentAnimationRole role,
    float minX,
    float maxX,
    float minY,
    float maxY,
    float minZ,
    float maxZ,
    float red,
    float green,
    float blue
);
ComponentNode* CreateSceneOctahedron(
    const char* name,
    ComponentAnimationRole role,
    float radiusX,
    float radiusY,
    float radiusZ,
    float red,
    float green,
    float blue
);
ComponentNode* CreateScenePivot(const char* name, ComponentAnimationRole role);
void AttachSceneChild(ComponentNode* parent, ComponentNode* child);
void PrintSceneSummary(const char* label, ComponentNode* root);
ComponentNode* CreateDemoRoot(
    const char* name,
    float x,
    float y,
    float z,
    float rotationY
);
ComponentNode* FinishScene(ComponentNode* root, const char* label);

#endif
