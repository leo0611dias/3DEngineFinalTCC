#ifndef MECHANICAL_ARM_SCENE_H
#define MECHANICAL_ARM_SCENE_H

#include "./abstract_data_types.h"

ComponentNode* BuildArmScene(void);
void AnimateMechanicalArm(ComponentNode* node, float time);

#endif
