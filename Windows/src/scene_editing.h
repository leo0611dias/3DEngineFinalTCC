#ifndef SCENE_EDITING_H
#define SCENE_EDITING_H

#include "./abstract_data_types.h"

ComponentNode* SceneAddShape(
    ComponentNode* root,
    ComponentNode* parent,
    ShapeType type
);
ComponentNode* SceneAddLight(
    ComponentNode* root,
    ComponentNode* parent,
    LightType type
);
ComponentNode* SceneRemoveNode(ComponentNode* root, ComponentNode* node);

#endif
