#include "./editor_scene.h"
#include "./scene_primitives.h"

ComponentNode* BuildEditorScene(void) {
    ComponentNode* root = CreateDemoRoot("scene_root", 0.0F, 0.0F, 5.0F, 0.0F);
    return FinishScene(root, "empty editor scene");
}
