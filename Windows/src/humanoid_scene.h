#ifndef HUMANOID_SCENE_H
#define HUMANOID_SCENE_H

#include "./abstract_data_types.h"

ComponentNode* BuildHumanoidScene(void);
void AnimateHumanoid(ComponentNode* node, float time);

#endif
