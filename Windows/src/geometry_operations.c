
#include <stdio.h>
#include <SDL2/SDL.h>
#include <stdlib.h>
#include <math.h>

#include "./abstract_data_types.h"
#include "./geometry_operations.h"
#include "./constants.h"
#include "./globals.h"

#define VECTOR_EPSILON 0.000001f

Matrix4 Matrix4Identity(void) {
    Matrix4 matrix = {{{0}}};
    matrix.m[0][0] = 1.0F;
    matrix.m[1][1] = 1.0F;
    matrix.m[2][2] = 1.0F;
    matrix.m[3][3] = 1.0F;
    return matrix;
}

Matrix4 Matrix4Multiply(Matrix4 left, Matrix4 right) {
    Matrix4 result = {{{0}}};

    for(int row = 0; row < 4; row++) {
        for(int col = 0; col < 4; col++) {
            for(int k = 0; k < 4; k++) {
                result.m[row][col] += left.m[row][k] * right.m[k][col];
            }
        }
    }

    return result;
}

Matrix4 Matrix4Translation(Vector4 position) {
    Matrix4 matrix = Matrix4Identity();
    matrix.m[0][3] = position.x;
    matrix.m[1][3] = position.y;
    matrix.m[2][3] = position.z;
    return matrix;
}

Matrix4 Matrix4Scale(Vector4 scale) {
    Matrix4 matrix = Matrix4Identity();
    matrix.m[0][0] = scale.x;
    matrix.m[1][1] = scale.y;
    matrix.m[2][2] = scale.z;
    return matrix;
}

Matrix4 Matrix4RotationX(float radians) {
    Matrix4 matrix = Matrix4Identity();
    matrix.m[1][1] = cosf(radians);
    matrix.m[1][2] = -sinf(radians);
    matrix.m[2][1] = sinf(radians);
    matrix.m[2][2] = cosf(radians);
    return matrix;
}

Matrix4 Matrix4RotationY(float radians) {
    Matrix4 matrix = Matrix4Identity();
    matrix.m[0][0] = cosf(radians);
    matrix.m[0][2] = sinf(radians);
    matrix.m[2][0] = -sinf(radians);
    matrix.m[2][2] = cosf(radians);
    return matrix;
}

Matrix4 Matrix4RotationZ(float radians) {
    Matrix4 matrix = Matrix4Identity();
    matrix.m[0][0] = cosf(radians);
    matrix.m[0][1] = -sinf(radians);
    matrix.m[1][0] = sinf(radians);
    matrix.m[1][1] = cosf(radians);
    return matrix;
}

Matrix4 GetTransformLocalMatrix(Transform* transform) {
    if(transform == NULL) {
        return Matrix4Identity();
    }

    Matrix4 translation = Matrix4Translation(transform->position);
    Matrix4 rotationX = Matrix4RotationX(transform->rotation.x);
    Matrix4 rotationY = Matrix4RotationY(transform->rotation.y);
    Matrix4 rotationZ = Matrix4RotationZ(transform->rotation.z);
    Matrix4 scale = Matrix4Scale(transform->scale);

    Matrix4 rotation = Matrix4Multiply(rotationZ, Matrix4Multiply(rotationY, rotationX));
    transform->localMatrix = Matrix4Multiply(translation, Matrix4Multiply(rotation, scale));
    return transform->localMatrix;
}

/* Inverse-transpose of the upper 3x3 block: keeps normals perpendicular under non-uniform scale. */
Matrix4 GetNormalMatrix(Matrix4 matrix) {
    float a = matrix.m[0][0];
    float b = matrix.m[0][1];
    float c = matrix.m[0][2];
    float d = matrix.m[1][0];
    float e = matrix.m[1][1];
    float f = matrix.m[1][2];
    float g = matrix.m[2][0];
    float h = matrix.m[2][1];
    float i = matrix.m[2][2];

    float determinant =
        a * ((e * i) - (f * h)) -
        b * ((d * i) - (f * g)) +
        c * ((d * h) - (e * g));

    if(fabsf(determinant) <= VECTOR_EPSILON) {
        return matrix;
    }

    float inverseDeterminant = 1.0F / determinant;
    Matrix4 normalMatrix = Matrix4Identity();
    normalMatrix.m[0][0] = ((e * i) - (f * h)) * inverseDeterminant;
    normalMatrix.m[0][1] = ((f * g) - (d * i)) * inverseDeterminant;
    normalMatrix.m[0][2] = ((d * h) - (e * g)) * inverseDeterminant;
    normalMatrix.m[1][0] = ((c * h) - (b * i)) * inverseDeterminant;
    normalMatrix.m[1][1] = ((a * i) - (c * g)) * inverseDeterminant;
    normalMatrix.m[1][2] = ((b * g) - (a * h)) * inverseDeterminant;
    normalMatrix.m[2][0] = ((b * f) - (c * e)) * inverseDeterminant;
    normalMatrix.m[2][1] = ((c * d) - (a * f)) * inverseDeterminant;
    normalMatrix.m[2][2] = ((a * e) - (b * d)) * inverseDeterminant;
    return normalMatrix;
}

static void UpdateComponentWorldMatrix(ComponentNode* node, const Matrix4* parentWorld) {
    Matrix4 localMatrix = GetTransformLocalMatrix(&node->transform);
    node->transform.worldMatrix = parentWorld != NULL
        ? Matrix4Multiply(*parentWorld, localMatrix)
        : localMatrix;

    if(node->obj != NULL) {
        node->obj->worldMatrix = node->transform.worldMatrix;
    }

    for(ComponentNode* child = node->firstChild; child != NULL; child = child->nextSibling) {
        UpdateComponentWorldMatrix(child, &node->transform.worldMatrix);
    }
}

void UpdateComponentWorldMatrices(ComponentNode* root) {
    if(root != NULL) {
        UpdateComponentWorldMatrix(root, NULL);
    }
}

Vector4 MulMatrix4Vector3(Vector4 vecIn, Matrix4 mat4) {

    float w;
    Vector4 vecOut = vecIn;

    vecOut.x = mat4.m[0][0] * vecIn.x + mat4.m[0][1] * vecIn.y + mat4.m[0][2] * vecIn.z + mat4.m[0][3];
    vecOut.y = mat4.m[1][0] * vecIn.x + mat4.m[1][1] * vecIn.y + mat4.m[1][2] * vecIn.z + mat4.m[1][3];
    vecOut.z = mat4.m[2][0] * vecIn.x + mat4.m[2][1] * vecIn.y + mat4.m[2][2] * vecIn.z + mat4.m[2][3];
           w = mat4.m[3][0] * vecIn.x + mat4.m[3][1] * vecIn.y + mat4.m[3][2] * vecIn.z + mat4.m[3][3];

    //divide by w
    if(fabsf(w) > VECTOR_EPSILON) {
        vecOut.x /= w;
        vecOut.y /= w;
        vecOut.z /= w;
    }
    vecOut.w = w;
    return vecOut;
}

Vector3 TransformNormal(Vector3 normal, Matrix4 normalMatrix) {
    Vector3 transformed;
    transformed.x = normalMatrix.m[0][0] * normal.x + normalMatrix.m[0][1] * normal.y + normalMatrix.m[0][2] * normal.z;
    transformed.y = normalMatrix.m[1][0] * normal.x + normalMatrix.m[1][1] * normal.y + normalMatrix.m[1][2] * normal.z;
    transformed.z = normalMatrix.m[2][0] * normal.x + normalMatrix.m[2][1] * normal.y + normalMatrix.m[2][2] * normal.z;
    return NormalizeVector3(transformed);
}

float GetVector3Length(Vector3 vecIn) {
    float length = sqrtf((vecIn.x * vecIn.x) + (vecIn.y * vecIn.y) + (vecIn.z * vecIn.z));
    return length;
}

Vector3 NormalizeVector3(Vector3 vecIn) {
    Vector3 vecOut;
    float length = GetVector3Length(vecIn);

    if(length <= VECTOR_EPSILON) {
        vecOut.x = 0.0F;
        vecOut.y = 0.0F;
        vecOut.z = 0.0F;
        return vecOut;
    }

    vecOut.x = vecIn.x / length;
    vecOut.y = vecIn.y / length;
    vecOut.z = vecIn.z / length;

    return vecOut;
}

static Vector4 TriangleCenter(const Triangle* triangle) {
    Vector4 center = vector4Null;
    center.x = (triangle->vertex[0].x + triangle->vertex[1].x + triangle->vertex[2].x) / 3.0F;
    center.y = (triangle->vertex[0].y + triangle->vertex[1].y + triangle->vertex[2].y) / 3.0F;
    center.z = (triangle->vertex[0].z + triangle->vertex[1].z + triangle->vertex[2].z) / 3.0F;
    center.w = 1.0F;
    return center;
}

/* The camera is fixed at the origin, so world space is also view space. */
void TransformObjToView(Obj3D* obj) {
    if(obj == NULL) {
        return;
    }

    Matrix4 worldMatrix = obj->worldMatrix;
    Matrix4 normalMatrix = GetNormalMatrix(worldMatrix);
    const Mesh* source = obj->meshImported;
    Mesh* destination = obj->meshView;
    destination->triangleCount = source->triangleCount;

    for(int i = 0; i < source->triangleCount; i++) {
        const Triangle* input = &source->triangle[i];
        Triangle* output = &destination->triangle[i];

        for(int j = 0; j < 3; j++) {
            output->vertex[j] = MulMatrix4Vector3(input->vertex[j], worldMatrix);
            output->vertex[j].normal = TransformNormal(input->vertex[j].normal, normalMatrix);
        }

        output->center = TriangleCenter(output);

        Vector3 faceNormal = {input->normal.x, input->normal.y, input->normal.z};
        faceNormal = TransformNormal(faceNormal, normalMatrix);
        output->normal = vector4Null;
        output->normal.x = faceNormal.x;
        output->normal.y = faceNormal.y;
        output->normal.z = faceNormal.z;
    }
}

void CullObjTriangles(Obj3D* obj) {
    if(obj == NULL) {
        return;
    }

    int visibleCount = 0;
    const Mesh* view = obj->meshView;

    for(int i = 0; i < view->triangleCount; i++) {
        const Triangle* triangle = &view->triangle[i];

        if(
            triangle->vertex[0].z <= zNear &&
            triangle->vertex[1].z <= zNear &&
            triangle->vertex[2].z <= zNear
        ) {
            continue;
        }

        /* Backface culling: the face must point against the ray from the camera (origin). */
        float facing =
            triangle->normal.x * triangle->center.x +
            triangle->normal.y * triangle->center.y +
            triangle->normal.z * triangle->center.z;
        if(facing < 0.0F) {
            obj->visibleTriangles[visibleCount++] = i;
        }
    }

    obj->visibleTriangleCount = visibleCount;
}

static Vector3 LerpVector3(Vector3 first, Vector3 second, float amount) {
    Vector3 result;
    result.x = first.x + (second.x - first.x) * amount;
    result.y = first.y + (second.y - first.y) * amount;
    result.z = first.z + (second.z - first.z) * amount;
    return result;
}

static Vector4 LerpVertex(const Vector4* first, const Vector4* second, float amount) {
    Vector4 result = *first;
    result.x = first->x + (second->x - first->x) * amount;
    result.y = first->y + (second->y - first->y) * amount;
    result.z = first->z + (second->z - first->z) * amount;
    result.w = first->w + (second->w - first->w) * amount;
    result.normal = NormalizeVector3(LerpVector3(first->normal, second->normal, amount));
    result.uv.x = first->uv.x + (second->uv.x - first->uv.x) * amount;
    result.uv.y = first->uv.y + (second->uv.y - first->uv.y) * amount;
    result.diffuseLight = LerpVector3(first->diffuseLight, second->diffuseLight, amount);
    result.specularLight = LerpVector3(first->specularLight, second->specularLight, amount);
    return result;
}

/* Sutherland-Hodgman against the plane z = nearZ; returns how many triangles were produced (0-2). */
int ClipTriangleAgainstNearPlane(const Triangle* input, float nearZ, Triangle output[2]) {
    Vector4 polygon[4];
    int polygonCount = 0;

    for(int i = 0; i < 3; i++) {
        const Vector4* current = &input->vertex[i];
        const Vector4* next = &input->vertex[(i + 1) % 3];
        int currentInside = current->z >= nearZ;
        int nextInside = next->z >= nearZ;

        if(currentInside) {
            polygon[polygonCount++] = *current;
        }
        if(currentInside != nextInside) {
            float amount = (nearZ - current->z) / (next->z - current->z);
            polygon[polygonCount++] = LerpVertex(current, next, amount);
        }
    }

    if(polygonCount < 3) {
        return 0;
    }

    int triangleCount = polygonCount - 2;
    for(int index = 0; index < triangleCount; index++) {
        output[index].vertex[0] = polygon[0];
        output[index].vertex[1] = polygon[index + 1];
        output[index].vertex[2] = polygon[index + 2];
        output[index].normal = input->normal;
        output[index].center = TriangleCenter(&output[index]);
    }

    return triangleCount;
}

static Vector4 ProjectToWindow(Vector4 viewPoint, Matrix4 projection) {
    Vector4 projected = MulMatrix4Vector3(viewPoint, projection);
    projected.x = (projected.x + 1.0F) * 0.5F * (float)WINDOW_WIDTH;
    projected.y = (projected.y + 1.0F) * 0.5F * (float)WINDOW_HEIGHT;
    return projected;
}

static Triangle ProjectTriangleToWindow(const Triangle* viewTriangle, Matrix4 projection) {
    Triangle windowTriangle;

    for(int i = 0; i < 3; i++) {
        windowTriangle.vertex[i] = ProjectToWindow(viewTriangle->vertex[i], projection);
    }
    windowTriangle.center = ProjectToWindow(viewTriangle->center, projection);

    Vector4 normalTip = viewTriangle->center;
    normalTip.x += viewTriangle->normal.x;
    normalTip.y += viewTriangle->normal.y;
    normalTip.z += viewTriangle->normal.z;
    windowTriangle.normal = normalTip.z > zNear
        ? ProjectToWindow(normalTip, projection)
        : windowTriangle.center;

    return windowTriangle;
}

void ProjectObjToWindow(Obj3D* obj, Matrix4 projection) {
    if(obj == NULL) {
        return;
    }

    Mesh* windowMesh = obj->mesh2DWindowSpace;
    int windowCount = 0;

    for(int k = 0; k < obj->visibleTriangleCount; k++) {
        const Triangle* viewTriangle = &obj->meshView->triangle[obj->visibleTriangles[k]];
        Triangle clipped[2];
        int clippedCount = ClipTriangleAgainstNearPlane(viewTriangle, zNear, clipped);

        for(int c = 0; c < clippedCount && windowCount < windowMesh->triangleCapacity; c++) {
            windowMesh->triangle[windowCount++] = ProjectTriangleToWindow(&clipped[c], projection);
        }
    }

    windowMesh->triangleCount = windowCount;
}
