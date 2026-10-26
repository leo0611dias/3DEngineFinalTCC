#include <stdio.h>
#include <SDL2/SDL.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#include <limits.h>

#include "./import_mesh.h"
#include "./constants.h"
#include "./globals.h"
#include "./abstract_data_types.h"
#include "./geometry_operations.h"

#define DEFAULT_MESH_PATH "./assets/monkey.stl"
#define LINE_BUFFER_SIZE 512
#define VERTEX_EPSILON 0.0001f
#define MESH_FORMAT_NUMERIC 0
#define MESH_FORMAT_ASCII_STL 1
#define MESH_FORMAT_BINARY_STL 2
/* Faces more than 80 degrees apart keep a hard edge (cos 80 = 0.17); cube edges are 90. */
#define SMOOTHING_ANGLE_COSINE 0.17F

typedef struct vertexNormalGroup {
    float x;
    float y;
    float z;
    int64_t cellX;
    int64_t cellY;
    int64_t cellZ;
    size_t next;
} VertexNormalGroup;

static char* SkipSpaces(char* text) {
    while(*text == ' ' || *text == '\t' || *text == '\n' || *text == '\r') {
        text++;
    }

    return text;
}

static int StartsWith(const char* text, const char* prefix) {
    return strncmp(text, prefix, strlen(prefix)) == 0;
}

static int ParseFloatLine(char* line, float* value) {
    char* end;
    char* content = SkipSpaces(line);
    *value = strtof(content, &end);
    if(end == content || !isfinite(*value)) {
        return FALSE;
    }

    end = SkipSpaces(end);
    return *end == '\0';
}

static int SameVertexPosition(Vector4 vertex, const VertexNormalGroup* group) {
    return fabsf(vertex.x - group->x) <= VERTEX_EPSILON &&
           fabsf(vertex.y - group->y) <= VERTEX_EPSILON &&
           fabsf(vertex.z - group->z) <= VERTEX_EPSILON;
}

static int64_t GetVertexCell(float coordinate) {
    double scaled = floor((double)coordinate / (double)VERTEX_EPSILON);
    if(scaled <= (double)INT64_MIN) {
        return INT64_MIN;
    }
    if(scaled >= (double)INT64_MAX) {
        return INT64_MAX;
    }
    return (int64_t)scaled;
}

static uint64_t MixHash(uint64_t value) {
    value ^= value >> 30;
    value *= UINT64_C(0xbf58476d1ce4e5b9);
    value ^= value >> 27;
    value *= UINT64_C(0x94d049bb133111eb);
    value ^= value >> 31;
    return value;
}

static size_t HashVertexCell(int64_t x, int64_t y, int64_t z, size_t capacity) {
    uint64_t hash = MixHash((uint64_t)x);
    hash ^= MixHash((uint64_t)y + UINT64_C(0x9e3779b97f4a7c15));
    hash ^= MixHash((uint64_t)z + UINT64_C(0x517cc1b727220a95));
    return (size_t)(hash & (uint64_t)(capacity - 1));
}

static size_t NextHashCapacity(size_t minimumCapacity) {
    size_t capacity = 16;
    while(capacity < minimumCapacity) {
        if(capacity > SIZE_MAX / 2) {
            return 0;
        }
        capacity *= 2;
    }
    return capacity;
}

static int OffsetCell(int64_t cell, int offset, int64_t* result) {
    if((offset < 0 && cell == INT64_MIN) || (offset > 0 && cell == INT64_MAX)) {
        return FALSE;
    }

    *result = cell + offset;
    return TRUE;
}

static size_t FindVertexNormalGroup(
    const VertexNormalGroup* groups,
    const size_t* bucketHeads,
    size_t bucketCapacity,
    Vector4 vertex,
    int64_t cellX,
    int64_t cellY,
    int64_t cellZ
) {
    for(int offsetX = -1; offsetX <= 1; offsetX++) {
        int64_t neighborX;
        if(!OffsetCell(cellX, offsetX, &neighborX)) {
            continue;
        }

        for(int offsetY = -1; offsetY <= 1; offsetY++) {
            int64_t neighborY;
            if(!OffsetCell(cellY, offsetY, &neighborY)) {
                continue;
            }

            for(int offsetZ = -1; offsetZ <= 1; offsetZ++) {
                int64_t neighborZ;
                if(!OffsetCell(cellZ, offsetZ, &neighborZ)) {
                    continue;
                }

                size_t bucket = HashVertexCell(neighborX, neighborY, neighborZ, bucketCapacity);
                size_t groupIndex = bucketHeads[bucket];
                while(groupIndex != SIZE_MAX) {
                    const VertexNormalGroup* group = &groups[groupIndex];
                    if(
                        group->cellX == neighborX &&
                        group->cellY == neighborY &&
                        group->cellZ == neighborZ &&
                        SameVertexPosition(vertex, group)
                    ) {
                        return groupIndex;
                    }
                    groupIndex = group->next;
                }
            }
        }
    }

    return SIZE_MAX;
}

static long GetFileSize(FILE* file) {
    long currentPosition = ftell(file);
    fseek(file, 0, SEEK_END);
    long fileSize = ftell(file);
    fseek(file, currentPosition, SEEK_SET);
    return fileSize;
}

static uint32_t ReadUInt32LE(FILE* file) {
    unsigned char bytes[4];
    if(fread(bytes, 1, 4, file) != 4) {
        return 0;
    }

    return ((uint32_t)bytes[0]) |
           ((uint32_t)bytes[1] << 8) |
           ((uint32_t)bytes[2] << 16) |
           ((uint32_t)bytes[3] << 24);
}

static float ReadFloatLE(FILE* file) {
    uint32_t bits = ReadUInt32LE(file);
    float value;
    memcpy(&value, &bits, sizeof(float));
    return value;
}

static int DetectMeshFormat(FILE* file, int* triangleCount) {
    char line[LINE_BUFFER_SIZE];
    int asciiTriangleCount = 0;
    int numericLineCount = 0;
    long fileSize = GetFileSize(file);

    if(fileSize >= 84) {
        unsigned char header[80];
        if(fread(header, 1, 80, file) == 80) {
            uint32_t binaryTriangleCount = ReadUInt32LE(file);
            long expectedBinarySize = 84L + ((long)binaryTriangleCount * 50L);

            if(binaryTriangleCount > 0 && binaryTriangleCount <= (uint32_t)INT_MAX && expectedBinarySize == fileSize) {
                *triangleCount = (int)binaryTriangleCount;
                rewind(file);
                return MESH_FORMAT_BINARY_STL;
            }
        }
    }

    rewind(file);

    while(fgets(line, LINE_BUFFER_SIZE, file)) {
        char* content = SkipSpaces(line);
        float value;

        if(StartsWith(content, "facet normal")) {
            asciiTriangleCount++;
        } else if(ParseFloatLine(content, &value)) {
            numericLineCount++;
        }
    }

    rewind(file);

    if(asciiTriangleCount > 0) {
        *triangleCount = asciiTriangleCount;
        return MESH_FORMAT_ASCII_STL;
    }

    *triangleCount = numericLineCount / 12;
    return MESH_FORMAT_NUMERIC;
}

static void LoadNumericMesh(FILE* file, Mesh* mesh) {
    char line[LINE_BUFFER_SIZE];
    int valueIndex = 0;

    mesh->triangleCount = 0;

    while(fgets(line, LINE_BUFFER_SIZE, file)) {
        float value;
        if(!ParseFloatLine(line, &value)) {
            continue;
        }

        int triangleIndex = valueIndex / 12;
        int fieldIndex = valueIndex % 12;

        if(triangleIndex >= mesh->triangleCapacity) {
            break;
        }

        switch(fieldIndex) {
            case 0: mesh->triangle[triangleIndex].normal.x = value; break;
            case 1: mesh->triangle[triangleIndex].normal.y = value; break;
            case 2: mesh->triangle[triangleIndex].normal.z = value; break;
            case 3: mesh->triangle[triangleIndex].vertex[0].x = value; break;
            case 4: mesh->triangle[triangleIndex].vertex[0].y = value; break;
            case 5: mesh->triangle[triangleIndex].vertex[0].z = value; break;
            case 6: mesh->triangle[triangleIndex].vertex[1].x = value; break;
            case 7: mesh->triangle[triangleIndex].vertex[1].y = value; break;
            case 8: mesh->triangle[triangleIndex].vertex[1].z = value; break;
            case 9: mesh->triangle[triangleIndex].vertex[2].x = value; break;
            case 10: mesh->triangle[triangleIndex].vertex[2].y = value; break;
            case 11:
                mesh->triangle[triangleIndex].vertex[2].z = value;
                mesh->triangleCount = triangleIndex + 1;
                break;
        }

        valueIndex++;
    }
}

static void LoadAsciiStlMesh(FILE* file, Mesh* mesh) {
    char line[LINE_BUFFER_SIZE];
    int vertexIndex = 0;

    mesh->triangleCount = 0;

    while(fgets(line, LINE_BUFFER_SIZE, file)) {
        char* content = SkipSpaces(line);

        if(StartsWith(content, "facet normal")) {
            if(mesh->triangleCount >= mesh->triangleCapacity) {
                break;
            }

            float normalX;
            float normalY;
            float normalZ;
            if(sscanf(
                content,
                "facet normal %f %f %f",
                &normalX,
                &normalY,
                &normalZ
            ) == 3) {
                mesh->triangle[mesh->triangleCount].normal.x = normalX;
                mesh->triangle[mesh->triangleCount].normal.y = normalY;
                mesh->triangle[mesh->triangleCount].normal.z = normalZ;
            }
            vertexIndex = 0;
        } else if(StartsWith(content, "vertex")) {
            if(mesh->triangleCount >= mesh->triangleCapacity || vertexIndex >= 3) {
                continue;
            }

            float vertexX;
            float vertexY;
            float vertexZ;
            if(sscanf(
                content,
                "vertex %f %f %f",
                &vertexX,
                &vertexY,
                &vertexZ
            ) != 3) {
                continue;
            }

            mesh->triangle[mesh->triangleCount].vertex[vertexIndex].x = vertexX;
            mesh->triangle[mesh->triangleCount].vertex[vertexIndex].y = vertexY;
            mesh->triangle[mesh->triangleCount].vertex[vertexIndex].z = vertexZ;

            vertexIndex++;
            if(vertexIndex == 3) {
                mesh->triangleCount++;
            }
        }
    }
}

static void LoadBinaryStlMesh(FILE* file, Mesh* mesh) {
    unsigned char attributeByteCount[2];

    mesh->triangleCount = 0;
    fseek(file, 84, SEEK_SET);

    for(int i = 0; i < mesh->triangleCapacity; i++) {
        mesh->triangle[i].normal.x = ReadFloatLE(file);
        mesh->triangle[i].normal.y = ReadFloatLE(file);
        mesh->triangle[i].normal.z = ReadFloatLE(file);

        for(int j = 0; j < 3; j++) {
            mesh->triangle[i].vertex[j].x = ReadFloatLE(file);
            mesh->triangle[i].vertex[j].y = ReadFloatLE(file);
            mesh->triangle[i].vertex[j].z = ReadFloatLE(file);
        }

        if(fread(attributeByteCount, 1, 2, file) != 2) {
            break;
        }

        mesh->triangleCount++;
    }
}

static int MeshVerticesAreFinite(const Mesh* mesh) {
    for(int i = 0; i < mesh->triangleCount; i++) {
        for(int j = 0; j < 3; j++) {
            Vector4 vertex = mesh->triangle[i].vertex[j];
            if(!isfinite(vertex.x) || !isfinite(vertex.y) || !isfinite(vertex.z)) {
                return FALSE;
            }
        }
    }

    return TRUE;
}

static Vector3 CalculateFaceNormal(const Triangle* triangle) {
    Vector3 edgeA;
    Vector3 edgeB;
    Vector3 normal;

    edgeA.x = triangle->vertex[1].x - triangle->vertex[0].x;
    edgeA.y = triangle->vertex[1].y - triangle->vertex[0].y;
    edgeA.z = triangle->vertex[1].z - triangle->vertex[0].z;
    edgeB.x = triangle->vertex[2].x - triangle->vertex[0].x;
    edgeB.y = triangle->vertex[2].y - triangle->vertex[0].y;
    edgeB.z = triangle->vertex[2].z - triangle->vertex[0].z;

    normal.x = (edgeA.y * edgeB.z) - (edgeA.z * edgeB.y);
    normal.y = (edgeA.z * edgeB.x) - (edgeA.x * edgeB.z);
    normal.z = (edgeA.x * edgeB.y) - (edgeA.y * edgeB.x);
    normal = NormalizeVector3(normal);

    if(GetVector3Length(normal) <= VERTEX_EPSILON) {
        normal.x = triangle->normal.x;
        normal.y = triangle->normal.y;
        normal.z = triangle->normal.z;
        normal = NormalizeVector3(normal);
    }

    return normal;
}

static void PrepareTriangleGeometry(Mesh* mesh) {
    for(int i = 0; i < mesh->triangleCount; i++) {
        Triangle* triangle = &mesh->triangle[i];
        Vector3 normal = CalculateFaceNormal(triangle);

        triangle->center.x = (
            triangle->vertex[0].x + triangle->vertex[1].x + triangle->vertex[2].x
        ) / 3.0F;
        triangle->center.y = (
            triangle->vertex[0].y + triangle->vertex[1].y + triangle->vertex[2].y
        ) / 3.0F;
        triangle->center.z = (
            triangle->vertex[0].z + triangle->vertex[1].z + triangle->vertex[2].z
        ) / 3.0F;
        triangle->normal.x = normal.x;
        triangle->normal.y = normal.y;
        triangle->normal.z = normal.z;
        triangle->normal.w = 0.0F;
    }
}

static void ApplyFlatVertexNormals(Mesh* mesh) {
    for(int i = 0; i < mesh->triangleCount; i++) {
        for(int j = 0; j < 3; j++) {
            mesh->triangle[i].vertex[j].normal.x = mesh->triangle[i].normal.x;
            mesh->triangle[i].vertex[j].normal.y = mesh->triangle[i].normal.y;
            mesh->triangle[i].vertex[j].normal.z = mesh->triangle[i].normal.z;
        }
    }
}

static void BuildSmoothVertexNormals(Mesh* mesh) {
    PrepareTriangleGeometry(mesh);

    size_t vertexCount = (size_t)mesh->triangleCount * 3u;
    if(vertexCount == 0 || vertexCount > SIZE_MAX / 2) {
        ApplyFlatVertexNormals(mesh);
        return;
    }

    size_t bucketCapacity = NextHashCapacity(vertexCount * 2u);
    if(bucketCapacity == 0) {
        ApplyFlatVertexNormals(mesh);
        return;
    }

    size_t* bucketHeads = malloc(bucketCapacity * sizeof(size_t));
    size_t* vertexGroups = malloc(vertexCount * sizeof(size_t));
    VertexNormalGroup* groups = calloc(vertexCount, sizeof(VertexNormalGroup));
    if(bucketHeads == NULL || vertexGroups == NULL || groups == NULL) {
        fprintf(stderr, "WARNING, spatial normal table was not allocated; using flat normals\n");
        free(bucketHeads);
        free(vertexGroups);
        free(groups);
        ApplyFlatVertexNormals(mesh);
        return;
    }

    for(size_t bucket = 0; bucket < bucketCapacity; bucket++) {
        bucketHeads[bucket] = SIZE_MAX;
    }

    size_t groupCount = 0;
    size_t vertexIndex = 0;

    for(int i = 0; i < mesh->triangleCount; i++) {
        for(int j = 0; j < 3; j++) {
            Vector4 vertex = mesh->triangle[i].vertex[j];
            int64_t cellX = GetVertexCell(vertex.x);
            int64_t cellY = GetVertexCell(vertex.y);
            int64_t cellZ = GetVertexCell(vertex.z);
            size_t groupIndex = FindVertexNormalGroup(
                groups,
                bucketHeads,
                bucketCapacity,
                vertex,
                cellX,
                cellY,
                cellZ
            );

            if(groupIndex == SIZE_MAX) {
                groupIndex = groupCount++;
                VertexNormalGroup* group = &groups[groupIndex];
                group->x = vertex.x;
                group->y = vertex.y;
                group->z = vertex.z;
                group->cellX = cellX;
                group->cellY = cellY;
                group->cellZ = cellZ;

                size_t bucket = HashVertexCell(cellX, cellY, cellZ, bucketCapacity);
                group->next = bucketHeads[bucket];
                bucketHeads[bucket] = groupIndex;
            }

            vertexGroups[vertexIndex++] = groupIndex;
        }
    }
    free(bucketHeads);
    free(groups);

    /* List the corners of every position group (counting sort by group index). */
    size_t* groupStart = calloc(groupCount + 1, sizeof(size_t));
    size_t* fillCursor = malloc(groupCount * sizeof(size_t));
    size_t* groupCorners = malloc(vertexCount * sizeof(size_t));
    if(groupStart == NULL || fillCursor == NULL || groupCorners == NULL) {
        fprintf(stderr, "WARNING, smoothing groups were not allocated; using flat normals\n");
        free(groupStart);
        free(fillCursor);
        free(groupCorners);
        free(vertexGroups);
        ApplyFlatVertexNormals(mesh);
        return;
    }

    for(size_t corner = 0; corner < vertexCount; corner++) {
        groupStart[vertexGroups[corner] + 1]++;
    }
    for(size_t group = 0; group < groupCount; group++) {
        groupStart[group + 1] += groupStart[group];
    }
    memcpy(fillCursor, groupStart, groupCount * sizeof(size_t));
    for(size_t corner = 0; corner < vertexCount; corner++) {
        groupCorners[fillCursor[vertexGroups[corner]]++] = corner;
    }
    free(fillCursor);

    /*
     * Each corner averages only the faces of its position group whose normal is within
     * the smoothing angle of its own face: curved surfaces stay smooth, cube edges stay hard.
     */
    for(size_t corner = 0; corner < vertexCount; corner++) {
        const Vector4* ownNormal = &mesh->triangle[corner / 3].normal;
        size_t group = vertexGroups[corner];
        Vector3 normalSum = {0.0F, 0.0F, 0.0F};

        for(size_t member = groupStart[group]; member < groupStart[group + 1]; member++) {
            const Vector4* otherNormal = &mesh->triangle[groupCorners[member] / 3].normal;
            float cosine =
                ownNormal->x * otherNormal->x +
                ownNormal->y * otherNormal->y +
                ownNormal->z * otherNormal->z;
            if(cosine >= SMOOTHING_ANGLE_COSINE) {
                normalSum.x += otherNormal->x;
                normalSum.y += otherNormal->y;
                normalSum.z += otherNormal->z;
            }
        }

        mesh->triangle[corner / 3].vertex[corner % 3].normal = NormalizeVector3(normalSum);
    }

    fprintf(stderr, "Spatial normal groups: %zu for %zu vertices\n", groupCount, vertexCount);
    free(groupStart);
    free(groupCorners);
    free(vertexGroups);
}

Mesh* ImportMesh(const char* filePath) {
    const char* path = (filePath != NULL && filePath[0] != '\0') ? filePath : DEFAULT_MESH_PATH;
    FILE* file = fopen(path, "rb");

    if(file == NULL) {
        fprintf(stderr, "ERROR, the file was not opened: %s\n", path);
        return NULL;
    }

    int triangleCount = 0;
    int meshFormat = DetectMeshFormat(file, &triangleCount);
    if(triangleCount <= 0) {
        fprintf(stderr, "ERROR, no triangles were found in: %s\n", path);
        fclose(file);
        return NULL;
    }

    Mesh* mesh = CreateMesh(triangleCount);
    if(mesh == NULL) {
        fprintf(stderr, "ERROR, the mesh was not allocated\n");
        fclose(file);
        return NULL;
    }

    switch(meshFormat) {
        case MESH_FORMAT_ASCII_STL:
            LoadAsciiStlMesh(file, mesh);
            break;
        case MESH_FORMAT_BINARY_STL:
            LoadBinaryStlMesh(file, mesh);
            break;
        default:
            LoadNumericMesh(file, mesh);
            break;
    }

    fclose(file);

    if(mesh->triangleCount <= 0 || !MeshVerticesAreFinite(mesh)) {
        fprintf(stderr, "ERROR, mesh contains invalid vertex coordinates: %s\n", path);
        DestroyMesh(mesh);
        return NULL;
    }

    BuildSmoothVertexNormals(mesh);

    fprintf(stderr, "Imported mesh: %s (%d triangles)\n", path, mesh->triangleCount);
    return mesh;
}
