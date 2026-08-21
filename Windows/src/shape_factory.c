#include <float.h>
#include <math.h>
#include <stdlib.h>

#include "./abstract_data_types.h"
#include "./shape_factory.h"

#define PI 3.14159265358979323846F
#define SPHERE_SLICES 18
#define SPHERE_STACKS 12
#define POLYGON_SIDES 6
#define SHAPE_EPSILON 0.000001F

static Vector4 ShapeVertex(float x, float y, float z, float u, float v) {
    Vector4 vertex = {0};
    vertex.x = x;
    vertex.y = y;
    vertex.z = z;
    vertex.w = 1.0F;
    vertex.uv.x = u;
    vertex.uv.y = v;
    return vertex;
}

static Vector3 FaceNormal(Vector4 first, Vector4 second, Vector4 third) {
    Vector3 edgeA = {
        second.x - first.x,
        second.y - first.y,
        second.z - first.z
    };
    Vector3 edgeB = {
        third.x - first.x,
        third.y - first.y,
        third.z - first.z
    };
    Vector3 normal = {
        (edgeA.y * edgeB.z) - (edgeA.z * edgeB.y),
        (edgeA.z * edgeB.x) - (edgeA.x * edgeB.z),
        (edgeA.x * edgeB.y) - (edgeA.y * edgeB.x)
    };
    float length = sqrtf(
        normal.x * normal.x +
        normal.y * normal.y +
        normal.z * normal.z
    );
    if(length > SHAPE_EPSILON) {
        normal.x /= length;
        normal.y /= length;
        normal.z /= length;
    }
    return normal;
}

static void SetTriangle(
    Mesh* mesh,
    int index,
    Vector4 first,
    Vector4 second,
    Vector4 third
) {
    if(mesh == NULL || index < 0 || index >= mesh->triangleCapacity) {
        return;
    }

    Triangle* triangle = &mesh->triangle[index];
    triangle->vertex[0] = first;
    triangle->vertex[1] = second;
    triangle->vertex[2] = third;
    Vector3 normal = FaceNormal(first, second, third);

    triangle->center.x = (first.x + second.x + third.x) / 3.0F;
    triangle->center.y = (first.y + second.y + third.y) / 3.0F;
    triangle->center.z = (first.z + second.z + third.z) / 3.0F;
    triangle->center.w = 1.0F;
    triangle->normal.x = normal.x;
    triangle->normal.y = normal.y;
    triangle->normal.z = normal.z;

    for(int vertexIndex = 0; vertexIndex < 3; vertexIndex++) {
        triangle->vertex[vertexIndex].normal = normal;
    }
}

static void SwapVertices(Vector4* first, Vector4* second) {
    Vector4 temporary = *first;
    *first = *second;
    *second = temporary;
}

static void SetOutwardTriangle(
    Mesh* mesh,
    int index,
    Vector4 first,
    Vector4 second,
    Vector4 third
) {
    Vector3 normal = FaceNormal(first, second, third);
    Vector3 center = {
        (first.x + second.x + third.x) / 3.0F,
        (first.y + second.y + third.y) / 3.0F,
        (first.z + second.z + third.z) / 3.0F
    };
    float outward = normal.x * center.x + normal.y * center.y + normal.z * center.z;
    if(outward < 0.0F) {
        SwapVertices(&second, &third);
    }
    SetTriangle(mesh, index, first, second, third);
}

static Mesh* CreatePlaneMesh(float halfWidth, float halfHeight) {
    Mesh* mesh = CreateMesh(4);
    if(mesh == NULL) {
        return NULL;
    }

    Vector4 topLeft = ShapeVertex(-halfWidth, -halfHeight, 0.0F, 0.0F, 0.0F);
    Vector4 topRight = ShapeVertex(halfWidth, -halfHeight, 0.0F, 1.0F, 0.0F);
    Vector4 bottomLeft = ShapeVertex(-halfWidth, halfHeight, 0.0F, 0.0F, 1.0F);
    Vector4 bottomRight = ShapeVertex(halfWidth, halfHeight, 0.0F, 1.0F, 1.0F);

    SetTriangle(mesh, 0, topLeft, bottomLeft, bottomRight);
    SetTriangle(mesh, 1, topLeft, bottomRight, topRight);
    SetTriangle(mesh, 2, topLeft, bottomRight, bottomLeft);
    SetTriangle(mesh, 3, topLeft, topRight, bottomRight);
    return mesh;
}

static Vector4 SphereVertex(int stack, int slice) {
    float v = (float)stack / (float)SPHERE_STACKS;
    float u = (float)slice / (float)SPHERE_SLICES;
    float latitude = -0.5F * PI + v * PI;
    float longitude = u * 2.0F * PI;
    float radial = cosf(latitude);
    Vector4 vertex = ShapeVertex(
        0.58F * radial * cosf(longitude),
        0.58F * sinf(latitude),
        0.58F * radial * sinf(longitude),
        u,
        1.0F - v
    );
    Vector3 normal = {vertex.x, vertex.y, vertex.z};
    float length = sqrtf(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
    if(length > SHAPE_EPSILON) {
        normal.x /= length;
        normal.y /= length;
        normal.z /= length;
    }
    vertex.normal = normal;
    return vertex;
}

static Mesh* CreateSphereMesh(void) {
    int triangleCount = 2 * SPHERE_SLICES * (SPHERE_STACKS - 1);
    Mesh* mesh = CreateMesh(triangleCount);
    if(mesh == NULL) {
        return NULL;
    }

    int triangleIndex = 0;
    for(int stack = 0; stack < SPHERE_STACKS; stack++) {
        for(int slice = 0; slice < SPHERE_SLICES; slice++) {
            Vector4 lowerLeft = SphereVertex(stack, slice);
            Vector4 lowerRight = SphereVertex(stack, slice + 1);
            Vector4 upperLeft = SphereVertex(stack + 1, slice);
            Vector4 upperRight = SphereVertex(stack + 1, slice + 1);

            if(stack == 0) {
                SetOutwardTriangle(mesh, triangleIndex++, lowerLeft, upperRight, upperLeft);
            } else if(stack == SPHERE_STACKS - 1) {
                SetOutwardTriangle(mesh, triangleIndex++, lowerLeft, lowerRight, upperLeft);
            } else {
                SetOutwardTriangle(mesh, triangleIndex++, lowerLeft, lowerRight, upperRight);
                SetOutwardTriangle(mesh, triangleIndex++, lowerLeft, upperRight, upperLeft);
            }
        }
    }

    for(int index = 0; index < mesh->triangleCount; index++) {
        for(int vertexIndex = 0; vertexIndex < 3; vertexIndex++) {
            Vector4* vertex = &mesh->triangle[index].vertex[vertexIndex];
            Vector3 normal = {vertex->x, vertex->y, vertex->z};
            float length = sqrtf(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
            if(length > SHAPE_EPSILON) {
                normal.x /= length;
                normal.y /= length;
                normal.z /= length;
            }
            vertex->normal = normal;
        }
    }
    return mesh;
}

static Vector4 PolygonVertex(int index) {
    float angle = -0.5F * PI + 2.0F * PI * (float)index / (float)POLYGON_SIDES;
    float x = cosf(angle) * 0.62F;
    float y = sinf(angle) * 0.62F;
    return ShapeVertex(x, y, 0.0F, 0.5F + x / 1.24F, 0.5F + y / 1.24F);
}

static Mesh* CreatePolygonMesh(void) {
    Mesh* mesh = CreateMesh(2 * (POLYGON_SIDES - 2));
    if(mesh == NULL) {
        return NULL;
    }

    Vector4 anchor = PolygonVertex(0);
    int triangleIndex = 0;
    for(int index = 1; index < POLYGON_SIDES - 1; index++) {
        Vector4 second = PolygonVertex(index);
        Vector4 third = PolygonVertex(index + 1);
        SetTriangle(mesh, triangleIndex++, anchor, second, third);
    }
    for(int index = 1; index < POLYGON_SIDES - 1; index++) {
        Vector4 second = PolygonVertex(index + 1);
        Vector4 third = PolygonVertex(index);
        SetTriangle(mesh, triangleIndex++, anchor, second, third);
    }
    return mesh;
}

Mesh* CreateShapeMesh(ShapeType type) {
    switch(type) {
        case SHAPE_TYPE_SQUARE:
            return CreatePlaneMesh(0.55F, 0.55F);
        case SHAPE_TYPE_RECTANGLE:
            return CreatePlaneMesh(0.78F, 0.42F);
        case SHAPE_TYPE_SPHERE:
            return CreateSphereMesh();
        case SHAPE_TYPE_POLYGON:
            return CreatePolygonMesh();
        default:
            return NULL;
    }
}

static Vector3 ShapeColor(ShapeType type) {
    switch(type) {
        case SHAPE_TYPE_SQUARE:
            return (Vector3){0.18F, 0.68F, 0.82F};
        case SHAPE_TYPE_RECTANGLE:
            return (Vector3){0.94F, 0.52F, 0.22F};
        case SHAPE_TYPE_SPHERE:
            return (Vector3){0.32F, 0.76F, 0.42F};
        case SHAPE_TYPE_POLYGON:
            return (Vector3){0.82F, 0.34F, 0.66F};
        default:
            return (Vector3){0.78F, 0.78F, 0.78F};
    }
}

ComponentNode* CreateShapeNode(ShapeType type, const char* name) {
    Mesh* mesh = CreateShapeMesh(type);
    if(mesh == NULL) {
        return NULL;
    }

    Obj3D* object = CreateObj3D(mesh);
    if(object == NULL) {
        DestroyMesh(mesh);
        return NULL;
    }

    Vector3 color = ShapeColor(type);
    SetObjMaterialColor(object, color.x, color.y, color.z);
    ComponentNode* node = CreateComponentNode(object);
    if(node == NULL) {
        DestroyObj3D(object);
        return NULL;
    }

    SetComponentName(node, name);
    node->componentType = COMPONENT_TYPE_MESH;
    node->shapeType = type;
    return node;
}

static float NormalizeCoordinate(float value, float minimum, float maximum) {
    float extent = maximum - minimum;
    return fabsf(extent) > SHAPE_EPSILON ? (value - minimum) / extent : 0.5F;
}

void GenerateBoxUVs(Mesh* mesh) {
    if(mesh == NULL || mesh->triangleCount <= 0) {
        return;
    }

    Vector3 minimum = {FLT_MAX, FLT_MAX, FLT_MAX};
    Vector3 maximum = {-FLT_MAX, -FLT_MAX, -FLT_MAX};
    for(int triangleIndex = 0; triangleIndex < mesh->triangleCount; triangleIndex++) {
        for(int vertexIndex = 0; vertexIndex < 3; vertexIndex++) {
            Vector4 vertex = mesh->triangle[triangleIndex].vertex[vertexIndex];
            if(vertex.x < minimum.x) minimum.x = vertex.x;
            if(vertex.y < minimum.y) minimum.y = vertex.y;
            if(vertex.z < minimum.z) minimum.z = vertex.z;
            if(vertex.x > maximum.x) maximum.x = vertex.x;
            if(vertex.y > maximum.y) maximum.y = vertex.y;
            if(vertex.z > maximum.z) maximum.z = vertex.z;
        }
    }

    for(int triangleIndex = 0; triangleIndex < mesh->triangleCount; triangleIndex++) {
        Triangle* triangle = &mesh->triangle[triangleIndex];
        Vector3 normal = {
            triangle->normal.x,
            triangle->normal.y,
            triangle->normal.z
        };
        float absX = fabsf(normal.x);
        float absY = fabsf(normal.y);
        float absZ = fabsf(normal.z);

        for(int vertexIndex = 0; vertexIndex < 3; vertexIndex++) {
            Vector4* vertex = &triangle->vertex[vertexIndex];
            if(absX >= absY && absX >= absZ) {
                vertex->uv.x = NormalizeCoordinate(vertex->z, minimum.z, maximum.z);
                vertex->uv.y = NormalizeCoordinate(vertex->y, minimum.y, maximum.y);
                if(normal.x < 0.0F) vertex->uv.x = 1.0F - vertex->uv.x;
            } else if(absY >= absZ) {
                vertex->uv.x = NormalizeCoordinate(vertex->x, minimum.x, maximum.x);
                vertex->uv.y = NormalizeCoordinate(vertex->z, minimum.z, maximum.z);
                if(normal.y < 0.0F) vertex->uv.y = 1.0F - vertex->uv.y;
            } else {
                vertex->uv.x = NormalizeCoordinate(vertex->x, minimum.x, maximum.x);
                vertex->uv.y = NormalizeCoordinate(vertex->y, minimum.y, maximum.y);
                if(normal.z < 0.0F) vertex->uv.x = 1.0F - vertex->uv.x;
            }
        }
    }
}

const char* GetShapeTypeName(ShapeType type) {
    switch(type) {
        case SHAPE_TYPE_IMPORTED: return "IMPORTED";
        case SHAPE_TYPE_CUBOID: return "CUBOID";
        case SHAPE_TYPE_OCTAHEDRON: return "OCTAHEDRON";
        case SHAPE_TYPE_SQUARE: return "SQUARE";
        case SHAPE_TYPE_RECTANGLE: return "RECTANGLE";
        case SHAPE_TYPE_SPHERE: return "SPHERE";
        case SHAPE_TYPE_POLYGON: return "POLYGON";
        default: return "EMPTY";
    }
}
