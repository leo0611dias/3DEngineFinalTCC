#include <math.h>

#include "./abstract_data_types.h"
#include "./geometry_operations.h"
#include "./scene_lighting.h"

#define MAX_ACTIVE_LIGHTS 16
#define LIGHT_EPSILON 0.000001F
#define AMBIENT_LIGHT 0.10F
#define SPECULAR_POWER 24.0F
#define SPECULAR_STRENGTH 0.32F

typedef struct runtimeLight {
    LightType type;
    Vector3 color;
    Vector3 direction;
    Vector3 position;
    float intensity;
    float range;
} RuntimeLight;

static RuntimeLight activeLights[MAX_ACTIVE_LIGHTS];
static int activeLightCount = 0;

static float Clamp(float value, float minimum, float maximum) {
    if(value < minimum) return minimum;
    if(value > maximum) return maximum;
    return value;
}

static Vector3 Add(Vector3 first, Vector3 second) {
    return (Vector3){
        first.x + second.x,
        first.y + second.y,
        first.z + second.z
    };
}

static Vector3 Subtract(Vector3 first, Vector3 second) {
    return (Vector3){
        first.x - second.x,
        first.y - second.y,
        first.z - second.z
    };
}

static Vector3 Scale(Vector3 vector, float amount) {
    return (Vector3){vector.x * amount, vector.y * amount, vector.z * amount};
}

static float Dot(Vector3 first, Vector3 second) {
    return first.x * second.x + first.y * second.y + first.z * second.z;
}

static float Length(Vector3 vector) {
    return sqrtf(Dot(vector, vector));
}

static Vector3 Normalize(Vector3 vector) {
    float length = Length(vector);
    if(length <= LIGHT_EPSILON) {
        return (Vector3){0.0F, 0.0F, 0.0F};
    }
    return Scale(vector, 1.0F / length);
}

static Vector3 TransformDirection(Vector3 direction, Matrix4 matrix) {
    Vector3 transformed = {
        matrix.m[0][0] * direction.x + matrix.m[0][1] * direction.y + matrix.m[0][2] * direction.z,
        matrix.m[1][0] * direction.x + matrix.m[1][1] * direction.y + matrix.m[1][2] * direction.z,
        matrix.m[2][0] * direction.x + matrix.m[2][1] * direction.y + matrix.m[2][2] * direction.z
    };
    return Normalize(transformed);
}

ComponentNode* CreateLightNode(LightType type, const char* name) {
    if(type != LIGHT_TYPE_DIRECTIONAL && type != LIGHT_TYPE_POINT) {
        return NULL;
    }

    ComponentNode* node = CreateComponentNode(NULL);
    if(node == NULL) {
        return NULL;
    }

    SetComponentName(node, name);
    node->componentType = COMPONENT_TYPE_LIGHT;
    node->shapeType = SHAPE_TYPE_NONE;
    node->light.type = type;
    node->light.enabled = 1;
    node->light.intensity = type == LIGHT_TYPE_DIRECTIONAL ? 1.0F : 2.0F;
    node->light.range = 6.0F;
    node->light.color = (Vector3){1.0F, 0.96F, 0.90F};
    node->light.direction = (Vector3){1.0F, -1.0F, -1.0F};
    if(type == LIGHT_TYPE_POINT) {
        node->transform.position.x = 1.5F;
        node->transform.position.y = -1.5F;
        node->transform.position.z = -1.5F;
    }
    StoreComponentBindPose(node);
    return node;
}

int AddDefaultSceneLight(ComponentNode* root) {
    if(root == NULL || CountComponentLights(root) > 0) {
        return root != NULL;
    }

    ComponentNode* light = CreateLightNode(LIGHT_TYPE_DIRECTIONAL, "directional_light");
    if(light == NULL) {
        return 0;
    }
    if(!AddComponentChild(root, light)) {
        DestroyComponentTree(light, 1);
        return 0;
    }
    return 1;
}

static void CollectLight(ComponentNode* node, void* userData) {
    (void)userData;
    if(
        node == NULL ||
        node->componentType != COMPONENT_TYPE_LIGHT ||
        !node->light.enabled ||
        activeLightCount >= MAX_ACTIVE_LIGHTS
    ) {
        return;
    }

    RuntimeLight* runtime = &activeLights[activeLightCount++];
    runtime->type = node->light.type;
    runtime->color = node->light.color;
    runtime->intensity = Clamp(node->light.intensity, 0.0F, 20.0F);
    runtime->range = Clamp(node->light.range, 0.1F, 100.0F);

    Matrix4 worldMatrix = GetTransformWorldMatrix(&node->transform);
    runtime->direction = TransformDirection(node->light.direction, worldMatrix);
    Vector4 worldPosition = GetTransformWorldPosition(&node->transform);
    runtime->position = (Vector3){worldPosition.x, worldPosition.y, worldPosition.z};
}

void SceneLightingBeginFrame(ComponentNode* root) {
    activeLightCount = 0;
    TraverseComponentTree(root, CollectLight, NULL);
}

static float PointAttenuation(const RuntimeLight* light, float distance) {
    float normalizedDistance = distance / light->range;
    if(normalizedDistance >= 1.0F) {
        return 0.0F;
    }

    float distanceSquared = normalizedDistance * normalizedDistance;
    float rangeWindow = 1.0F - distanceSquared * distanceSquared;
    rangeWindow *= rangeWindow;
    return light->intensity * rangeWindow /
        (1.0F + 2.0F * normalizedDistance + distanceSquared);
}

static void EvaluateVertexLighting(Vector4 worldVertex, Vector3* diffuse, Vector3* specular) {
    Vector3 position = {worldVertex.x, worldVertex.y, worldVertex.z};
    Vector3 normal = Normalize(worldVertex.normal);
    Vector3 viewDirection = Normalize(Scale(position, -1.0F));
    *diffuse = (Vector3){AMBIENT_LIGHT, AMBIENT_LIGHT, AMBIENT_LIGHT};
    *specular = (Vector3){0.0F, 0.0F, 0.0F};

    for(int index = 0; index < activeLightCount; index++) {
        const RuntimeLight* light = &activeLights[index];
        Vector3 directionToLight;
        float strength;

        if(light->type == LIGHT_TYPE_POINT) {
            Vector3 delta = Subtract(light->position, position);
            float distance = Length(delta);
            directionToLight = Normalize(delta);
            strength = PointAttenuation(light, distance);
        } else {
            directionToLight = light->direction;
            strength = light->intensity;
        }

        float normalProjection = Clamp(Dot(normal, directionToLight), 0.0F, 1.0F);
        if(normalProjection <= 0.0F || strength <= 0.0F) {
            continue;
        }

        Vector3 diffuseContribution = Scale(
            light->color,
            normalProjection * strength
        );
        *diffuse = Add(*diffuse, diffuseContribution);

        Vector3 halfVector = Normalize(Add(directionToLight, viewDirection));
        float specularProjection = Clamp(Dot(normal, halfVector), 0.0F, 1.0F);
        float highlight = powf(specularProjection, SPECULAR_POWER) * strength * SPECULAR_STRENGTH;
        *specular = Add(*specular, Scale(light->color, highlight));
    }

    diffuse->x = Clamp(diffuse->x, 0.0F, 3.0F);
    diffuse->y = Clamp(diffuse->y, 0.0F, 3.0F);
    diffuse->z = Clamp(diffuse->z, 0.0F, 3.0F);
    specular->x = Clamp(specular->x, 0.0F, 2.0F);
    specular->y = Clamp(specular->y, 0.0F, 2.0F);
    specular->z = Clamp(specular->z, 0.0F, 2.0F);
}

void SceneLightingApply(Obj3D* object) {
    if(object == NULL) {
        return;
    }

    for(int triangleIndex = 0; triangleIndex < object->triangleCount; triangleIndex++) {
        for(int vertexIndex = 0; vertexIndex < 3; vertexIndex++) {
            Vector3 diffuse;
            Vector3 specular;
            EvaluateVertexLighting(
                object->meshBufferOut->triangle[triangleIndex].vertex[vertexIndex],
                &diffuse,
                &specular
            );
            Vector4* projected = &object->meshProjected->triangle[triangleIndex].vertex[vertexIndex];
            projected->diffuseLight = diffuse;
            projected->specularLight = specular;
            projected->shadeColor = (diffuse.x + diffuse.y + diffuse.z) / 3.0F;
            projected->specularColor = (specular.x + specular.y + specular.z) / 3.0F;
        }
    }
}

int SceneLightingGetActiveCount(void) {
    return activeLightCount;
}

const char* GetLightTypeName(LightType type) {
    switch(type) {
        case LIGHT_TYPE_DIRECTIONAL: return "DIRECTIONAL";
        case LIGHT_TYPE_POINT: return "POINT";
        default: return "NONE";
    }
}
