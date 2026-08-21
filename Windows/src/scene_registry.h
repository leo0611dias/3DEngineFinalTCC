#ifndef SCENE_REGISTRY_H
#define SCENE_REGISTRY_H

#include <stddef.h>

#include "./abstract_data_types.h"
#include "./constants.h"

typedef ComponentNode* (*SceneBuilder)(void);
typedef void (*SceneAnimator)(ComponentNode* node, float time);

typedef struct sceneDescriptor {
    SceneDemoMode mode;
    const char* argument;
    const char* displayName;
    const char* helpText;
    SceneBuilder build;
    SceneAnimator animate;
} SceneDescriptor;

size_t GetSceneDescriptorCount(void);
const SceneDescriptor* GetSceneDescriptorAt(size_t index);
const SceneDescriptor* FindSceneDescriptorByMode(SceneDemoMode mode);
const SceneDescriptor* FindSceneDescriptorByArgument(const char* argument);

#endif
