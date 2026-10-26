#include <math.h>
#include <stdio.h>

#include "./mechanical_arm_scene.h"
#include "./scene_primitives.h"

/* Animation roles of this scene (COMPONENT_ROLE_NONE = 0 marks static parts). */
enum mechanicalArmRole {
    ARM_BASE = 1,
    ARM_UPPER_ARM,
    ARM_FOREARM,
    ARM_WRIST,
    ARM_CLAW_LEFT,
    ARM_CLAW_RIGHT
};

ComponentNode* BuildArmScene(void) {
    ComponentNode* root = CreateDemoRoot("arm_root", 0.0F, 0.35F, 4.6F, 0.20F);

    ComponentNode* base = CreateSceneCuboid("arm_base", ARM_BASE, -0.30F, 0.30F, -0.10F, 0.10F, -0.18F, 0.18F, 0.40F, 0.44F, 0.48F);
    AttachSceneChild(root, base);

    ComponentNode* upperArm = CreateSceneCuboid("upper_arm", ARM_UPPER_ARM, -0.075F, 0.075F, -0.72F, 0.0F, -0.075F, 0.075F, 0.90F, 0.42F, 0.20F);
    upperArm->transform.position = SceneVector(0.0F, -0.08F, 0.0F);
    AttachSceneChild(base, upperArm);

    ComponentNode* forearm = CreateSceneCuboid("forearm", ARM_FOREARM, -0.065F, 0.065F, -0.64F, 0.0F, -0.065F, 0.065F, 0.96F, 0.62F, 0.26F);
    forearm->transform.position = SceneVector(0.0F, -0.72F, 0.0F);
    AttachSceneChild(upperArm, forearm);

    ComponentNode* wrist = CreateSceneCuboid("wrist", ARM_WRIST, -0.16F, 0.16F, -0.12F, 0.08F, -0.065F, 0.065F, 0.30F, 0.72F, 0.86F);
    wrist->transform.position = SceneVector(0.0F, -0.64F, 0.0F);
    AttachSceneChild(forearm, wrist);

    ComponentNode* leftClaw = CreateSceneCuboid("left_claw", ARM_CLAW_LEFT, -0.035F, 0.035F, -0.26F, 0.0F, -0.045F, 0.045F, 0.82F, 0.88F, 0.24F);
    leftClaw->transform.position = SceneVector(-0.10F, -0.10F, 0.0F);
    AttachSceneChild(wrist, leftClaw);

    ComponentNode* rightClaw = CreateSceneCuboid("right_claw", ARM_CLAW_RIGHT, -0.035F, 0.035F, -0.26F, 0.0F, -0.045F, 0.045F, 0.82F, 0.88F, 0.24F);
    rightClaw->transform.position = SceneVector(0.10F, -0.10F, 0.0F);
    AttachSceneChild(wrist, rightClaw);

    return FinishScene(root, "arm");
}

void AnimateMechanicalArm(ComponentNode* node, float time) {
    float step = time * 1.8F;
    float swing = sinf(step);
    float openClose = (sinf(step * 1.7F) + 1.0F) * 0.5F;

    switch(node->animationRole) {
        case ARM_BASE:
            node->transform.rotation.z += 0.25F * sinf(step * 0.45F);
            break;
        case ARM_UPPER_ARM:
            node->transform.rotation.z += -0.55F + (0.45F * swing);
            break;
        case ARM_FOREARM:
            node->transform.rotation.z += 0.85F - (0.55F * swing);
            break;
        case ARM_WRIST:
            node->transform.rotation.z += 0.20F * sinf(step + 1.2F);
            break;
        case ARM_CLAW_LEFT:
            node->transform.rotation.z += 0.18F + (0.34F * openClose);
            break;
        case ARM_CLAW_RIGHT:
            node->transform.rotation.z += -0.18F - (0.34F * openClose);
            break;
        default:
            break;
    }
}
