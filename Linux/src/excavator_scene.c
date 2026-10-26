#include <math.h>
#include <stdio.h>

#include "./excavator_scene.h"
#include "./scene_primitives.h"

/* Animation roles of this scene (COMPONENT_ROLE_NONE = 0 marks static parts). */
enum excavatorRole {
    EXCAVATOR_TURRET = 1,
    EXCAVATOR_BOOM,
    EXCAVATOR_STICK,
    EXCAVATOR_BUCKET
};

ComponentNode* BuildExcavatorScene(void) {
    ComponentNode* root = CreateDemoRoot("excavator_root", 0.0F, 0.15F, 6.0F, -0.34F);

    ComponentNode* undercarriage = CreateSceneCuboid("undercarriage", COMPONENT_ROLE_NONE, -1.05F, 1.05F, -0.18F, 0.18F, -0.42F, 0.42F, 0.24F, 0.28F, 0.30F);
    undercarriage->transform.position = SceneVector(0.0F, 0.72F, 0.0F);
    AttachSceneChild(root, undercarriage);

    ComponentNode* leftTrack = CreateSceneCuboid("left_track", COMPONENT_ROLE_NONE, -0.98F, 0.98F, -0.16F, 0.16F, -0.10F, 0.10F, 0.12F, 0.14F, 0.16F);
    leftTrack->transform.position = SceneVector(0.0F, 0.12F, -0.46F);
    AttachSceneChild(undercarriage, leftTrack);

    ComponentNode* rightTrack = CreateSceneCuboid("right_track", COMPONENT_ROLE_NONE, -0.98F, 0.98F, -0.16F, 0.16F, -0.10F, 0.10F, 0.12F, 0.14F, 0.16F);
    rightTrack->transform.position = SceneVector(0.0F, 0.12F, 0.46F);
    AttachSceneChild(undercarriage, rightTrack);

    ComponentNode* turret = CreateSceneCuboid("rotating_turret", EXCAVATOR_TURRET, -0.72F, 0.72F, -0.12F, 0.12F, -0.34F, 0.34F, 0.86F, 0.62F, 0.12F);
    turret->transform.position = SceneVector(-0.08F, -0.30F, 0.0F);
    AttachSceneChild(undercarriage, turret);

    ComponentNode* cabin = CreateSceneCuboid("operator_cabin", COMPONENT_ROLE_NONE, -0.34F, 0.28F, -0.62F, 0.0F, -0.28F, 0.28F, 0.20F, 0.58F, 0.78F);
    cabin->transform.position = SceneVector(-0.30F, -0.10F, 0.0F);
    AttachSceneChild(turret, cabin);

    ComponentNode* counterweight = CreateSceneCuboid("counterweight", COMPONENT_ROLE_NONE, -0.34F, 0.20F, -0.30F, 0.02F, -0.32F, 0.32F, 0.92F, 0.52F, 0.10F);
    counterweight->transform.position = SceneVector(-0.62F, -0.08F, 0.0F);
    AttachSceneChild(turret, counterweight);

    ComponentNode* boom = CreateSceneCuboid("main_boom", EXCAVATOR_BOOM, 0.0F, 1.15F, -0.10F, 0.10F, -0.12F, 0.12F, 0.94F, 0.66F, 0.10F);
    boom->transform.position = SceneVector(0.12F, -0.22F, 0.0F);
    boom->transform.rotation.z = -0.72F;
    AttachSceneChild(turret, boom);

    ComponentNode* stick = CreateSceneCuboid("dipper_stick", EXCAVATOR_STICK, 0.0F, 0.88F, -0.085F, 0.085F, -0.10F, 0.10F, 0.96F, 0.74F, 0.16F);
    stick->transform.position = SceneVector(1.15F, 0.0F, 0.0F);
    stick->transform.rotation.z = 1.05F;
    AttachSceneChild(boom, stick);

    ComponentNode* bucket = CreateSceneCuboid("digging_bucket", EXCAVATOR_BUCKET, 0.0F, 0.44F, -0.16F, 0.22F, -0.18F, 0.18F, 0.72F, 0.40F, 0.08F);
    bucket->transform.position = SceneVector(0.88F, 0.0F, 0.0F);
    bucket->transform.rotation.z = 0.30F;
    AttachSceneChild(stick, bucket);

    return FinishScene(root, "excavator");
}

void AnimateExcavator(ComponentNode* node, float time) {
    float cycle = time * 0.85F;

    switch(node->animationRole) {
        case EXCAVATOR_TURRET:
            node->transform.rotation.y += 0.34F * sinf(cycle * 0.48F);
            break;
        case EXCAVATOR_BOOM:
            node->transform.rotation.z += 0.20F * sinf(cycle);
            break;
        case EXCAVATOR_STICK:
            node->transform.rotation.z += 0.30F * sinf(cycle + 0.90F);
            break;
        case EXCAVATOR_BUCKET:
            node->transform.rotation.z += 0.46F * sinf((cycle * 1.25F) + 1.40F);
            break;
        default:
            break;
    }
}
