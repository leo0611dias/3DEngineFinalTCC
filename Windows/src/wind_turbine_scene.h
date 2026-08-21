#ifndef WIND_TURBINE_SCENE_H
#define WIND_TURBINE_SCENE_H

#include "./abstract_data_types.h"

ComponentNode* BuildTurbineScene(void);
void AnimateTurbine(ComponentNode* node, float time);

#endif
