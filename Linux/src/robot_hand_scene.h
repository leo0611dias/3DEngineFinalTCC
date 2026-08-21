#ifndef ROBOT_HAND_SCENE_H
#define ROBOT_HAND_SCENE_H

#include "./abstract_data_types.h"

ComponentNode* BuildRobotHandScene(void);
void AnimateRobotHand(ComponentNode* node, float time);

#endif
