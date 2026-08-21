#ifndef SHAPE_FACTORY_H
#define SHAPE_FACTORY_H

#include "./abstract_data_types.h"

ComponentNode* CreateShapeNode(ShapeType type, const char* name);
Mesh* CreateShapeMesh(ShapeType type);
void GenerateBoxUVs(Mesh* mesh);
const char* GetShapeTypeName(ShapeType type);

#endif
