#include <math.h>
#include <stdio.h>

#include "./ferris_wheel_scene.h"
#include "./scene_primitives.h"

/* Animation roles of this scene (COMPONENT_ROLE_NONE = 0 marks static parts). */
enum ferrisWheelRole {
    FERRIS_WHEEL = 1,
    FERRIS_CABIN
};

#define DEMO_PI 3.14159265358979323846F

ComponentNode* BuildFerrisWheelScene(void) {
    ComponentNode* root = CreateDemoRoot("ferris_root", 0.0F, 0.05F, 7.0F, 0.16F);

    ComponentNode* platform = CreateSceneCuboid("platform", COMPONENT_ROLE_NONE, -1.28F, 1.28F, -0.09F, 0.09F, -0.30F, 0.30F, 0.24F, 0.28F, 0.32F);
    platform->transform.position = SceneVector(0.0F, 1.18F, 0.0F);
    AttachSceneChild(root, platform);

    ComponentNode* supportLeft = CreateSceneCuboid("support_left", COMPONENT_ROLE_NONE, -0.075F, 0.075F, -0.82F, 0.82F, -0.075F, 0.075F, 0.28F, 0.44F, 0.64F);
    supportLeft->transform.position = SceneVector(-0.28F, 0.38F, 0.12F);
    supportLeft->transform.rotation.z = -0.25F;
    AttachSceneChild(root, supportLeft);

    ComponentNode* supportRight = CreateSceneCuboid("support_right", COMPONENT_ROLE_NONE, -0.075F, 0.075F, -0.82F, 0.82F, -0.075F, 0.075F, 0.28F, 0.44F, 0.64F);
    supportRight->transform.position = SceneVector(0.28F, 0.38F, 0.12F);
    supportRight->transform.rotation.z = 0.25F;
    AttachSceneChild(root, supportRight);

    ComponentNode* wheel = CreateSceneOctahedron("wheel_hub", FERRIS_WHEEL, 0.15F, 0.15F, 0.16F, 0.92F, 0.58F, 0.12F);
    wheel->transform.position = SceneVector(0.0F, -0.32F, -0.10F);
    AttachSceneChild(root, wheel);

    for(int segmentIndex = 0; segmentIndex < 12; segmentIndex++) {
        float angle = ((2.0F * DEMO_PI) / 12.0F) * (float)segmentIndex;
        char name[COMPONENT_NAME_MAX];
        snprintf(name, sizeof(name), "rim_segment_%02d", segmentIndex + 1);

        ComponentNode* segment = CreateSceneCuboid(name, COMPONENT_ROLE_NONE, -0.285F, 0.285F, -0.025F, 0.025F, -0.035F, 0.035F, 0.34F, 0.70F, 0.86F);
        segment->transform.position = SceneVector(sinf(angle) * 1.04F, -cosf(angle) * 1.04F, 0.0F);
        segment->transform.rotation.z = angle;
        AttachSceneChild(wheel, segment);
    }

    for(int cabinIndex = 0; cabinIndex < 8; cabinIndex++) {
        float angle = ((2.0F * DEMO_PI) / 8.0F) * (float)cabinIndex;
        char spokeName[COMPONENT_NAME_MAX];
        char cabinName[COMPONENT_NAME_MAX];
        snprintf(spokeName, sizeof(spokeName), "spoke_%02d", cabinIndex + 1);
        snprintf(cabinName, sizeof(cabinName), "cabin_%02d", cabinIndex + 1);

        ComponentNode* spoke = CreateSceneCuboid(spokeName, COMPONENT_ROLE_NONE, -0.024F, 0.024F, -1.02F, 0.0F, -0.024F, 0.024F, 0.72F, 0.78F, 0.84F);
        spoke->transform.rotation.z = angle;
        AttachSceneChild(wheel, spoke);

        float colorShift = (float)(cabinIndex % 3) * 0.12F;
        ComponentNode* cabin = CreateSceneCuboid(cabinName, FERRIS_CABIN, -0.16F, 0.16F, -0.10F, 0.23F, -0.13F, 0.13F, 0.88F - colorShift, 0.30F + colorShift, 0.22F + colorShift);
        cabin->transform.position = SceneVector(0.0F, -1.02F, 0.0F);
        cabin->animationPhase = angle;
        AttachSceneChild(spoke, cabin);
    }

    return FinishScene(root, "Ferris wheel");
}

void AnimateFerrisWheel(ComponentNode* node, float time) {
    float wheelAngle = time * 0.48F;

    switch(node->animationRole) {
        case FERRIS_WHEEL:
            node->transform.rotation.z += wheelAngle;
            break;
        case FERRIS_CABIN:
            node->transform.rotation.z -= wheelAngle + node->animationPhase;
            node->transform.rotation.z += 0.08F * sinf((time * 1.70F) + node->animationPhase);
            break;
        default:
            break;
    }
}
