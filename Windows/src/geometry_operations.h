#ifndef GEOMETRY_OPERATIONS_H
#define GEOMETRY_OPERATIONS_H

#include "./abstract_data_types.h"

/* Matrix and transform composition. */
Matrix4 Matrix4Identity(void);
Matrix4 Matrix4Multiply(Matrix4 left, Matrix4 right);
Matrix4 Matrix4Translation(Vector4 position);
Matrix4 Matrix4Scale(Vector4 scale);
Matrix4 Matrix4RotationX(float radians);
Matrix4 Matrix4RotationY(float radians);
Matrix4 Matrix4RotationZ(float radians);
Matrix4 GetTransformLocalMatrix(Transform* transform);
Matrix4 GetTransformWorldMatrix(Transform* transform);
Vector4 GetTransformWorldPosition(Transform* transform);
Vector4 GetTransformWorldRotation(Transform* transform);
Vector4 GetTransformWorldScale(Transform* transform);

/* Vector operations used by projection and lighting. */
Vector4 MulMatrix4Vector3(Vector4 vector, Matrix4 matrix);
float DotProductVec2(Vector4 first, Vector4 second);
float DotProductVec3(Vector4 first, Vector3 second);
float DotProductVec4(Vector4 first, Vector4 second);
float GetVector3Length(Vector3 vector);
Vector3 NormalizeVector3(Vector3 vector);
Vector4 GetVector4(Vector4 start, Vector4 end);
Vector4 GetVector4Normalized(Vector4 start, Vector4 end);
float GetVector4Length(Vector4 vector);
Vector4 NormalizeVector4(Vector4 vector);

/* Object transformation and mesh pipeline. */
void TranslateObjToPivot(Obj3D* object);
void TranslateObjToWorldCenter(Obj3D* object);
Vector4 NormalToWorldCenter(Obj3D* object, int triangleIndex);
void SyncObjPivotToTransform(Obj3D* object);
void InputMoveObjPivot(Obj3D* object, float deltaTime);
void ApplyMatrixToObj(Obj3D* object, Matrix4 matrix);
void RotateObj(Obj3D* object, float degrees, char axis);
Triangle ProjectTriangle(Triangle input, Matrix4 matrix);
void ProjectObjMesh(Obj3D* object, Matrix4 matrix);
void UpdateTriangleCenter(Obj3D* object);
void BackfaceCullingMesh2D(Obj3D* object);
void ResizeMesh2D(Obj3D* object);
void PrintMeshData(Mesh* mesh);

#endif
