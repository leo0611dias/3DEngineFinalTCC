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
Matrix4 GetNormalMatrix(Matrix4 matrix);

/* Hierarchy: one top-down pass, M_world(child) = M_world(parent) * M_local(child). */
void UpdateComponentWorldMatrices(ComponentNode* root);

/* Vector operations used by projection and lighting. */
Vector4 MulMatrix4Vector3(Vector4 vector, Matrix4 matrix);
Vector3 TransformNormal(Vector3 normal, Matrix4 normalMatrix);
float GetVector3Length(Vector3 vector);
Vector3 NormalizeVector3(Vector3 vector);

/* Per-object mesh pipeline: view transform -> visibility -> (lighting) -> projection. */
void TransformObjToView(Obj3D* object);
void CullObjTriangles(Obj3D* object);
int ClipTriangleAgainstNearPlane(const Triangle* input, float nearZ, Triangle output[2]);
void ProjectObjToWindow(Obj3D* object, Matrix4 projection);

#endif
