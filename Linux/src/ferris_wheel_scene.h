#ifndef FERRIS_WHEEL_SCENE_H
#define FERRIS_WHEEL_SCENE_H

#include "./abstract_data_types.h"

ComponentNode* BuildFerrisWheelScene(void);
void AnimateFerrisWheel(ComponentNode* node, float time);

#endif
