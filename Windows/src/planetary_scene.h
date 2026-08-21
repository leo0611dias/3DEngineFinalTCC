#ifndef PLANETARY_SCENE_H
#define PLANETARY_SCENE_H

#include "./abstract_data_types.h"

ComponentNode* BuildPlanetaryScene(void);
void AnimatePlanetarySystem(ComponentNode* node, float time);

#endif
