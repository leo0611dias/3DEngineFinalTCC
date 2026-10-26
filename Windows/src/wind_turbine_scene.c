#include <math.h>
#include <stdio.h>

#include "./wind_turbine_scene.h"
#include "./scene_primitives.h"

/* Animation roles of this scene (COMPONENT_ROLE_NONE = 0 marks static parts). */
enum windTurbineRole {
    TURBINE_NACELLE = 1,
    TURBINE_HUB
};

#define DEMO_PI 3.14159265358979323846F

ComponentNode* BuildTurbineScene(void) {
    ComponentNode* root = CreateDemoRoot("turbine_root", 0.0F, 0.15F, 6.3F, 0.16F);

    ComponentNode* foundation = CreateSceneCuboid("foundation", COMPONENT_ROLE_NONE, -0.52F, 0.52F, -0.10F, 0.10F, -0.42F, 0.42F, 0.26F, 0.30F, 0.34F);
    foundation->transform.position = SceneVector(0.0F, 1.08F, 0.0F);
    AttachSceneChild(root, foundation);

    ComponentNode* tower = CreateSceneCuboid("tower", COMPONENT_ROLE_NONE, -0.10F, 0.10F, -1.16F, 1.04F, -0.10F, 0.10F, 0.76F, 0.80F, 0.84F);
    AttachSceneChild(root, tower);

    ComponentNode* nacelle = CreateSceneCuboid("nacelle", TURBINE_NACELLE, -0.32F, 0.32F, -0.13F, 0.13F, -0.20F, 0.20F, 0.32F, 0.52F, 0.72F);
    nacelle->transform.position = SceneVector(0.0F, -1.16F, 0.0F);
    AttachSceneChild(tower, nacelle);

    ComponentNode* hub = CreateSceneOctahedron("rotor_hub", TURBINE_HUB, 0.17F, 0.17F, 0.17F, 0.92F, 0.66F, 0.12F);
    hub->transform.position = SceneVector(0.0F, 0.0F, -0.29F);
    AttachSceneChild(nacelle, hub);

    for(int bladeIndex = 0; bladeIndex < 3; bladeIndex++) {
        char name[COMPONENT_NAME_MAX];
        snprintf(name, sizeof(name), "rotor_blade_%d", bladeIndex + 1);

        ComponentNode* blade = CreateSceneCuboid(name, COMPONENT_ROLE_NONE, -0.065F, 0.065F, -0.96F, -0.15F, -0.035F, 0.035F, 0.82F, 0.88F, 0.94F);
        blade->transform.rotation.z = ((2.0F * DEMO_PI) / 3.0F) * (float)bladeIndex;
        AttachSceneChild(hub, blade);
    }

    return FinishScene(root, "wind turbine");
}

void AnimateTurbine(ComponentNode* node, float time) {
    switch(node->animationRole) {
        case TURBINE_NACELLE:
            node->transform.rotation.y += 0.16F * sinf(time * 0.32F);
            break;
        case TURBINE_HUB:
            node->transform.rotation.z += time * 1.45F;
            break;
        default:
            break;
    }
}
