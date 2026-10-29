#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "./abstract_data_types.h"
#include "./constants.h"
#include "./globals.h"
#include "./import_mesh.h"
#include "./scene_registry.h"
#include "./scene_lighting.h"
#include "./shape_factory.h"
#include "./setup.h"

#define PI 3.14159265358979323846F

static int IsProceduralScene(SceneDemoMode sceneMode) {
    const SceneDescriptor* descriptor = FindSceneDescriptorByMode(sceneMode);
    return descriptor != NULL && descriptor->build != NULL;
}

static ComponentNode* BuildProceduralScene(SceneDemoMode sceneMode) {
    const SceneDescriptor* descriptor = FindSceneDescriptorByMode(sceneMode);
    if(descriptor == NULL || descriptor->build == NULL) {
        fprintf(stderr, "ERROR, scene mode is not procedural: %d\n", (int)sceneMode);
        return NULL;
    }

    return descriptor->build();
}

static Mesh* CloneMesh(const Mesh* source) {
    Mesh* clone = CreateMesh(source->triangleCount);
    if(clone != NULL) {
        CopyMesh(clone, source);
    }
    return clone;
}

static const char* GetFileName(const char* path) {
    if(path == NULL) {
        return NULL;
    }

    const char* fileName = path;
    for(const char* cursor = path; *cursor != '\0'; cursor++) {
        if(*cursor == '/' || *cursor == '\\') {
            fileName = cursor + 1;
        }
    }
    return fileName;
}

static int TextEqualsIgnoreCase(const char* first, const char* second) {
    if(first == NULL || second == NULL) {
        return FALSE;
    }

    while(*first != '\0' && *second != '\0') {
        unsigned char firstCharacter = (unsigned char)*first;
        unsigned char secondCharacter = (unsigned char)*second;
        if(tolower(firstCharacter) != tolower(secondCharacter)) {
            return FALSE;
        }
        first++;
        second++;
    }

    return *first == '\0' && *second == '\0';
}

static void ApplyKnownMeshOrientation(const char* meshPath, ComponentNode* root) {
    const char* fileName = GetFileName(meshPath);
    if(TextEqualsIgnoreCase(fileName, "monkey.stl")) {
        root->transform.rotation.z = PI;
    }
}

static void AddHierarchyDemoChild(
    ComponentNode* parent,
    const Mesh* sourceMesh,
    const char* name,
    float xOffset
) {
    Mesh* childMesh = CloneMesh(sourceMesh);
    if(childMesh == NULL) {
        fprintf(stderr, "WARNING, hierarchy demo mesh was not allocated\n");
        return;
    }

    Obj3D* childObject = CreateObj3D(childMesh);
    if(childObject == NULL) {
        DestroyMesh(childMesh);
        fprintf(stderr, "WARNING, hierarchy demo object was not allocated\n");
        return;
    }

    ComponentNode* child = CreateComponentNode(childObject);
    if(child == NULL) {
        DestroyObj3D(childObject);
        fprintf(stderr, "WARNING, hierarchy demo node was not allocated\n");
        return;
    }

    SetComponentName(child, name);
    child->transform.position.x = xOffset;
    if(!AddComponentChild(parent, child)) {
        DestroyComponentTree(child, TRUE);
        fprintf(stderr, "WARNING, hierarchy demo rejected an invalid parent-child link\n");
    }
}

static ComponentNode* BuildMeshScene(const char* meshPath, int showHierarchyExample) {
    Mesh* mesh = ImportMesh(meshPath);
    if(mesh == NULL) {
        return NULL;
    }

    GenerateBoxUVs(mesh);
    Obj3D* object = CreateObj3D(mesh);
    if(object == NULL) {
        DestroyMesh(mesh);
        fprintf(stderr, "ERROR, the object was not allocated\n");
        return NULL;
    }

    ComponentNode* root = CreateComponentNode(object);
    if(root == NULL) {
        DestroyObj3D(object);
        fprintf(stderr, "ERROR, the component hierarchy was not allocated\n");
        return NULL;
    }

    SetComponentName(root, "loaded_mesh");
    root->transform.position.z = 5.0F;
    ApplyKnownMeshOrientation(meshPath != NULL ? meshPath : "monkey.stl", root);

    if(showHierarchyExample) {
        AddHierarchyDemoChild(root, mesh, "left_clone", -1.75F);
        AddHierarchyDemoChild(root, mesh, "right_clone", 1.75F);
    }

    StoreComponentTreeBindPose(root);
    return root;
}

static void InitializeSharedVectors(void) {
    vector4Null = (Vector4){0};
}

static void ConfigurePerspectiveProjection(void) {
    zNear = 0.1F;
    zFar = 1000.0F;
    fov = 40.0F;
    aspectRatio = (float)WINDOW_HEIGHT / (float)WINDOW_WIDTH;
    fovRad = 1.0F / tanf(fov * 0.5F / 180.0F * PI);

    projectionMatrix = (Matrix4){{{0}}};
    projectionMatrix.m[0][0] = aspectRatio * fovRad;
    projectionMatrix.m[1][1] = fovRad;
    projectionMatrix.m[2][2] = zFar / (zFar - zNear);
    projectionMatrix.m[2][3] = (-zFar * zNear) / (zFar - zNear);
    projectionMatrix.m[3][2] = 1.0F;
}

int setup(const char* meshPath, SceneDemoMode sceneMode) {
    InitializeSharedVectors();
    ConfigurePerspectiveProjection();

    if(IsProceduralScene(sceneMode)) {
        my_scene_root = BuildProceduralScene(sceneMode);
    } else {
        my_scene_root = BuildMeshScene(meshPath, sceneMode == SCENE_DEMO_HIERARCHY);
    }

    if(my_scene_root == NULL) {
        return FALSE;
    }

    if(!AddDefaultSceneLight(my_scene_root)) {
        fprintf(stderr, "WARNING, default scene light was not allocated\n");
    }
    return TRUE;
}

/* Swaps the running scene for a procedural one (the 7 demos or the editor scene) without restarting. */
int ReplaceScene(SceneDemoMode sceneMode) {
    if(!IsProceduralScene(sceneMode)) {
        return FALSE;
    }

    ComponentNode* nextRoot = BuildProceduralScene(sceneMode);
    if(nextRoot == NULL) {
        return FALSE;
    }
    if(!AddDefaultSceneLight(nextRoot)) {
        fprintf(stderr, "WARNING, default scene light was not allocated\n");
    }

    ComponentNode* previousRoot = my_scene_root;
    my_scene_root = nextRoot;
    sceneDemoMode = sceneMode;
    sceneElapsedTime = 0.0F;
    DestroyComponentTree(previousRoot, TRUE);
    return TRUE;
}
