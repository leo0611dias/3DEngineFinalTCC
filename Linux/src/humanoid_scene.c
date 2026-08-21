#include <math.h>
#include <stdio.h>

#include "./humanoid_scene.h"
#include "./scene_primitives.h"

#define HUMANOID_WALK_SPEED 2.6F

ComponentNode* BuildHumanoidScene(void) {
    ComponentNode* root = CreateDemoRoot("humanoid_root", 0.0F, -0.35F, 5.8F, 0.25F);

    ComponentNode* torso = CreateSceneCuboid("torso", COMPONENT_ROLE_TORSO, -0.34F, 0.34F, -0.62F, 0.58F, -0.18F, 0.18F, 0.18F, 0.52F, 0.82F);
    AttachSceneChild(root, torso);

    ComponentNode* head = CreateSceneCuboid("head", COMPONENT_ROLE_HEAD, -0.22F, 0.22F, -0.22F, 0.22F, -0.18F, 0.18F, 0.88F, 0.68F, 0.44F);
    head->transform.position = SceneVector(0.0F, -0.95F, 0.0F);
    AttachSceneChild(torso, head);

    ComponentNode* leftUpperArm = CreateSceneCuboid("left_upper_arm", COMPONENT_ROLE_LEFT_UPPER_ARM, -0.07F, 0.07F, 0.0F, 0.50F, -0.07F, 0.07F, 0.86F, 0.36F, 0.22F);
    leftUpperArm->transform.position = SceneVector(-0.54F, -0.48F, 0.24F);
    AttachSceneChild(torso, leftUpperArm);

    ComponentNode* leftForearm = CreateSceneCuboid("left_forearm", COMPONENT_ROLE_LEFT_FOREARM, -0.06F, 0.06F, 0.0F, 0.46F, -0.06F, 0.06F, 0.96F, 0.52F, 0.30F);
    leftForearm->transform.position = SceneVector(0.0F, 0.50F, 0.0F);
    AttachSceneChild(leftUpperArm, leftForearm);

    ComponentNode* leftHand = CreateSceneCuboid("left_hand", COMPONENT_ROLE_LEFT_HAND, -0.085F, 0.085F, 0.0F, 0.14F, -0.055F, 0.055F, 0.92F, 0.70F, 0.50F);
    leftHand->transform.position = SceneVector(0.0F, 0.46F, 0.0F);
    AttachSceneChild(leftForearm, leftHand);

    ComponentNode* rightUpperArm = CreateSceneCuboid("right_upper_arm", COMPONENT_ROLE_RIGHT_UPPER_ARM, -0.07F, 0.07F, 0.0F, 0.50F, -0.07F, 0.07F, 0.86F, 0.36F, 0.22F);
    rightUpperArm->transform.position = SceneVector(0.54F, -0.48F, 0.24F);
    AttachSceneChild(torso, rightUpperArm);

    ComponentNode* rightForearm = CreateSceneCuboid("right_forearm", COMPONENT_ROLE_RIGHT_FOREARM, -0.06F, 0.06F, 0.0F, 0.46F, -0.06F, 0.06F, 0.96F, 0.52F, 0.30F);
    rightForearm->transform.position = SceneVector(0.0F, 0.50F, 0.0F);
    AttachSceneChild(rightUpperArm, rightForearm);

    ComponentNode* rightHand = CreateSceneCuboid("right_hand", COMPONENT_ROLE_RIGHT_HAND, -0.085F, 0.085F, 0.0F, 0.14F, -0.055F, 0.055F, 0.92F, 0.70F, 0.50F);
    rightHand->transform.position = SceneVector(0.0F, 0.46F, 0.0F);
    AttachSceneChild(rightForearm, rightHand);

    ComponentNode* leftThigh = CreateSceneCuboid("left_thigh", COMPONENT_ROLE_LEFT_THIGH, -0.10F, 0.10F, 0.0F, 0.58F, -0.08F, 0.08F, 0.18F, 0.70F, 0.58F);
    leftThigh->transform.position = SceneVector(-0.20F, 0.58F, 0.0F);
    AttachSceneChild(torso, leftThigh);

    ComponentNode* leftShin = CreateSceneCuboid("left_shin", COMPONENT_ROLE_LEFT_SHIN, -0.085F, 0.085F, 0.0F, 0.52F, -0.07F, 0.07F, 0.24F, 0.82F, 0.72F);
    leftShin->transform.position = SceneVector(0.0F, 0.58F, 0.0F);
    AttachSceneChild(leftThigh, leftShin);

    ComponentNode* leftFoot = CreateSceneCuboid("left_foot", COMPONENT_ROLE_LEFT_FOOT, -0.12F, 0.12F, 0.0F, 0.12F, -0.22F, 0.08F, 0.16F, 0.42F, 0.40F);
    leftFoot->transform.position = SceneVector(0.0F, 0.52F, -0.04F);
    AttachSceneChild(leftShin, leftFoot);

    ComponentNode* rightThigh = CreateSceneCuboid("right_thigh", COMPONENT_ROLE_RIGHT_THIGH, -0.10F, 0.10F, 0.0F, 0.58F, -0.08F, 0.08F, 0.18F, 0.70F, 0.58F);
    rightThigh->transform.position = SceneVector(0.20F, 0.58F, 0.0F);
    AttachSceneChild(torso, rightThigh);

    ComponentNode* rightShin = CreateSceneCuboid("right_shin", COMPONENT_ROLE_RIGHT_SHIN, -0.085F, 0.085F, 0.0F, 0.52F, -0.07F, 0.07F, 0.24F, 0.82F, 0.72F);
    rightShin->transform.position = SceneVector(0.0F, 0.58F, 0.0F);
    AttachSceneChild(rightThigh, rightShin);

    ComponentNode* rightFoot = CreateSceneCuboid("right_foot", COMPONENT_ROLE_RIGHT_FOOT, -0.12F, 0.12F, 0.0F, 0.12F, -0.22F, 0.08F, 0.16F, 0.42F, 0.40F);
    rightFoot->transform.position = SceneVector(0.0F, 0.52F, -0.04F);
    AttachSceneChild(rightShin, rightFoot);

    return FinishScene(root, "humanoid");
}

void AnimateHumanoid(ComponentNode* node, float time) {
    float step = time * HUMANOID_WALK_SPEED;
    float swing = sinf(step);
    float counterSwing = -swing;
    float bob = fabsf(swing);

    switch(node->animationRole) {
        case COMPONENT_ROLE_TORSO:
            node->transform.position.y += 0.045F * bob;
            node->transform.rotation.z += 0.035F * sinf(step * 0.5F);
            break;
        case COMPONENT_ROLE_HEAD:
            node->transform.rotation.z += 0.06F * sinf(step * 0.5F + 0.8F);
            break;
        case COMPONENT_ROLE_LEFT_UPPER_ARM:
            node->transform.rotation.z += 0.28F + (0.22F * swing);
            node->transform.rotation.x += 0.20F + (0.16F * swing);
            break;
        case COMPONENT_ROLE_RIGHT_UPPER_ARM:
            node->transform.rotation.z += -0.28F + (0.22F * counterSwing);
            node->transform.rotation.x += 0.20F + (0.16F * counterSwing);
            break;
        case COMPONENT_ROLE_LEFT_FOREARM:
            node->transform.rotation.z += -0.32F - (0.12F * swing);
            break;
        case COMPONENT_ROLE_RIGHT_FOREARM:
            node->transform.rotation.z += 0.32F - (0.12F * counterSwing);
            break;
        case COMPONENT_ROLE_LEFT_HAND:
            node->transform.rotation.z -= 0.10F * swing;
            break;
        case COMPONENT_ROLE_RIGHT_HAND:
            node->transform.rotation.z -= 0.10F * counterSwing;
            break;
        case COMPONENT_ROLE_LEFT_THIGH:
            node->transform.rotation.z -= 0.34F * swing;
            break;
        case COMPONENT_ROLE_RIGHT_THIGH:
            node->transform.rotation.z -= 0.34F * counterSwing;
            break;
        case COMPONENT_ROLE_LEFT_SHIN:
            node->transform.rotation.z += 0.18F + (0.16F * bob);
            break;
        case COMPONENT_ROLE_RIGHT_SHIN:
            node->transform.rotation.z += -0.18F - (0.16F * bob);
            break;
        case COMPONENT_ROLE_LEFT_FOOT:
            node->transform.rotation.z += 0.10F * swing;
            break;
        case COMPONENT_ROLE_RIGHT_FOOT:
            node->transform.rotation.z += 0.10F * counterSwing;
            break;
        default:
            break;
    }
}
