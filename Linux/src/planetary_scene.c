#include <math.h>
#include <stdio.h>

#include "./planetary_scene.h"
#include "./scene_primitives.h"

/* Animation roles of this scene (COMPONENT_ROLE_NONE = 0 marks static parts). */
enum planetaryRole {
    PLANETARY_ORBIT_EARTH = 1,
    PLANETARY_ORBIT_MOON,
    PLANETARY_ORBIT_MARS,
    PLANETARY_SPIN
};

ComponentNode* BuildPlanetaryScene(void) {
    ComponentNode* root = CreateDemoRoot("planetary_root", 0.0F, 0.0F, 7.0F, -0.12F);
    root->transform.rotation.x = 0.34F;

    ComponentNode* sun = CreateSceneOctahedron("sun", PLANETARY_SPIN, 0.44F, 0.44F, 0.44F, 0.96F, 0.72F, 0.10F);
    sun->animationWeight = 0.20F;
    AttachSceneChild(root, sun);

    /* Nos sem malha funcionam como pivos para as orbitas. */
    ComponentNode* earthOrbit = CreateScenePivot("earth_orbit", PLANETARY_ORBIT_EARTH);
    AttachSceneChild(root, earthOrbit);

    ComponentNode* earthAnchor = CreateScenePivot("earth_anchor", COMPONENT_ROLE_NONE);
    earthAnchor->transform.position = SceneVector(1.30F, 0.0F, 0.0F);
    AttachSceneChild(earthOrbit, earthAnchor);

    ComponentNode* earth = CreateSceneOctahedron("earth", PLANETARY_SPIN, 0.23F, 0.23F, 0.23F, 0.12F, 0.44F, 0.90F);
    earth->animationWeight = 1.00F;
    AttachSceneChild(earthAnchor, earth);

    ComponentNode* moonOrbit = CreateScenePivot("moon_orbit", PLANETARY_ORBIT_MOON);
    AttachSceneChild(earthAnchor, moonOrbit);

    ComponentNode* moonAnchor = CreateScenePivot("moon_anchor", COMPONENT_ROLE_NONE);
    moonAnchor->transform.position = SceneVector(0.42F, 0.0F, 0.0F);
    AttachSceneChild(moonOrbit, moonAnchor);

    ComponentNode* moon = CreateSceneOctahedron("moon", PLANETARY_SPIN, 0.095F, 0.095F, 0.095F, 0.70F, 0.72F, 0.76F);
    moon->animationWeight = 0.55F;
    AttachSceneChild(moonAnchor, moon);

    ComponentNode* marsOrbit = CreateScenePivot("mars_orbit", PLANETARY_ORBIT_MARS);
    marsOrbit->transform.rotation.z = 2.25F;
    AttachSceneChild(root, marsOrbit);

    ComponentNode* marsAnchor = CreateScenePivot("mars_anchor", COMPONENT_ROLE_NONE);
    marsAnchor->transform.position = SceneVector(1.86F, 0.0F, 0.0F);
    AttachSceneChild(marsOrbit, marsAnchor);

    ComponentNode* mars = CreateSceneOctahedron("mars", PLANETARY_SPIN, 0.18F, 0.18F, 0.18F, 0.82F, 0.24F, 0.14F);
    mars->animationWeight = 0.72F;
    AttachSceneChild(marsAnchor, mars);

    return FinishScene(root, "planetary system");
}

void AnimatePlanetarySystem(ComponentNode* node, float time) {
    switch(node->animationRole) {
        case PLANETARY_ORBIT_EARTH:
            node->transform.rotation.z += time * 0.48F;
            break;
        case PLANETARY_ORBIT_MOON:
            node->transform.rotation.z += time * 1.65F;
            break;
        case PLANETARY_ORBIT_MARS:
            node->transform.rotation.z += time * 0.27F;
            break;
        case PLANETARY_SPIN:
            node->transform.rotation.y += time * 1.60F * node->animationWeight;
            break;
        default:
            break;
    }
}
