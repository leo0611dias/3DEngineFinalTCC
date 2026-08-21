
#include <stdio.h>
#include <SDL2/SDL.h>
#include <stdlib.h>
#include <math.h>

#include "./abstract_data_types.h"
#include "./geometry_operations.h"
#include "./constants.h"
#include "./globals.h"

#define VECTOR_EPSILON 0.000001f

static void SwapMeshBuffers(Obj3D* obj) {
    Mesh* temp = obj->meshBufferOut;
    obj->meshBufferOut = obj->meshBufferIn;
    obj->meshBufferIn = temp;
}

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

Matrix4 GetTransformWorldMatrix(Transform* transform) {
    if(transform == NULL) {
        return Matrix4Identity();
    }

    Matrix4 localMatrix = GetTransformLocalMatrix(transform);
    if(transform->parent != NULL) {
        transform->worldMatrix = Matrix4Multiply(GetTransformWorldMatrix(transform->parent), localMatrix);
    } else {
        transform->worldMatrix = localMatrix;
    }

    return transform->worldMatrix;
}

Vector4 MulMatrix4Vector3(Vector4 vecIn, Matrix4 mat4) {
    
    float w;
    Vector4 vecOut = vecIn;

    vecOut.x = mat4.m[0][0] * vecIn.x + mat4.m[0][1] * vecIn.y + mat4.m[0][2] * vecIn.z + mat4.m[0][3];
    vecOut.y = mat4.m[1][0] * vecIn.x + mat4.m[1][1] * vecIn.y + mat4.m[1][2] * vecIn.z + mat4.m[1][3];
    vecOut.z = mat4.m[2][0] * vecIn.x + mat4.m[2][1] * vecIn.y + mat4.m[2][2] * vecIn.z + mat4.m[2][3];
           w = mat4.m[3][0] * vecIn.x + mat4.m[3][1] * vecIn.y + mat4.m[3][2] * vecIn.z + mat4.m[3][3];

    //divide by w
    if(w != 0) {
        vecOut.x /= w;
        vecOut.y /= w;
        vecOut.z /= w;
    }
    vecOut.w = w;
    return vecOut;
}

float DotProductVec2(Vector4 vec1, Vector4 vec2) {
    float scalar;
    scalar = (vec1.x * vec2.x) + (vec1.y * vec2.y);
    return scalar;
}

float DotProductVec3(Vector4 vec1, Vector3 vec2) {
    float scalar;
    scalar = (vec1.x * vec2.x) + (vec1.y * vec2.y) + (vec1.z * vec2.z);
    return scalar;
}

float DotProductVec4(Vector4 vec1, Vector4 vec2) {
    float scalar;
    scalar = (vec1.x * vec2.x) + (vec1.y * vec2.y) + (vec1.z * vec2.z);
    return scalar;
}

void TranslateObjToPivot(Obj3D* obj) {
    
    obj->meshBufferIn->triangleCount = obj->meshBufferOut->triangleCount;

    for(int i = 0; i < obj->triangleCount; i++) {
        for(int j = 0; j < 3; j++) {
            obj->meshBufferIn->triangle[i].vertex[j].x = obj->meshBufferOut->triangle[i].vertex[j].x + obj->pivot.x;
            obj->meshBufferIn->triangle[i].vertex[j].y = obj->meshBufferOut->triangle[i].vertex[j].y + obj->pivot.y;
            obj->meshBufferIn->triangle[i].vertex[j].z = obj->meshBufferOut->triangle[i].vertex[j].z + obj->pivot.z;
        }
        
        obj->meshBufferIn->triangle[i].center.x = obj->meshBufferOut->triangle[i].center.x + obj->pivot.x;
        obj->meshBufferIn->triangle[i].center.y = obj->meshBufferOut->triangle[i].center.y + obj->pivot.y;
        obj->meshBufferIn->triangle[i].center.z = obj->meshBufferOut->triangle[i].center.z + obj->pivot.z;


        obj->meshBufferIn->triangle[i].normal.x = (
            obj->meshBufferOut->triangle[i].normal.x + obj->meshBufferIn->triangle[i].center.x
        );
        obj->meshBufferIn->triangle[i].normal.y = (
            obj->meshBufferOut->triangle[i].normal.y + obj->meshBufferIn->triangle[i].center.y
        );
        obj->meshBufferIn->triangle[i].normal.z = (
            obj->meshBufferOut->triangle[i].normal.z + obj->meshBufferIn->triangle[i].center.z
        );
    }

    SwapMeshBuffers(obj);

}

void TranslateObjToWorldCenter(Obj3D* obj) {
    
    obj->meshBufferIn->triangleCount = obj->meshBufferOut->triangleCount;

    for(int i = 0; i < obj->triangleCount; i++) {
        for(int j = 0; j < 3; j++) {
            obj->meshBufferIn->triangle[i].vertex[j].x = obj->meshBufferOut->triangle[i].vertex[j].x - obj->pivot.x;
            obj->meshBufferIn->triangle[i].vertex[j].y = obj->meshBufferOut->triangle[i].vertex[j].y - obj->pivot.y;
            obj->meshBufferIn->triangle[i].vertex[j].z = obj->meshBufferOut->triangle[i].vertex[j].z - obj->pivot.z;
        }
    }
    
    //see later if I'll need to translate triangle centers and normals to world center as well
    SwapMeshBuffers(obj);

}

Vector4 GetVector4(Vector4 vecStart, Vector4 vecEnd) {
    Vector4 vecOut;

    vecOut.x = vecEnd.x - vecStart.x;
    vecOut.y = vecEnd.y - vecStart.y;
    vecOut.z = vecEnd.z - vecStart.z;

    return vecOut;
}

Vector4 GetVector4Normalized(Vector4 vecStart, Vector4 vecEnd) {
    return NormalizeVector4(GetVector4(vecStart, vecEnd));
}


float GetVector4Length(Vector4 vecIn) {
    float length = sqrtf((vecIn.x * vecIn.x) + (vecIn.y * vecIn.y) + (vecIn.z * vecIn.z));
    return length;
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


Vector4 NormalizeVector4(Vector4 vecIn) {
    Vector4 vecOut;
    float length = GetVector4Length(vecIn);

    if(length <= VECTOR_EPSILON) {
        vecOut.x = 0.0F;
        vecOut.y = 0.0F;
        vecOut.z = 0.0F;
        vecOut.w = vecIn.w;
        return vecOut;
    }

    vecOut.x = vecIn.x / length;
    vecOut.y = vecIn.y / length;
    vecOut.z = vecIn.z / length;
    vecOut.w = vecIn.w;

    return vecOut;
}


Vector4 NormalToWorldCenter(Obj3D* obj, int triangle_index) {
    
    Vector4 centered_normal;
    
    centered_normal.x = (
        obj->meshBufferOut->triangle[triangle_index].normal.x - obj->meshBufferOut->triangle[triangle_index].center.x
    );
    centered_normal.y = (
        obj->meshBufferOut->triangle[triangle_index].normal.y - obj->meshBufferOut->triangle[triangle_index].center.y
    );
    centered_normal.z = (
        obj->meshBufferOut->triangle[triangle_index].normal.z - obj->meshBufferOut->triangle[triangle_index].center.z
    );
    
    //normalize normal
    centered_normal = NormalizeVector4(centered_normal);

    return centered_normal;

}

static int TriangleIsInFrontOfNearPlane(Obj3D* obj, int triangle_index) {
    for(int i = 0; i < 3; i++) {
        if(obj->meshBufferOut->triangle[triangle_index].vertex[i].z <= zNear) {
            return 0;
        }
    }

    return 1;
}

static Vector3 TransformNormalByMatrix(Vector3 normal, Matrix4 matrix) {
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

    Vector3 transformed;
    if(fabsf(determinant) <= VECTOR_EPSILON) {
        transformed.x = (a * normal.x) + (b * normal.y) + (c * normal.z);
        transformed.y = (d * normal.x) + (e * normal.y) + (f * normal.z);
        transformed.z = (g * normal.x) + (h * normal.y) + (i * normal.z);
        return NormalizeVector3(transformed);
    }

    float inverseDeterminant = 1.0F / determinant;
    transformed.x = (
        ((e * i) - (f * h)) * normal.x +
        ((f * g) - (d * i)) * normal.y +
        ((d * h) - (e * g)) * normal.z
    ) * inverseDeterminant;
    transformed.y = (
        ((c * h) - (b * i)) * normal.x +
        ((a * i) - (c * g)) * normal.y +
        ((b * g) - (a * h)) * normal.z
    ) * inverseDeterminant;
    transformed.z = (
        ((b * f) - (c * e)) * normal.x +
        ((c * d) - (a * f)) * normal.y +
        ((a * e) - (b * d)) * normal.z
    ) * inverseDeterminant;

    return NormalizeVector3(transformed);
}

Vector4 GetTransformWorldPosition(Transform* transform) {
    if(transform == NULL) {
        return vector4Null;
    }

    Vector4 localOrigin = vector4Null;
    Matrix4 worldMatrix = GetTransformWorldMatrix(transform);
    Vector4 worldPosition = MulMatrix4Vector3(localOrigin, worldMatrix);

    return worldPosition;
}

Vector4 GetTransformWorldRotation(Transform* transform) {
    if(transform == NULL) {
        return vector4Null;
    }

    Vector4 worldRotation = transform->rotation;
    if(transform->parent != NULL) {
        Vector4 parentRotation = GetTransformWorldRotation(transform->parent);
        worldRotation.x += parentRotation.x;
        worldRotation.y += parentRotation.y;
        worldRotation.z += parentRotation.z;
    }

    return worldRotation;
}

Vector4 GetTransformWorldScale(Transform* transform) {
    Vector4 worldScale;
    worldScale.x = 1.0F;
    worldScale.y = 1.0F;
    worldScale.z = 1.0F;
    worldScale.w = 1.0F;

    if(transform == NULL) {
        return worldScale;
    }

    worldScale.x = transform->scale.x;
    worldScale.y = transform->scale.y;
    worldScale.z = transform->scale.z;
    worldScale.w = transform->scale.w;

    if(transform->parent != NULL) {
        Vector4 parentScale = GetTransformWorldScale(transform->parent);
        worldScale.x *= parentScale.x;
        worldScale.y *= parentScale.y;
        worldScale.z *= parentScale.z;
    }

    return worldScale;
}

void SyncObjPivotToTransform(Obj3D* obj) {
    if(obj == NULL) {
        return;
    }

    obj->pivot = GetTransformWorldPosition(&obj->transform);
}

void InputMoveObjPivot(Obj3D* obj, float delta_time) {
    
    obj->transform.position.x += 1.0 * inputMoveX * delta_time;
    obj->transform.position.y += 1.0 * inputMoveY * delta_time;
    obj->transform.position.z += 1.0 * inputMoveZ * delta_time;
    SyncObjPivotToTransform(obj);
    
}

void ApplyMatrixToObj(Obj3D* obj, Matrix4 matrix) {
    if(obj == NULL) {
        return;
    }

    obj->meshBufferIn->triangleCount = obj->meshBufferOut->triangleCount;

    for(int i = 0; i < obj->meshBufferOut->triangleCount; i++) {
        Triangle* source = &obj->meshBufferOut->triangle[i];
        Triangle* destination = &obj->meshBufferIn->triangle[i];
        *destination = *source;

        for(int j = 0; j < 3; j++) {
            destination->vertex[j] = MulMatrix4Vector3(source->vertex[j], matrix);
            destination->vertex[j].normal = TransformNormalByMatrix(source->vertex[j].normal, matrix);
        }

        destination->center.x = (
            destination->vertex[0].x +
            destination->vertex[1].x +
            destination->vertex[2].x
        ) / 3.0F;
        destination->center.y = (
            destination->vertex[0].y +
            destination->vertex[1].y +
            destination->vertex[2].y
        ) / 3.0F;
        destination->center.z = (
            destination->vertex[0].z +
            destination->vertex[1].z +
            destination->vertex[2].z
        ) / 3.0F;

        Vector3 sourceNormal;
        sourceNormal.x = source->normal.x;
        sourceNormal.y = source->normal.y;
        sourceNormal.z = source->normal.z;
        Vector3 transformedNormal = TransformNormalByMatrix(sourceNormal, matrix);

        destination->normal.x = destination->center.x + transformedNormal.x;
        destination->normal.y = destination->center.y + transformedNormal.y;
        destination->normal.z = destination->center.z + transformedNormal.z;
        destination->normal.w = 0.0F;
    }

    SwapMeshBuffers(obj);
}

void RotateObj(Obj3D* obj, float degrees, char axis) {
    
    Matrix4 rotationMatrix = {{{0}}};
    
    //temp
    //meshOut->pivot = meshIn->pivot;

    switch(axis) {
        case 'x':
            //rotation x
            rotationMatrix.m[0][0] = 1.0F;
            rotationMatrix.m[0][1] = 0.0F;
            rotationMatrix.m[0][2] = 0.0F;
            rotationMatrix.m[0][3] = 0.0F;
	        rotationMatrix.m[1][0] = 0.0F;
	        rotationMatrix.m[1][1] = cosf(degrees);
	        rotationMatrix.m[1][2] = -sinf(degrees);
	        rotationMatrix.m[1][3] = 0.0F;
	        rotationMatrix.m[2][0] = 0.0F;
	        rotationMatrix.m[2][1] = sinf(degrees);
	        rotationMatrix.m[2][2] = cosf(degrees);
	        rotationMatrix.m[2][3] = 0.0F;
            rotationMatrix.m[3][0] = 0.0F;
	        rotationMatrix.m[3][1] = 0.0F;
	        rotationMatrix.m[3][2] = 0.0F;
	        rotationMatrix.m[3][3] = 1.0F;
            break;
        case 'y':
            //rotation y
            rotationMatrix.m[0][0] = cosf(degrees);
            rotationMatrix.m[0][1] = 0.0F;
	        rotationMatrix.m[0][2] = sinf(degrees);
            rotationMatrix.m[0][3] = 0.0F;
	        rotationMatrix.m[1][0] = 0.0F;
	        rotationMatrix.m[1][1] = 1.0F;
	        rotationMatrix.m[1][2] = 0.0F;
	        rotationMatrix.m[1][3] = 0.0F;
	        rotationMatrix.m[2][0] = -sinf(degrees);
	        rotationMatrix.m[2][1] = 0.0F;
	        rotationMatrix.m[2][2] = cosf(degrees);
	        rotationMatrix.m[2][3] = 0.0F;
            rotationMatrix.m[3][0] = 0.0F;
	        rotationMatrix.m[3][1] = 0.0F;
	        rotationMatrix.m[3][2] = 0.0F;
	        rotationMatrix.m[3][3] = 1.0F;
            break;
        case 'z':
            //rotation z
            rotationMatrix.m[0][0] = cosf(degrees);
	        rotationMatrix.m[0][1] = -sinf(degrees);
	        rotationMatrix.m[0][2] = 0.0F;
	        rotationMatrix.m[0][3] = 0.0F;
	        rotationMatrix.m[1][0] = sinf(degrees);
	        rotationMatrix.m[1][1] = cosf(degrees);
	        rotationMatrix.m[1][2] = 0.0F;
	        rotationMatrix.m[1][3] = 0.0F;
	        rotationMatrix.m[2][0] = 0.0F;
	        rotationMatrix.m[2][1] = 0.0F;
	        rotationMatrix.m[2][2] = 1.0F;
	        rotationMatrix.m[2][3] = 0.0F;
	        rotationMatrix.m[3][0] = 0.0F;
	        rotationMatrix.m[3][1] = 0.0F;
	        rotationMatrix.m[3][2] = 0.0F;
	        rotationMatrix.m[3][3] = 1.0F;
            break;
        default:
            return;
    }
    
    obj->meshBufferIn->triangleCount = obj->meshBufferOut->triangleCount;

    for(int i = 0; i < obj->triangleCount; i++) {
        for(int j = 0; j < 3; j++) {
            obj->meshBufferIn->triangle[i].vertex[j] = MulMatrix4Vector3(obj->meshBufferOut->triangle[i].vertex[j], rotationMatrix);
        }
        obj->meshBufferIn->triangle[i].normal = MulMatrix4Vector3(obj->meshBufferOut->triangle[i].normal, rotationMatrix);
    }
    SwapMeshBuffers(obj);
}



Triangle ProjectTriangle(Triangle triangleIn, Matrix4 matrix) {
    Triangle triangleOut = {0};
    for(int i = 0; i < 3; i++) {
        triangleOut.vertex[i] = MulMatrix4Vector3(triangleIn.vertex[i], matrix);
    }
    triangleOut.center = MulMatrix4Vector3(triangleIn.center, matrix);
    triangleOut.normal = MulMatrix4Vector3(triangleIn.normal, matrix);
    
    return triangleOut;
}

void ProjectObjMesh(Obj3D* obj, Matrix4 matrix) {
    for(int i = 0; i < obj->triangleCount; i++) {
        obj->meshProjected->triangle[i] = ProjectTriangle(obj->meshBufferOut->triangle[i], matrix); 
    }
}

void UpdateTriangleCenter(Obj3D* obj) {
    for(int i = 0; i < obj->triangleCount; i++) {
        obj->meshBufferOut->triangle[i].center.x = (
            obj->meshBufferOut->triangle[i].vertex[0].x +
            obj->meshBufferOut->triangle[i].vertex[1].x +
            obj->meshBufferOut->triangle[i].vertex[2].x
        ) / 3;
        obj->meshBufferOut->triangle[i].center.y = (
            obj->meshBufferOut->triangle[i].vertex[0].y +
            obj->meshBufferOut->triangle[i].vertex[1].y +
            obj->meshBufferOut->triangle[i].vertex[2].y
        ) / 3;
        obj->meshBufferOut->triangle[i].center.z = (
            obj->meshBufferOut->triangle[i].vertex[0].z +
            obj->meshBufferOut->triangle[i].vertex[1].z +
            obj->meshBufferOut->triangle[i].vertex[2].z
        ) / 3;
    }
}

void BackfaceCullingMesh2D(Obj3D* obj) {
    int meshTriCount = 0;

    //backface culling
    for(int i = 0; i < obj->triangleCount; i++) {
        if(!TriangleIsInFrontOfNearPlane(obj, i)) {
            continue;
        }

        if(DotProductVec4(GetVector4Normalized(obj->meshBufferOut->triangle[i].center, vector4Null), NormalToWorldCenter(obj, i)) > 0.0F) {
            if(meshTriCount < obj->mesh2DWindowSpace->triangleCapacity) {
                obj->mesh2DWindowSpace->triangle[meshTriCount] = obj->meshProjected->triangle[i];
                meshTriCount++;
            }
        }
    }
    
    obj->mesh2DWindowSpace->triangleCount = meshTriCount;
}

void ResizeMesh2D(Obj3D* obj) {
    //translate and scale 2D coordinates
    for(int i = 0; i < obj->mesh2DWindowSpace->triangleCount; i++) {
        //translate points from (-1,1) range to (0,2) range
        obj->mesh2DWindowSpace->triangle[i].vertex[0].x += 1.0F;
        obj->mesh2DWindowSpace->triangle[i].vertex[0].y += 1.0F;
        obj->mesh2DWindowSpace->triangle[i].vertex[1].x += 1.0F;
        obj->mesh2DWindowSpace->triangle[i].vertex[1].y += 1.0F;
        obj->mesh2DWindowSpace->triangle[i].vertex[2].x += 1.0F;
        obj->mesh2DWindowSpace->triangle[i].vertex[2].y += 1.0F;
        obj->mesh2DWindowSpace->triangle[i].center.x += 1.0F;
        obj->mesh2DWindowSpace->triangle[i].center.y += 1.0F;
        obj->mesh2DWindowSpace->triangle[i].normal.x += 1.0F;
        obj->mesh2DWindowSpace->triangle[i].normal.y += 1.0F;


        //scale points based on windows size (divided by two as points range from 0 to 2)
        obj->mesh2DWindowSpace->triangle[i].vertex[0].x *= 0.5F * (float)WINDOW_WIDTH;
        obj->mesh2DWindowSpace->triangle[i].vertex[0].y *= 0.5F * (float)WINDOW_HEIGHT;
        obj->mesh2DWindowSpace->triangle[i].vertex[1].x *= 0.5F * (float)WINDOW_WIDTH;
        obj->mesh2DWindowSpace->triangle[i].vertex[1].y *= 0.5F * (float)WINDOW_HEIGHT;
        obj->mesh2DWindowSpace->triangle[i].vertex[2].x *= 0.5F * (float)WINDOW_WIDTH;
        obj->mesh2DWindowSpace->triangle[i].vertex[2].y *= 0.5F * (float)WINDOW_HEIGHT;
        obj->mesh2DWindowSpace->triangle[i].center.x *= 0.5F * (float)WINDOW_WIDTH;
        obj->mesh2DWindowSpace->triangle[i].center.y *= 0.5F * (float)WINDOW_HEIGHT;
        obj->mesh2DWindowSpace->triangle[i].normal.x *= 0.5F * (float)WINDOW_WIDTH;
        obj->mesh2DWindowSpace->triangle[i].normal.y *= 0.5F * (float)WINDOW_HEIGHT;
    }
}



void PrintMeshData(Mesh* mesh) {
    fprintf(stderr, " MeshData:\n");
    for(int i = 0; i < mesh->triangleCount;i++) {
        for(int j = 0; j < 3; j++) {
            fprintf(
                stderr, 
                "triangle[%i].vertex[%i].x = %f\n", 
                i, 
                j,
                mesh->triangle[i].vertex[j].x);
            fprintf(
                stderr, 
                "triangle[%i].vertex[%i].y = %f\n", 
                i, 
                j,
                mesh->triangle[i].vertex[j].y);
            fprintf(
                stderr, 
                "triangle[%i].vertex[%i].z = %f\n", 
                i, 
                j,
                mesh->triangle[i].vertex[j].z);                                
        }
    }
}
