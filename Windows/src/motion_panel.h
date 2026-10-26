#ifndef MOTION_PANEL_H
#define MOTION_PANEL_H

#include <stdint.h>

#include "./abstract_data_types.h"

/* Draws, inside the 3D frame, the live rotation of every animated joint of the hierarchy. */
void MotionPanelDraw(
    uint32_t* pixels,
    int width,
    int height,
    ComponentNode* root,
    const ComponentNode* selected,
    const char* sceneName
);

#endif
