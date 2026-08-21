#ifndef SCENE_LIGHTING_H
#define SCENE_LIGHTING_H

#include "./abstract_data_types.h"

ComponentNode* CreateLightNode(LightType type, const char* name);
int AddDefaultSceneLight(ComponentNode* root);
void SceneLightingBeginFrame(ComponentNode* root);
void SceneLightingApply(Obj3D* object);
int SceneLightingGetActiveCount(void);
const char* GetLightTypeName(LightType type);

#endif
