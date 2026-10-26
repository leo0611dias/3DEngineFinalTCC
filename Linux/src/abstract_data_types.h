#ifndef ABSTRACT_DATA_TYPES_H
#define ABSTRACT_DATA_TYPES_H

#include <stdint.h>

typedef struct vector2 Vector2;
typedef struct vector3 Vector3;
typedef struct vector4 Vector4;
typedef struct triangle Triangle;
typedef struct matrix4 Matrix4;
typedef struct transform Transform;
typedef struct mesh Mesh;
typedef struct obj3D Obj3D;
typedef struct componentNode ComponentNode;
typedef struct textureAsset TextureAsset;
typedef struct material Material;
typedef struct lightComponent LightComponent;
typedef void (*ComponentNodeCallback)(ComponentNode* node, void* userData);
typedef void (*ComponentLinkCallback)(ComponentNode* parent, ComponentNode* child, void* userData);
typedef void (*Obj3DCallback)(Obj3D* obj, void* userData);

#define COMPONENT_NAME_MAX 32
#define TEXTURE_NAME_MAX 64
#define TEXTURE_PATH_MAX 260

/* Animation roles are defined by each scene module; 0 means "not animated". */
#define COMPONENT_ROLE_NONE 0

typedef enum componentType {
    COMPONENT_TYPE_EMPTY = 0,
    COMPONENT_TYPE_MESH,
    COMPONENT_TYPE_LIGHT
} ComponentType;

typedef enum shapeType {
    SHAPE_TYPE_NONE = 0,
    SHAPE_TYPE_IMPORTED,
    SHAPE_TYPE_CUBOID,
    SHAPE_TYPE_OCTAHEDRON,
    SHAPE_TYPE_SQUARE,
    SHAPE_TYPE_RECTANGLE,
    SHAPE_TYPE_SPHERE,
    SHAPE_TYPE_POLYGON
} ShapeType;

typedef enum lightType {
    LIGHT_TYPE_NONE = 0,
    LIGHT_TYPE_DIRECTIONAL,
    LIGHT_TYPE_POINT
} LightType;

Mesh* CreateMesh(int triangleCount);
void CopyMesh(Mesh* meshDest, const Mesh* meshSrc);
void DestroyMesh(Mesh* mesh);
Transform CreateTransform(void);
ComponentNode* CreateComponentNode(Obj3D* obj);
void SetObjMaterialColor(Obj3D* obj, float r, float g, float b);
void SetComponentName(ComponentNode* node, const char* name);
void StoreComponentBindPose(ComponentNode* node);
void StoreComponentTreeBindPose(ComponentNode* node);
void ResetComponentToBindPose(ComponentNode* node);
void ApplyComponentManualTransform(ComponentNode* node);
void ResetComponentManualTransform(ComponentNode* node);
void TranslateComponentManually(ComponentNode* node, float x, float y, float z);
void RotateComponentManually(ComponentNode* node, float x, float y, float z);
void ScaleComponentManually(ComponentNode* node, float x, float y, float z);
int AddComponentChild(ComponentNode* parent, ComponentNode* child);
int RemoveComponentSubtree(ComponentNode* node, int destroyObjects);
void DestroyComponentTree(ComponentNode* node, int destroyObjects);
void TraverseComponentTree(ComponentNode* node, ComponentNodeCallback callback, void* userData);
void TraverseComponentLinks(ComponentNode* node, ComponentLinkCallback callback, void* userData);
void ForEachComponentObj(ComponentNode* node, Obj3DCallback callback, void* userData);
int CountComponentNodes(ComponentNode* node);
int CountComponentObjects(ComponentNode* node);
int CountComponentLights(ComponentNode* node);
int GetComponentTreeDepth(ComponentNode* node);
ComponentNode* FindComponentByName(ComponentNode* node, const char* name);
Vector4 GetComponentWorldPosition(const ComponentNode* node);
Obj3D* CreateObj3D(Mesh* mesh);
void DestroyObj3D(Obj3D* obj);

struct vector2 {
    float x;
    float y;
};

struct vector3 {
    float x;
    float y;
    float z;
};

/* Position (x, y, z, w) plus the per-vertex attributes carried through the pipeline. */
struct vector4 {
    float x;
    float y;
    float z;
    float w;
    Vector3 normal;
    Vector2 uv;
    Vector3 diffuseLight;
    Vector3 specularLight;
};

struct textureAsset {
    char name[TEXTURE_NAME_MAX];
    char path[TEXTURE_PATH_MAX];
    int width;
    int height;
    uint32_t* pixels;
};

struct material {
    Vector3 color;
    TextureAsset* texture;
    int textureEnabled;
};

struct lightComponent {
    LightType type;
    Vector3 color;
    Vector3 direction;
    float intensity;
    float range;
    int enabled;
};

struct matrix4 {
    float m[4][4];
};

struct transform {
    Vector4 position;
    Vector4 rotation;
    Vector4 scale;
    Matrix4 localMatrix;
    Matrix4 worldMatrix;
};

/*
 * In model and view space `normal` is a unit direction. In window space
 * (Obj3D.mesh2DWindowSpace) it stores the projected tip of that normal,
 * which is only used by the debug overlay.
 */
struct triangle {
    Vector4 vertex[3];
    Vector4 center;
    Vector4 normal;
};

struct mesh {
    int triangleCount;
    int triangleCapacity;
    Triangle* triangle;
};

struct obj3D {
    Material material;
    Matrix4 worldMatrix;
    int triangleCount;
    Mesh* meshImported;
    Mesh* meshView;
    Mesh* mesh2DWindowSpace;
    int* visibleTriangles;
    int visibleTriangleCount;
};

struct componentNode {
    char name[COMPONENT_NAME_MAX];
    ComponentType componentType;
    ShapeType shapeType;
    LightComponent light;
    int animationRole;
    float animationPhase;
    float animationWeight;
    Vector4 bindPosition;
    Vector4 bindRotation;
    Vector4 bindScale;
    Vector4 manualPositionOffset;
    Vector4 manualRotationOffset;
    Vector4 manualScaleMultiplier;
    Transform transform;
    Obj3D* obj;
    ComponentNode* parent;
    ComponentNode* firstChild;
    ComponentNode* nextSibling;
};

#endif
