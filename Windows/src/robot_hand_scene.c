#include <math.h>
#include <stdio.h>

#include "./robot_hand_scene.h"
#include "./scene_primitives.h"

/* Animation roles of this scene (COMPONENT_ROLE_NONE = 0 marks static parts). */
enum robotHandRole {
    ROBOT_HAND_WRIST = 1,
    ROBOT_HAND_FINGER_BASE,
    ROBOT_HAND_FINGER_MIDDLE,
    ROBOT_HAND_FINGER_TIP
};

static void AddFingerChain(
    ComponentNode* palm,
    const char* prefix,
    float anchorX,
    float anchorY,
    float baseLength,
    float middleLength,
    float tipLength,
    float halfWidth,
    float spreadAngle,
    float animationPhase,
    float animationWeight,
    float red,
    float green,
    float blue
) {
    char baseName[COMPONENT_NAME_MAX];
    char middleName[COMPONENT_NAME_MAX];
    char tipName[COMPONENT_NAME_MAX];
    snprintf(baseName, sizeof(baseName), "%s_base", prefix);
    snprintf(middleName, sizeof(middleName), "%s_middle", prefix);
    snprintf(tipName, sizeof(tipName), "%s_tip", prefix);

    ComponentNode* base = CreateSceneCuboid(baseName, ROBOT_HAND_FINGER_BASE, -halfWidth, halfWidth, -baseLength, 0.0F, -halfWidth, halfWidth, red, green, blue);
    base->transform.position = SceneVector(anchorX, anchorY, 0.0F);
    base->transform.rotation.z = spreadAngle;
    base->animationPhase = animationPhase;
    base->animationWeight = animationWeight;
    AttachSceneChild(palm, base);

    ComponentNode* middle = CreateSceneCuboid(middleName, ROBOT_HAND_FINGER_MIDDLE, -halfWidth * 0.90F, halfWidth * 0.90F, -middleLength, 0.0F, -halfWidth * 0.90F, halfWidth * 0.90F, red * 0.94F, green * 0.94F, blue * 0.94F);
    middle->transform.position = SceneVector(0.0F, -baseLength, 0.0F);
    middle->animationPhase = animationPhase;
    middle->animationWeight = animationWeight;
    AttachSceneChild(base, middle);

    ComponentNode* tip = CreateSceneCuboid(tipName, ROBOT_HAND_FINGER_TIP, -halfWidth * 0.82F, halfWidth * 0.82F, -tipLength, 0.0F, -halfWidth * 0.82F, halfWidth * 0.82F, red * 0.88F, green * 0.88F, blue * 0.88F);
    tip->transform.position = SceneVector(0.0F, -middleLength, 0.0F);
    tip->animationPhase = animationPhase;
    tip->animationWeight = animationWeight;
    AttachSceneChild(middle, tip);
}

ComponentNode* BuildRobotHandScene(void) {
    ComponentNode* root = CreateDemoRoot("robot_hand_root", 0.0F, 0.30F, 5.5F, -0.34F);

    ComponentNode* wrist = CreateSceneCuboid("wrist", ROBOT_HAND_WRIST, -0.23F, 0.23F, 0.0F, 0.44F, -0.16F, 0.16F, 0.34F, 0.50F, 0.72F);
    AttachSceneChild(root, wrist);

    ComponentNode* palm = CreateSceneCuboid("palm", COMPONENT_ROLE_NONE, -0.46F, 0.46F, -0.72F, 0.02F, -0.16F, 0.16F, 0.22F, 0.62F, 0.78F);
    AttachSceneChild(wrist, palm);

    AddFingerChain(palm, "little", -0.34F, -0.70F, 0.36F, 0.27F, 0.20F, 0.055F, -0.10F, 2.40F, 0.72F, 0.76F, 0.34F, 0.42F);
    AddFingerChain(palm, "ring", -0.17F, -0.70F, 0.43F, 0.32F, 0.23F, 0.058F, -0.04F, 1.80F, 0.86F, 0.34F, 0.72F, 0.54F);
    AddFingerChain(palm, "middle", 0.00F, -0.70F, 0.49F, 0.35F, 0.25F, 0.060F, 0.00F, 1.20F, 1.00F, 0.30F, 0.66F, 0.84F);
    AddFingerChain(palm, "index", 0.18F, -0.70F, 0.44F, 0.33F, 0.23F, 0.058F, 0.04F, 0.60F, 0.92F, 0.82F, 0.48F, 0.24F);
    AddFingerChain(palm, "thumb", 0.44F, -0.28F, 0.31F, 0.24F, 0.18F, 0.065F, 1.02F, 0.00F, 0.82F, 0.88F, 0.38F, 0.28F);

    return FinishScene(root, "robot hand");
}

void AnimateRobotHand(ComponentNode* node, float time) {
    float pulse = (sinf((time * 1.30F) + node->animationPhase) + 1.0F) * 0.5F;
    float curl = (0.18F + (0.82F * pulse)) * node->animationWeight;

    switch(node->animationRole) {
        case ROBOT_HAND_WRIST:
            node->transform.rotation.z += 0.12F * sinf(time * 0.70F);
            node->transform.rotation.y += 0.16F * sinf(time * 0.45F);
            break;
        case ROBOT_HAND_FINGER_BASE:
            node->transform.rotation.x -= 0.55F * curl;
            break;
        case ROBOT_HAND_FINGER_MIDDLE:
            node->transform.rotation.x -= 0.80F * curl;
            break;
        case ROBOT_HAND_FINGER_TIP:
            node->transform.rotation.x -= 0.65F * curl;
            break;
        default:
            break;
    }
}
