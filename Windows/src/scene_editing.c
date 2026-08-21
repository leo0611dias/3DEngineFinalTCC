#include <stdio.h>

#include "./abstract_data_types.h"
#include "./constants.h"
#include "./scene_editing.h"
#include "./scene_lighting.h"
#include "./shape_factory.h"

static const char* ShapeBaseName(ShapeType type) {
    switch(type) {
        case SHAPE_TYPE_SQUARE: return "square";
        case SHAPE_TYPE_RECTANGLE: return "rectangle";
        case SHAPE_TYPE_SPHERE: return "sphere";
        case SHAPE_TYPE_POLYGON: return "polygon";
        default: return "shape";
    }
}

static const char* LightBaseName(LightType type) {
    return type == LIGHT_TYPE_POINT ? "point_light" : "directional_light";
}

static int TreeContains(ComponentNode* root, ComponentNode* target) {
    if(root == NULL || target == NULL) {
        return 0;
    }
    if(root == target) {
        return 1;
    }

    for(ComponentNode* child = root->firstChild; child != NULL; child = child->nextSibling) {
        if(TreeContains(child, target)) {
            return 1;
        }
    }
    return 0;
}

static int BuildUniqueNodeName(
    ComponentNode* root,
    const char* baseName,
    char* name,
    size_t nameSize
) {
    for(int suffix = 1; suffix < 1000; suffix++) {
        snprintf(name, nameSize, "%s_%02d", baseName, suffix);
        if(FindComponentByName(root, name) == NULL) {
            return 1;
        }
    }
    return 0;
}

ComponentNode* SceneAddShape(
    ComponentNode* root,
    ComponentNode* parent,
    ShapeType type
) {
    if(root == NULL || parent == NULL || !TreeContains(root, parent)) {
        return NULL;
    }

    char name[COMPONENT_NAME_MAX];
    if(!BuildUniqueNodeName(root, ShapeBaseName(type), name, sizeof(name))) {
        return NULL;
    }
    ComponentNode* node = CreateShapeNode(type, name);
    if(node == NULL) {
        return NULL;
    }

    node->transform.position.x = 0.72F;
    StoreComponentBindPose(node);
    if(!AddComponentChild(parent, node)) {
        DestroyComponentTree(node, TRUE);
        return NULL;
    }

    fprintf(stderr, "Editor added shape %s under %s\n", node->name, parent->name);
    return node;
}

ComponentNode* SceneAddLight(
    ComponentNode* root,
    ComponentNode* parent,
    LightType type
) {
    if(root == NULL || parent == NULL || !TreeContains(root, parent)) {
        return NULL;
    }

    char name[COMPONENT_NAME_MAX];
    if(!BuildUniqueNodeName(root, LightBaseName(type), name, sizeof(name))) {
        return NULL;
    }
    ComponentNode* node = CreateLightNode(type, name);
    if(node == NULL) {
        return NULL;
    }

    if(!AddComponentChild(parent, node)) {
        DestroyComponentTree(node, TRUE);
        return NULL;
    }

    fprintf(stderr, "Editor added light %s under %s\n", node->name, parent->name);
    return node;
}

ComponentNode* SceneRemoveNode(ComponentNode* root, ComponentNode* node) {
    if(root == NULL || node == NULL || node == root || !TreeContains(root, node)) {
        return root;
    }

    ComponentNode* parent = node->parent;
    char deletedName[COMPONENT_NAME_MAX];
    snprintf(deletedName, sizeof(deletedName), "%s", node->name);
    if(!RemoveComponentSubtree(node, TRUE)) {
        return NULL;
    }

    fprintf(stderr, "Editor removed subtree %s\n", deletedName);
    return parent != NULL ? parent : root;
}
