#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "./abstract_data_types.h"
#include "./scene_primitives.h"
#include "./shape_factory.h"

static void FailSceneAllocation(const char* componentName) {
    fprintf(stderr, "ERROR, scene component was not allocated: %s\n", componentName);
    exit(EXIT_FAILURE);
}

Vector4 SceneVector(float x, float y, float z) {
    Vector4 value = {0};
    value.x = x;
    value.y = y;
    value.z = z;
    value.w = 1.0F;
    return value;
}

static void SetTriangle(
    Mesh* mesh,
    int index,
    Vector4 first,
    Vector4 second,
    Vector4 third,
    Vector4 normal
) {
    mesh->triangle[index].vertex[0] = first;
    mesh->triangle[index].vertex[1] = second;
    mesh->triangle[index].vertex[2] = third;
    mesh->triangle[index].normal = normal;

    mesh->triangle[index].center.x = (first.x + second.x + third.x) / 3.0F;
    mesh->triangle[index].center.y = (first.y + second.y + third.y) / 3.0F;
    mesh->triangle[index].center.z = (first.z + second.z + third.z) / 3.0F;

    for(int vertexIndex = 0; vertexIndex < 3; vertexIndex++) {
        mesh->triangle[index].vertex[vertexIndex].normal.x = normal.x;
        mesh->triangle[index].vertex[vertexIndex].normal.y = normal.y;
        mesh->triangle[index].vertex[vertexIndex].normal.z = normal.z;
    }
}

static Mesh* CreateCuboidMesh(
    float minX,
    float maxX,
    float minY,
    float maxY,
    float minZ,
    float maxZ
) {
    Mesh* mesh = CreateMesh(12);
    if(mesh == NULL) {
        return NULL;
    }

    Vector4 p000 = SceneVector(minX, minY, minZ);
    Vector4 p100 = SceneVector(maxX, minY, minZ);
    Vector4 p010 = SceneVector(minX, maxY, minZ);
    Vector4 p110 = SceneVector(maxX, maxY, minZ);
    Vector4 p001 = SceneVector(minX, minY, maxZ);
    Vector4 p101 = SceneVector(maxX, minY, maxZ);
    Vector4 p011 = SceneVector(minX, maxY, maxZ);
    Vector4 p111 = SceneVector(maxX, maxY, maxZ);

    SetTriangle(mesh, 0, p000, p010, p110, SceneVector(0.0F, 0.0F, -1.0F));
    SetTriangle(mesh, 1, p000, p110, p100, SceneVector(0.0F, 0.0F, -1.0F));
    SetTriangle(mesh, 2, p001, p101, p111, SceneVector(0.0F, 0.0F, 1.0F));
    SetTriangle(mesh, 3, p001, p111, p011, SceneVector(0.0F, 0.0F, 1.0F));
    SetTriangle(mesh, 4, p000, p001, p011, SceneVector(-1.0F, 0.0F, 0.0F));
    SetTriangle(mesh, 5, p000, p011, p010, SceneVector(-1.0F, 0.0F, 0.0F));
    SetTriangle(mesh, 6, p100, p110, p111, SceneVector(1.0F, 0.0F, 0.0F));
    SetTriangle(mesh, 7, p100, p111, p101, SceneVector(1.0F, 0.0F, 0.0F));
    SetTriangle(mesh, 8, p000, p100, p101, SceneVector(0.0F, -1.0F, 0.0F));
    SetTriangle(mesh, 9, p000, p101, p001, SceneVector(0.0F, -1.0F, 0.0F));
    SetTriangle(mesh, 10, p010, p011, p111, SceneVector(0.0F, 1.0F, 0.0F));
    SetTriangle(mesh, 11, p010, p111, p110, SceneVector(0.0F, 1.0F, 0.0F));

    return mesh;
}

static void SetOutwardTriangle(Mesh* mesh, int index, Vector4 first, Vector4 second, Vector4 third) {
    Vector4 edgeA = SceneVector(second.x - first.x, second.y - first.y, second.z - first.z);
    Vector4 edgeB = SceneVector(third.x - first.x, third.y - first.y, third.z - first.z);
    Vector4 normal = SceneVector(
        (edgeA.y * edgeB.z) - (edgeA.z * edgeB.y),
        (edgeA.z * edgeB.x) - (edgeA.x * edgeB.z),
        (edgeA.x * edgeB.y) - (edgeA.y * edgeB.x)
    );
    Vector4 center = SceneVector(
        (first.x + second.x + third.x) / 3.0F,
        (first.y + second.y + third.y) / 3.0F,
        (first.z + second.z + third.z) / 3.0F
    );

    float outwardDirection =
        (normal.x * center.x) +
        (normal.y * center.y) +
        (normal.z * center.z);

    if(outwardDirection < 0.0F) {
        Vector4 temporary = second;
        second = third;
        third = temporary;
        normal.x = -normal.x;
        normal.y = -normal.y;
        normal.z = -normal.z;
    }

    float length = sqrtf(
        (normal.x * normal.x) +
        (normal.y * normal.y) +
        (normal.z * normal.z)
    );
    if(length > 0.0F) {
        normal.x /= length;
        normal.y /= length;
        normal.z /= length;
    }
    normal.w = 0.0F;

    SetTriangle(mesh, index, first, second, third, normal);
}

static Mesh* CreateOctahedronMesh(float radiusX, float radiusY, float radiusZ) {
    Mesh* mesh = CreateMesh(8);
    if(mesh == NULL) {
        return NULL;
    }

    Vector4 top = SceneVector(0.0F, -radiusY, 0.0F);
    Vector4 bottom = SceneVector(0.0F, radiusY, 0.0F);
    Vector4 left = SceneVector(-radiusX, 0.0F, 0.0F);
    Vector4 right = SceneVector(radiusX, 0.0F, 0.0F);
    Vector4 front = SceneVector(0.0F, 0.0F, -radiusZ);
    Vector4 back = SceneVector(0.0F, 0.0F, radiusZ);

    SetOutwardTriangle(mesh, 0, top, right, front);
    SetOutwardTriangle(mesh, 1, top, back, right);
    SetOutwardTriangle(mesh, 2, top, left, back);
    SetOutwardTriangle(mesh, 3, top, front, left);
    SetOutwardTriangle(mesh, 4, bottom, front, right);
    SetOutwardTriangle(mesh, 5, bottom, right, back);
    SetOutwardTriangle(mesh, 6, bottom, back, left);
    SetOutwardTriangle(mesh, 7, bottom, left, front);

    return mesh;
}

static ComponentNode* CreateSceneNode(
    const char* name,
    ComponentAnimationRole role,
    Mesh* mesh,
    float red,
    float green,
    float blue
) {
    if(mesh == NULL) {
        FailSceneAllocation(name);
    }

    GenerateBoxUVs(mesh);

    Obj3D* object = CreateObj3D(mesh);
    if(object == NULL) {
        DestroyMesh(mesh);
        FailSceneAllocation(name);
    }

    SetObjMaterialColor(object, red, green, blue);

    ComponentNode* node = CreateComponentNode(object);
    if(node == NULL) {
        DestroyObj3D(object);
        FailSceneAllocation(name);
    }

    SetComponentName(node, name);
    node->animationRole = role;
    return node;
}

ComponentNode* CreateSceneCuboid(
    const char* name,
    ComponentAnimationRole role,
    float minX,
    float maxX,
    float minY,
    float maxY,
    float minZ,
    float maxZ,
    float red,
    float green,
    float blue
) {
    ComponentNode* node = CreateSceneNode(
        name,
        role,
        CreateCuboidMesh(minX, maxX, minY, maxY, minZ, maxZ),
        red,
        green,
        blue
    );
    node->shapeType = SHAPE_TYPE_CUBOID;
    return node;
}

ComponentNode* CreateSceneOctahedron(
    const char* name,
    ComponentAnimationRole role,
    float radiusX,
    float radiusY,
    float radiusZ,
    float red,
    float green,
    float blue
) {
    ComponentNode* node = CreateSceneNode(
        name,
        role,
        CreateOctahedronMesh(radiusX, radiusY, radiusZ),
        red,
        green,
        blue
    );
    node->shapeType = SHAPE_TYPE_OCTAHEDRON;
    return node;
}

ComponentNode* CreateScenePivot(const char* name, ComponentAnimationRole role) {
    ComponentNode* node = CreateComponentNode(NULL);
    if(node == NULL) {
        FailSceneAllocation(name);
    }

    SetComponentName(node, name);
    node->animationRole = role;
    return node;
}

void AttachSceneChild(ComponentNode* parent, ComponentNode* child) {
    if(parent == NULL || child == NULL) {
        FailSceneAllocation("parent-child link");
    }

    if(!AddComponentChild(parent, child)) {
        fprintf(stderr, "ERROR, invalid parent-child relationship: %s -> %s\n", parent->name, child->name);
        exit(EXIT_FAILURE);
    }
}

void PrintSceneSummary(const char* label, ComponentNode* root) {
    fprintf(
        stderr,
        "Created %s hierarchy demo (%d nodes, %d objects, depth %d)\n",
        label,
        CountComponentNodes(root),
        CountComponentObjects(root),
        GetComponentTreeDepth(root)
    );
}

ComponentNode* CreateDemoRoot(
    const char* name,
    float x,
    float y,
    float z,
    float rotationY
) {
    ComponentNode* root = CreateScenePivot(name, COMPONENT_ROLE_NONE);
    root->transform.position = SceneVector(x, y, z);
    root->transform.rotation.y = rotationY;
    return root;
}

ComponentNode* FinishScene(ComponentNode* root, const char* label) {
    StoreComponentTreeBindPose(root);
    PrintSceneSummary(label, root);
    return root;
}
