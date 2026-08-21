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

typedef enum componentAnimationRole {
    COMPONENT_ROLE_NONE = 0,
    COMPONENT_ROLE_TORSO,
    COMPONENT_ROLE_HEAD,
    COMPONENT_ROLE_LEFT_UPPER_ARM,
    COMPONENT_ROLE_LEFT_FOREARM,
    COMPONENT_ROLE_LEFT_HAND,
    COMPONENT_ROLE_RIGHT_UPPER_ARM,
    COMPONENT_ROLE_RIGHT_FOREARM,
    COMPONENT_ROLE_RIGHT_HAND,
    COMPONENT_ROLE_LEFT_THIGH,
    COMPONENT_ROLE_LEFT_SHIN,
    COMPONENT_ROLE_LEFT_FOOT,
    COMPONENT_ROLE_RIGHT_THIGH,
    COMPONENT_ROLE_RIGHT_SHIN,
    COMPONENT_ROLE_RIGHT_FOOT,
    COMPONENT_ROLE_ARM_BASE,
    COMPONENT_ROLE_ARM_CLAW_LEFT,
    COMPONENT_ROLE_ARM_CLAW_RIGHT,
    COMPONENT_ROLE_EXCAVATOR_TURRET,
    COMPONENT_ROLE_EXCAVATOR_BOOM,
    COMPONENT_ROLE_EXCAVATOR_STICK,
    COMPONENT_ROLE_EXCAVATOR_BUCKET,
    COMPONENT_ROLE_TURBINE_NACELLE,
    COMPONENT_ROLE_TURBINE_HUB,
    COMPONENT_ROLE_ORBIT_EARTH,
    COMPONENT_ROLE_ORBIT_MOON,
    COMPONENT_ROLE_ORBIT_MARS,
    COMPONENT_ROLE_CELESTIAL_SPIN,
    COMPONENT_ROLE_FERRIS_WHEEL,
    COMPONENT_ROLE_FERRIS_CABIN,
    COMPONENT_ROLE_HAND_WRIST,
    COMPONENT_ROLE_HAND_FINGER_BASE,
    COMPONENT_ROLE_HAND_FINGER_MIDDLE,
    COMPONENT_ROLE_HAND_FINGER_TIP
} ComponentAnimationRole;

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

struct vector4 {
    float x;
    float y;
    float z;
    float w;
    Vector3 normal;
    Vector2 uv;
    Vector3 diffuseLight;
    Vector3 specularLight;
    float shadeColor;
    float specularColor;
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
    Transform* parent;
};

struct triangle {
    Vector4 vertex[3];
    Vector4 center;
    Vector4 normal;
    float shadeColor;
};

struct mesh {
    int triangleCount;
    int triangleCapacity;
    Triangle* triangle;
    Vector4 pivot;
};

struct obj3D {
    Vector4 pivot;
    Material material;
    Transform transform;
    int triangleCount;
    Mesh* meshImported;
    Mesh* meshBufferIn;
    Mesh* meshBufferOut;
    Mesh* meshProjected;
    Mesh* mesh2DWindowSpace;
};

struct componentNode {
    char name[COMPONENT_NAME_MAX];
    ComponentType componentType;
    ShapeType shapeType;
    LightComponent light;
    ComponentAnimationRole animationRole;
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
