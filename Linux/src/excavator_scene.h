#ifndef EXCAVATOR_SCENE_H
#define EXCAVATOR_SCENE_H

#include "./abstract_data_types.h"

ComponentNode* BuildExcavatorScene(void);
void AnimateExcavator(ComponentNode* node, float time);

#endif
