#include <stddef.h>
#include <string.h>

#include "./excavator_scene.h"
#include "./editor_scene.h"
#include "./ferris_wheel_scene.h"
#include "./humanoid_scene.h"
#include "./mechanical_arm_scene.h"
#include "./planetary_scene.h"
#include "./robot_hand_scene.h"
#include "./scene_registry.h"
#include "./wind_turbine_scene.h"

static const SceneDescriptor SCENE_DESCRIPTORS[] = {
    {
        SCENE_DEMO_HIERARCHY,
        "--hierarchy-demo",
        "Hierarchy",
        "Clone the loaded mesh as child nodes",
        NULL,
        NULL
    },
    {
        SCENE_DEMO_EDITOR,
        "--editor-scene",
        "Scene Editor",
        "Start with an empty editable scene",
        BuildEditorScene,
        NULL
    },
    {
        SCENE_DEMO_HUMANOID,
        "--humanoid-demo",
        "Humanoid",
        "Animated humanoid",
        BuildHumanoidScene,
        AnimateHumanoid
    },
    {
        SCENE_DEMO_ARM,
        "--arm-demo",
        "Arm",
        "Animated mechanical arm",
        BuildArmScene,
        AnimateMechanicalArm
    },
    {
        SCENE_DEMO_EXCAVATOR,
        "--excavator-demo",
        "Excavator",
        "Animated excavator",
        BuildExcavatorScene,
        AnimateExcavator
    },
    {
        SCENE_DEMO_TURBINE,
        "--turbine-demo",
        "Wind Turbine",
        "Animated wind turbine",
        BuildTurbineScene,
        AnimateTurbine
    },
    {
        SCENE_DEMO_PLANETARY,
        "--planetary-demo",
        "Planetary System",
        "Animated planetary system",
        BuildPlanetaryScene,
        AnimatePlanetarySystem
    },
    {
        SCENE_DEMO_FERRIS_WHEEL,
        "--ferris-wheel-demo",
        "Ferris Wheel",
        "Animated Ferris wheel",
        BuildFerrisWheelScene,
        AnimateFerrisWheel
    },
    {
        SCENE_DEMO_ROBOT_HAND,
        "--robot-hand-demo",
        "Robot Hand",
        "Animated robot hand",
        BuildRobotHandScene,
        AnimateRobotHand
    }
};

size_t GetSceneDescriptorCount(void) {
    return sizeof(SCENE_DESCRIPTORS) / sizeof(SCENE_DESCRIPTORS[0]);
}

const SceneDescriptor* GetSceneDescriptorAt(size_t index) {
    if(index >= GetSceneDescriptorCount()) {
        return NULL;
    }

    return &SCENE_DESCRIPTORS[index];
}

const SceneDescriptor* FindSceneDescriptorByMode(SceneDemoMode mode) {
    for(size_t index = 0; index < GetSceneDescriptorCount(); index++) {
        if(SCENE_DESCRIPTORS[index].mode == mode) {
            return &SCENE_DESCRIPTORS[index];
        }
    }

    return NULL;
}

const SceneDescriptor* FindSceneDescriptorByArgument(const char* argument) {
    if(argument == NULL) {
        return NULL;
    }

    for(size_t index = 0; index < GetSceneDescriptorCount(); index++) {
        if(strcmp(SCENE_DESCRIPTORS[index].argument, argument) == 0) {
            return &SCENE_DESCRIPTORS[index];
        }
    }

    return NULL;
}
