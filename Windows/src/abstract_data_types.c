#include <limits.h>
#include <stdio.h>
#include <SDL2/SDL.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "./abstract_data_types.h"
#include "./geometry_operations.h"
#include "./constants.h"
#include "./globals.h"


Mesh* CreateMesh(int triCount) {
    if(triCount <= 0 || (size_t)triCount > SIZE_MAX / sizeof(Triangle)) {
        return NULL;
    }

    Mesh* mesh = malloc(sizeof(Mesh));
    if(mesh == NULL) {
        return NULL;
    }

    mesh->triangleCount = triCount;
    mesh->triangleCapacity = triCount;
    mesh->triangle = calloc((size_t)triCount, sizeof(Triangle));
    if(mesh->triangle == NULL) {
        free(mesh);
        return NULL;
    }

    return mesh;
}

void CopyMesh(Mesh* meshDest, const Mesh* meshSrc) {
    if(meshDest == NULL || meshSrc == NULL || meshDest->triangle == NULL || meshSrc->triangle == NULL) {
        return;
    }

    int triangleCount = meshSrc->triangleCount;
    if(triangleCount > meshDest->triangleCapacity) {
        triangleCount = meshDest->triangleCapacity;
    }

    meshDest->triangleCount = triangleCount;
    memcpy(meshDest->triangle, meshSrc->triangle, sizeof(Triangle) * (size_t)triangleCount);
}

void DestroyMesh(Mesh* mesh) {
    if(mesh == NULL) {
        return;
    }

    free(mesh->triangle);
    free(mesh);
}

Transform CreateTransform(void) {
    Transform transform;

    transform.position = vector4Null;
    transform.rotation = vector4Null;
    transform.scale = vector4Null;
    transform.scale.x = 1.0F;
    transform.scale.y = 1.0F;
    transform.scale.z = 1.0F;
    transform.scale.w = 1.0F;
    transform.localMatrix = Matrix4Identity();
    transform.worldMatrix = Matrix4Identity();

    return transform;
}

ComponentNode* CreateComponentNode(Obj3D* obj) {
    ComponentNode* node = malloc(sizeof(ComponentNode));
    if(node == NULL) {
        return NULL;
    }

    node->transform = CreateTransform();
    SetComponentName(node, "component");
    node->componentType = obj != NULL ? COMPONENT_TYPE_MESH : COMPONENT_TYPE_EMPTY;
    node->shapeType = obj != NULL ? SHAPE_TYPE_IMPORTED : SHAPE_TYPE_NONE;
    node->light = (LightComponent){0};
    node->light.type = LIGHT_TYPE_NONE;
    node->light.color = (Vector3){1.0F, 1.0F, 1.0F};
    node->light.direction = (Vector3){1.0F, -1.0F, -1.0F};
    node->light.intensity = 1.0F;
    node->light.range = 8.0F;
    node->animationRole = COMPONENT_ROLE_NONE;
    node->animationPhase = 0.0F;
    node->animationWeight = 1.0F;
    node->bindPosition = node->transform.position;
    node->bindRotation = node->transform.rotation;
    node->bindScale = node->transform.scale;
    node->manualPositionOffset = (Vector4){0};
    node->manualRotationOffset = (Vector4){0};
    node->manualScaleMultiplier = (Vector4){0};
    node->manualScaleMultiplier.x = 1.0F;
    node->manualScaleMultiplier.y = 1.0F;
    node->manualScaleMultiplier.z = 1.0F;
    node->manualScaleMultiplier.w = 1.0F;
    node->obj = obj;
    node->parent = NULL;
    node->firstChild = NULL;
    node->nextSibling = NULL;

    return node;
}

void SetObjMaterialColor(Obj3D* obj, float r, float g, float b) {
    if(obj == NULL) {
        return;
    }

    obj->material.color.x = r;
    obj->material.color.y = g;
    obj->material.color.z = b;
}

void SetComponentName(ComponentNode* node, const char* name) {
    if(node == NULL) {
        return;
    }

    const char* safeName = (name != NULL && name[0] != '\0') ? name : "component";
    snprintf(node->name, COMPONENT_NAME_MAX, "%s", safeName);
}

void StoreComponentBindPose(ComponentNode* node) {
    if(node == NULL) {
        return;
    }

    node->bindPosition = node->transform.position;
    node->bindRotation = node->transform.rotation;
    node->bindScale = node->transform.scale;
}

void StoreComponentTreeBindPose(ComponentNode* node) {
    if(node == NULL) {
        return;
    }

    StoreComponentBindPose(node);

    ComponentNode* child = node->firstChild;
    while(child != NULL) {
        StoreComponentTreeBindPose(child);
        child = child->nextSibling;
    }
}

void ResetComponentToBindPose(ComponentNode* node) {
    if(node == NULL) {
        return;
    }

    node->transform.position = node->bindPosition;
    node->transform.rotation = node->bindRotation;
    node->transform.scale = node->bindScale;
}

void ApplyComponentManualTransform(ComponentNode* node) {
    if(node == NULL) {
        return;
    }

    node->transform.position.x += node->manualPositionOffset.x;
    node->transform.position.y += node->manualPositionOffset.y;
    node->transform.position.z += node->manualPositionOffset.z;
    node->transform.rotation.x += node->manualRotationOffset.x;
    node->transform.rotation.y += node->manualRotationOffset.y;
    node->transform.rotation.z += node->manualRotationOffset.z;
    node->transform.scale.x *= node->manualScaleMultiplier.x;
    node->transform.scale.y *= node->manualScaleMultiplier.y;
    node->transform.scale.z *= node->manualScaleMultiplier.z;
}

void ResetComponentManualTransform(ComponentNode* node) {
    if(node == NULL) {
        return;
    }

    node->manualPositionOffset = (Vector4){0};
    node->manualRotationOffset = (Vector4){0};
    node->manualScaleMultiplier = (Vector4){0};
    node->manualScaleMultiplier.x = 1.0F;
    node->manualScaleMultiplier.y = 1.0F;
    node->manualScaleMultiplier.z = 1.0F;
    node->manualScaleMultiplier.w = 1.0F;
}

void TranslateComponentManually(ComponentNode* node, float x, float y, float z) {
    if(node == NULL) {
        return;
    }

    node->manualPositionOffset.x += x;
    node->manualPositionOffset.y += y;
    node->manualPositionOffset.z += z;
}

void RotateComponentManually(ComponentNode* node, float x, float y, float z) {
    if(node == NULL) {
        return;
    }

    node->manualRotationOffset.x += x;
    node->manualRotationOffset.y += y;
    node->manualRotationOffset.z += z;
}

static float ClampManualScale(float value) {
    if(value < 0.05F) {
        return 0.05F;
    }
    if(value > 20.0F) {
        return 20.0F;
    }
    return value;
}

void ScaleComponentManually(ComponentNode* node, float x, float y, float z) {
    if(node == NULL) {
        return;
    }

    node->manualScaleMultiplier.x = ClampManualScale(node->manualScaleMultiplier.x + x);
    node->manualScaleMultiplier.y = ClampManualScale(node->manualScaleMultiplier.y + y);
    node->manualScaleMultiplier.z = ClampManualScale(node->manualScaleMultiplier.z + z);
}

static int ParentChainContains(ComponentNode* node, ComponentNode* candidate) {
    ComponentNode* slow = node;
    ComponentNode* fast = node;

    while(slow != NULL) {
        if(slow == candidate) {
            return TRUE;
        }

        slow = slow->parent;
        if(fast != NULL && fast->parent != NULL) {
            fast = fast->parent->parent;
        } else {
            fast = NULL;
        }

        if(slow != NULL && slow == fast) {
            return TRUE;
        }
    }

    return FALSE;
}

static void DetachComponentFromParent(ComponentNode* child) {
    if(child == NULL || child->parent == NULL) {
        return;
    }

    ComponentNode** currentLink = &child->parent->firstChild;
    while(*currentLink != NULL && *currentLink != child) {
        currentLink = &(*currentLink)->nextSibling;
    }

    if(*currentLink == child) {
        *currentLink = child->nextSibling;
    }

    child->parent = NULL;
    child->nextSibling = NULL;
}

int AddComponentChild(ComponentNode* parent, ComponentNode* child) {
    if(parent == NULL || child == NULL || parent == child) {
        return FALSE;
    }

    if(ParentChainContains(parent, child)) {
        return FALSE;
    }

    DetachComponentFromParent(child);
    child->parent = parent;

    /* Append so siblings keep their creation order in traversals and in the editor. */
    ComponentNode** lastLink = &parent->firstChild;
    while(*lastLink != NULL) {
        lastLink = &(*lastLink)->nextSibling;
    }
    *lastLink = child;
    return TRUE;
}

int RemoveComponentSubtree(ComponentNode* node, int destroyObjects) {
    if(node == NULL || node->parent == NULL) {
        return FALSE;
    }

    DetachComponentFromParent(node);
    DestroyComponentTree(node, destroyObjects);
    return TRUE;
}

void DestroyComponentTree(ComponentNode* node, int destroyObjects) {
    if(node == NULL) {
        return;
    }

    ComponentNode* child = node->firstChild;
    while(child != NULL) {
        ComponentNode* nextSibling = child->nextSibling;
        DestroyComponentTree(child, destroyObjects);
        child = nextSibling;
    }

    if(destroyObjects && node->obj != NULL) {
        DestroyObj3D(node->obj);
    }

    free(node);
}

void TraverseComponentTree(ComponentNode* node, ComponentNodeCallback callback, void* userData) {
    if(node == NULL) {
        return;
    }

    if(callback != NULL) {
        callback(node, userData);
    }

    ComponentNode* child = node->firstChild;
    while(child != NULL) {
        TraverseComponentTree(child, callback, userData);
        child = child->nextSibling;
    }
}

void TraverseComponentLinks(ComponentNode* node, ComponentLinkCallback callback, void* userData) {
    if(node == NULL || callback == NULL) {
        return;
    }

    ComponentNode* child = node->firstChild;
    while(child != NULL) {
        callback(node, child, userData);
        TraverseComponentLinks(child, callback, userData);
        child = child->nextSibling;
    }
}

typedef struct objTraversalData {
    Obj3DCallback callback;
    void* userData;
} ObjTraversalData;

static void ObjCallbackAdapter(ComponentNode* node, void* userData) {
    ObjTraversalData* traversalData = (ObjTraversalData*)userData;
    if(node->obj != NULL && traversalData != NULL && traversalData->callback != NULL) {
        traversalData->callback(node->obj, traversalData->userData);
    }
}

void ForEachComponentObj(ComponentNode* node, Obj3DCallback callback, void* userData) {
    ObjTraversalData traversalData;
    traversalData.callback = callback;
    traversalData.userData = userData;
    TraverseComponentTree(node, ObjCallbackAdapter, &traversalData);
}

int CountComponentNodes(ComponentNode* node) {
    if(node == NULL) {
        return 0;
    }

    int count = 1;
    ComponentNode* child = node->firstChild;
    while(child != NULL) {
        count += CountComponentNodes(child);
        child = child->nextSibling;
    }

    return count;
}

int CountComponentObjects(ComponentNode* node) {
    if(node == NULL) {
        return 0;
    }

    int count = (node->obj != NULL) ? 1 : 0;
    ComponentNode* child = node->firstChild;
    while(child != NULL) {
        count += CountComponentObjects(child);
        child = child->nextSibling;
    }

    return count;
}

int CountComponentLights(ComponentNode* node) {
    if(node == NULL) {
        return 0;
    }

    int count = node->componentType == COMPONENT_TYPE_LIGHT ? 1 : 0;
    ComponentNode* child = node->firstChild;
    while(child != NULL) {
        count += CountComponentLights(child);
        child = child->nextSibling;
    }

    return count;
}

int GetComponentTreeDepth(ComponentNode* node) {
    if(node == NULL) {
        return 0;
    }

    int maxChildDepth = 0;
    ComponentNode* child = node->firstChild;
    while(child != NULL) {
        int childDepth = GetComponentTreeDepth(child);
        if(childDepth > maxChildDepth) {
            maxChildDepth = childDepth;
        }
        child = child->nextSibling;
    }

    return maxChildDepth + 1;
}

ComponentNode* FindComponentByName(ComponentNode* node, const char* name) {
    if(node == NULL || name == NULL) {
        return NULL;
    }

    if(strcmp(node->name, name) == 0) {
        return node;
    }

    ComponentNode* child = node->firstChild;
    while(child != NULL) {
        ComponentNode* found = FindComponentByName(child, name);
        if(found != NULL) {
            return found;
        }
        child = child->nextSibling;
    }

    return NULL;
}

Vector4 GetComponentWorldPosition(const ComponentNode* node) {
    Vector4 position = vector4Null;
    if(node == NULL) {
        return position;
    }

    position.x = node->transform.worldMatrix.m[0][3];
    position.y = node->transform.worldMatrix.m[1][3];
    position.z = node->transform.worldMatrix.m[2][3];
    position.w = 1.0F;
    return position;
}

Obj3D* CreateObj3D(Mesh* mesh) {
    if(mesh == NULL || mesh->triangleCount > INT_MAX / 2) {
        return NULL;
    }

    Obj3D* obj = malloc(sizeof(Obj3D));
    if(obj == NULL) {
        return NULL;
    }

    obj->meshImported = mesh;
    obj->meshView = CreateMesh(mesh->triangleCount);
    /* Near-plane clipping can split one triangle into two. */
    obj->mesh2DWindowSpace = CreateMesh(mesh->triangleCount * 2);
    obj->visibleTriangles = malloc(sizeof(int) * (size_t)mesh->triangleCount);

    if(obj->meshView == NULL || obj->mesh2DWindowSpace == NULL || obj->visibleTriangles == NULL) {
        DestroyMesh(obj->meshView);
        DestroyMesh(obj->mesh2DWindowSpace);
        free(obj->visibleTriangles);
        free(obj);
        return NULL;
    }

    obj->meshView->triangleCount = 0;
    obj->mesh2DWindowSpace->triangleCount = 0;
    obj->visibleTriangleCount = 0;
    obj->worldMatrix = Matrix4Identity();
    obj->material = (Material){0};
    SetObjMaterialColor(obj, 0.8F, 0.2F, 0.4F);
    obj->triangleCount = mesh->triangleCount;
    return obj;
}

void DestroyObj3D(Obj3D* obj) {
    if(obj == NULL) {
        return;
    }

    DestroyMesh(obj->meshImported);
    DestroyMesh(obj->meshView);
    DestroyMesh(obj->mesh2DWindowSpace);
    free(obj->visibleTriangles);
    free(obj);
}
