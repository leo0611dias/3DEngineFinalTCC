/*
 * Unit tests for the engine core (no window is opened).
 * Build and run from Windows/ or Linux/ with:  make test
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "abstract_data_types.h"
#include "constants.h"
#include "geometry_operations.h"
#include "globals.h"
#include "import_mesh.h"
#include "rasterizer.h"
#include "scene_registry.h"
#include "setup.h"

#define TEST_PI 3.14159265358979323846F
#define TEST_EPSILON 0.0001F

static int checksRun = 0;
static int checksFailed = 0;

#define CHECK(condition, message) do { \
    checksRun++; \
    if(!(condition)) { \
        checksFailed++; \
        fprintf(stderr, "FALHOU %s:%d: %s\n", __FILE__, __LINE__, message); \
    } \
} while(0)

static int NearlyEqual(float first, float second) {
    return fabsf(first - second) <= TEST_EPSILON;
}

static int MatricesEqual(Matrix4 first, Matrix4 second) {
    for(int row = 0; row < 4; row++) {
        for(int column = 0; column < 4; column++) {
            if(!NearlyEqual(first.m[row][column], second.m[row][column])) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

static Vector4 Point(float x, float y, float z) {
    Vector4 point = {0};
    point.x = x;
    point.y = y;
    point.z = z;
    point.w = 1.0F;
    return point;
}

static void TestLocalMatrixOrder(void) {
    Transform transform = CreateTransform();
    transform.position = Point(1.0F, 2.0F, 3.0F);
    transform.rotation.z = TEST_PI / 2.0F;
    transform.scale.x = 2.0F;

    /* Local = T * R * S: (1,0,0) -> scale (2,0,0) -> rotate (0,2,0) -> translate (1,4,3). */
    Vector4 result = MulMatrix4Vector3(Point(1.0F, 0.0F, 0.0F), GetTransformLocalMatrix(&transform));
    CHECK(NearlyEqual(result.x, 1.0F) && NearlyEqual(result.y, 4.0F) && NearlyEqual(result.z, 3.0F),
        "matriz local deve aplicar escala, depois rotacao, depois translacao");
}

static ComponentNode* CreateTestNode(const char* name, float x, float rotationZ) {
    ComponentNode* node = CreateComponentNode(NULL);
    SetComponentName(node, name);
    node->transform.position.x = x;
    node->transform.rotation.z = rotationZ;
    return node;
}

static void TestTopDownWorldMatrices(void) {
    ComponentNode* root = CreateTestNode("root", 0.5F, 0.3F);
    ComponentNode* arm = CreateTestNode("arm", 1.0F, -0.7F);
    ComponentNode* forearm = CreateTestNode("forearm", 0.8F, 1.1F);
    ComponentNode* hand = CreateTestNode("hand", 0.4F, 0.2F);
    root->transform.rotation.x = 0.4F;
    arm->transform.scale.y = 1.5F;
    forearm->transform.rotation.y = -0.6F;
    AddComponentChild(root, arm);
    AddComponentChild(arm, forearm);
    AddComponentChild(forearm, hand);

    Mesh* mesh = CreateMesh(1);
    hand->obj = CreateObj3D(mesh);

    UpdateComponentWorldMatrices(root);

    Matrix4 expected = Matrix4Multiply(
        Matrix4Multiply(GetTransformLocalMatrix(&root->transform), GetTransformLocalMatrix(&arm->transform)),
        Matrix4Multiply(GetTransformLocalMatrix(&forearm->transform), GetTransformLocalMatrix(&hand->transform))
    );
    CHECK(MatricesEqual(hand->transform.worldMatrix, expected),
        "M_world(mao) deve ser M_raiz * M_braco * M_antebraco * M_mao");
    CHECK(MatricesEqual(hand->obj->worldMatrix, expected),
        "o objeto da malha deve receber a matriz mundial do no");

    /* Rotating the parent moves the child: parent at origin rotated 90 degrees, child at x = 1. */
    ComponentNode* pivot = CreateTestNode("pivot", 0.0F, TEST_PI / 2.0F);
    ComponentNode* satellite = CreateTestNode("satellite", 1.0F, 0.0F);
    AddComponentChild(pivot, satellite);
    UpdateComponentWorldMatrices(pivot);
    Vector4 position = GetComponentWorldPosition(satellite);
    CHECK(NearlyEqual(position.x, 0.0F) && NearlyEqual(position.y, 1.0F),
        "o filho deve herdar a rotacao do pai");

    DestroyComponentTree(root, TRUE);
    DestroyComponentTree(pivot, TRUE);
}

static void TestTreeOperations(void) {
    ComponentNode* root = CreateTestNode("root", 0.0F, 0.0F);
    ComponentNode* first = CreateTestNode("first", 0.0F, 0.0F);
    ComponentNode* second = CreateTestNode("second", 0.0F, 0.0F);
    ComponentNode* third = CreateTestNode("third", 0.0F, 0.0F);
    ComponentNode* grandchild = CreateTestNode("grandchild", 0.0F, 0.0F);

    CHECK(AddComponentChild(root, first) && AddComponentChild(root, second) && AddComponentChild(root, third),
        "filhos validos devem ser aceitos");
    CHECK(root->firstChild == first && first->nextSibling == second && second->nextSibling == third,
        "irmaos devem manter a ordem de criacao");
    CHECK(AddComponentChild(second, grandchild), "neto valido deve ser aceito");
    CHECK(!AddComponentChild(grandchild, root), "ligacao que cria ciclo deve ser recusada");
    CHECK(!AddComponentChild(second, second), "no nao pode ser pai de si mesmo");
    CHECK(CountComponentNodes(root) == 5 && GetComponentTreeDepth(root) == 3, "contagem e profundidade");
    CHECK(FindComponentByName(root, "grandchild") == grandchild, "busca por nome");

    CHECK(RemoveComponentSubtree(second, TRUE), "remover subarvore");
    CHECK(CountComponentNodes(root) == 3 && first->nextSibling == third, "subarvore removida e lista religada");
    CHECK(!RemoveComponentSubtree(root, TRUE), "a raiz nao pode ser removida");

    DestroyComponentTree(root, TRUE);
}

static void TestNormalMatrix(void) {
    /* Plane with normal (1,1,0) stretched 2x in X: the normal must stay perpendicular to the plane. */
    Vector4 scale = Point(2.0F, 1.0F, 1.0F);
    Matrix4 normalMatrix = GetNormalMatrix(Matrix4Scale(scale));
    Vector3 normal = TransformNormal((Vector3){0.70710678F, 0.70710678F, 0.0F}, normalMatrix);
    Vector3 stretchedTangent = {2.0F, -1.0F, 0.0F};
    float dot = normal.x * stretchedTangent.x + normal.y * stretchedTangent.y + normal.z * stretchedTangent.z;
    CHECK(NearlyEqual(dot, 0.0F), "normal transformada pela inversa-transposta continua perpendicular");
    CHECK(NearlyEqual(GetVector3Length(normal), 1.0F), "normal transformada deve ser unitaria");
}

static Triangle TriangleFromPoints(Vector4 first, Vector4 second, Vector4 third) {
    Triangle triangle;
    memset(&triangle, 0, sizeof(triangle));
    triangle.vertex[0] = first;
    triangle.vertex[1] = second;
    triangle.vertex[2] = third;
    return triangle;
}

static void TestNearPlaneClipping(void) {
    const float nearZ = 0.1F;
    Triangle clipped[2];

    Vector4 behind = Point(0.0F, 0.0F, -1.0F);
    Vector4 front = Point(1.0F, 0.0F, 1.0F);
    Vector4 frontTop = Point(0.0F, 1.0F, 1.0F);
    behind.uv.x = 0.0F;
    front.uv.x = 1.0F;

    Triangle oneBehind = TriangleFromPoints(behind, front, frontTop);
    int count = ClipTriangleAgainstNearPlane(&oneBehind, nearZ, clipped);
    CHECK(count == 2, "um vertice atras do plano near gera dois triangulos");
    int allInFront = TRUE;
    for(int t = 0; t < count; t++) {
        for(int v = 0; v < 3; v++) {
            allInFront = allInFront && clipped[t].vertex[v].z >= nearZ - TEST_EPSILON;
        }
    }
    CHECK(allInFront, "todos os vertices recortados ficam na frente do plano near");
    /* Edge behind -> front crosses z = 0.1 at t = 0.55: the new vertex starts the clipped polygon. */
    CHECK(NearlyEqual(clipped[0].vertex[0].z, nearZ) && NearlyEqual(clipped[0].vertex[0].uv.x, 0.55F),
        "atributos (uv) devem ser interpolados no ponto de corte");

    Triangle twoBehind = TriangleFromPoints(behind, Point(1.0F, 0.0F, -2.0F), frontTop);
    CHECK(ClipTriangleAgainstNearPlane(&twoBehind, nearZ, clipped) == 1, "dois vertices atras geram um triangulo");

    Triangle inFront = TriangleFromPoints(Point(0.0F, 0.0F, 2.0F), front, frontTop);
    CHECK(ClipTriangleAgainstNearPlane(&inFront, nearZ, clipped) == 1, "triangulo inteiro na frente nao muda");

    Triangle allBehind = TriangleFromPoints(behind, Point(1.0F, 0.0F, -2.0F), Point(0.0F, 1.0F, -3.0F));
    CHECK(ClipTriangleAgainstNearPlane(&allBehind, nearZ, clipped) == 0, "triangulo inteiro atras e descartado");
}

#define RASTER_WIDTH 96
#define RASTER_HEIGHT 96

static Vector4 ScreenVertex(float x, float y) {
    Vector4 vertex = Point(x, y, 0.5F);
    vertex.diffuseLight = (Vector3){1.0F, 1.0F, 1.0F};
    return vertex;
}

static void RasterizeAlone(const Triangle* triangle, uint32_t* color) {
    static float depth[RASTER_WIDTH * RASTER_HEIGHT];
    Material material = {0};
    material.color = (Vector3){1.0F, 1.0F, 1.0F};

    for(int index = 0; index < RASTER_WIDTH * RASTER_HEIGHT; index++) {
        color[index] = 0;
        depth[index] = 1000000.0F;
    }
    FrameTarget target = {color, depth, RASTER_WIDTH, RASTER_HEIGHT};
    RasterizeTriangle(triangle, &material, &target);
}

static float EdgeSign(Vector4 a, Vector4 b, float px, float py) {
    return (px - a.x) * (b.y - a.y) - (py - a.y) * (b.x - a.x);
}

/* Two triangles sharing an edge must cover every pixel of the quad exactly once. */
static void CheckQuadWatertight(Vector4 a, Vector4 b, Vector4 c, Vector4 d, const char* label) {
    static uint32_t first[RASTER_WIDTH * RASTER_HEIGHT];
    static uint32_t second[RASTER_WIDTH * RASTER_HEIGHT];
    Triangle triangleA = TriangleFromPoints(a, b, c);
    Triangle triangleB = TriangleFromPoints(a, c, d);
    RasterizeAlone(&triangleA, first);
    RasterizeAlone(&triangleB, second);

    int overlaps = 0;
    int holes = 0;
    for(int y = 0; y < RASTER_HEIGHT; y++) {
        for(int x = 0; x < RASTER_WIDTH; x++) {
            int index = y * RASTER_WIDTH + x;
            int coveredA = first[index] != 0;
            int coveredB = second[index] != 0;
            float px = (float)x + 0.5F;
            float py = (float)y + 0.5F;
            float s0 = EdgeSign(a, b, px, py);
            float s1 = EdgeSign(b, c, px, py);
            float s2 = EdgeSign(c, d, px, py);
            float s3 = EdgeSign(d, a, px, py);
            int strictlyInside = (s0 > 0 && s1 > 0 && s2 > 0 && s3 > 0) || (s0 < 0 && s1 < 0 && s2 < 0 && s3 < 0);

            if(coveredA && coveredB) overlaps++;
            if(strictlyInside && !coveredA && !coveredB) holes++;
        }
    }

    char message[128];
    snprintf(message, sizeof(message), "%s: %d furos na aresta compartilhada", label, holes);
    CHECK(holes == 0, message);
    snprintf(message, sizeof(message), "%s: %d pixels desenhados duas vezes", label, overlaps);
    CHECK(overlaps == 0, message);
}

static void TestRasterizerWatertight(void) {
    renderMode = RENDER_MODE_SHADED;
    useFlatShading = FALSE;

    /* Diagonal through pixel centres: the case that produced holes on the cube face. */
    CheckQuadWatertight(ScreenVertex(10, 10), ScreenVertex(50, 10), ScreenVertex(50, 50), ScreenVertex(10, 50), "quadrado alinhado");
    CheckQuadWatertight(ScreenVertex(10.3F, 12.7F), ScreenVertex(60.1F, 15.2F), ScreenVertex(55.8F, 70.4F), ScreenVertex(8.9F, 58.6F), "quadrilatero irregular");
    CheckQuadWatertight(ScreenVertex(48, 4), ScreenVertex(90, 48), ScreenVertex(48, 90), ScreenVertex(4, 48), "losango");
}

static const char* CUBE_PATH_ASCII = "test_cube_ascii.stl";
static const char* CUBE_PATH_BINARY = "test_cube_binary.stl";

static const float CUBE_TRIANGLES[12][9] = {
    {0,0,0, 0,1,0, 1,1,0}, {0,0,0, 1,1,0, 1,0,0},
    {0,0,1, 1,0,1, 1,1,1}, {0,0,1, 1,1,1, 0,1,1},
    {0,0,0, 0,0,1, 0,1,1}, {0,0,0, 0,1,1, 0,1,0},
    {1,0,0, 1,1,0, 1,1,1}, {1,0,0, 1,1,1, 1,0,1},
    {0,0,0, 1,0,0, 1,0,1}, {0,0,0, 1,0,1, 0,0,1},
    {0,1,0, 0,1,1, 1,1,1}, {0,1,0, 1,1,1, 1,1,0}
};

static void WriteAsciiCube(void) {
    FILE* file = fopen(CUBE_PATH_ASCII, "w");
    fprintf(file, "solid cube\n");
    for(int t = 0; t < 12; t++) {
        fprintf(file, "facet normal 0 0 0\n outer loop\n");
        for(int v = 0; v < 3; v++) {
            fprintf(file, "  vertex %g %g %g\n",
                (double)CUBE_TRIANGLES[t][v * 3], (double)CUBE_TRIANGLES[t][v * 3 + 1], (double)CUBE_TRIANGLES[t][v * 3 + 2]);
        }
        fprintf(file, " endloop\nendfacet\n");
    }
    fprintf(file, "endsolid cube\n");
    fclose(file);
}

static void WriteBinaryCube(void) {
    FILE* file = fopen(CUBE_PATH_BINARY, "wb");
    unsigned char header[80] = {0};
    uint32_t count = 12;
    unsigned char countBytes[4] = {(unsigned char)count, 0, 0, 0};
    unsigned char attribute[2] = {0, 0};
    fwrite(header, 1, sizeof(header), file);
    fwrite(countBytes, 1, sizeof(countBytes), file);
    for(int t = 0; t < 12; t++) {
        float values[12] = {0};
        memcpy(values + 3, CUBE_TRIANGLES[t], sizeof(CUBE_TRIANGLES[t]));
        for(int index = 0; index < 12; index++) {
            unsigned char bytes[4];
            uint32_t bits;
            memcpy(&bits, &values[index], sizeof(bits));
            for(int b = 0; b < 4; b++) bytes[b] = (unsigned char)(bits >> (8 * b));
            fwrite(bytes, 1, sizeof(bytes), file);
        }
        fwrite(attribute, 1, sizeof(attribute), file);
    }
    fclose(file);
}

static int VertexNormalsAreFlat(const Mesh* mesh) {
    for(int t = 0; t < mesh->triangleCount; t++) {
        for(int v = 0; v < 3; v++) {
            const Vector3* normal = &mesh->triangle[t].vertex[v].normal;
            if(
                !NearlyEqual(normal->x, mesh->triangle[t].normal.x) ||
                !NearlyEqual(normal->y, mesh->triangle[t].normal.y) ||
                !NearlyEqual(normal->z, mesh->triangle[t].normal.z)
            ) {
                return FALSE;
            }
        }
    }
    return TRUE;
}

static void TestStlImport(void) {
    WriteAsciiCube();
    WriteBinaryCube();

    Mesh* ascii = ImportMesh(CUBE_PATH_ASCII);
    CHECK(ascii != NULL && ascii->triangleCount == 12, "STL ASCII do cubo deve ter 12 triangulos");
    CHECK(ascii != NULL && VertexNormalsAreFlat(ascii), "arestas de 90 graus do cubo devem continuar vivas");

    Mesh* binary = ImportMesh(CUBE_PATH_BINARY);
    CHECK(binary != NULL && binary->triangleCount == 12, "STL binario do cubo deve ter 12 triangulos");
    CHECK(binary != NULL && VertexNormalsAreFlat(binary), "STL binario tambem preserva as arestas vivas");

    CHECK(ImportMesh("arquivo_que_nao_existe.stl") == NULL, "arquivo ausente retorna NULL em vez de encerrar o programa");

    DestroyMesh(ascii);
    DestroyMesh(binary);
    remove(CUBE_PATH_ASCII);
    remove(CUBE_PATH_BINARY);

    Mesh* sphere = ImportMesh("./assets/sphereIco.stl");
    if(sphere != NULL) {
        CHECK(!VertexNormalsAreFlat(sphere), "superficie curva (esfera) deve receber normais suaves");
        DestroyMesh(sphere);
    }
}

typedef struct animationProbe {
    SceneAnimator animate;
    float time;
    int animatedCount;
    int staticAnimatedCount;
    Vector4 rotations[64];
    Vector4 positions[64];
    int index;
} AnimationProbe;

static void PoseNode(ComponentNode* node, void* userData) {
    AnimationProbe* probe = (AnimationProbe*)userData;
    ResetComponentToBindPose(node);
    probe->animate(node, probe->time);
}

static void RecordNode(ComponentNode* node, void* userData) {
    AnimationProbe* probe = (AnimationProbe*)userData;
    if(node->animationRole == COMPONENT_ROLE_NONE || probe->index >= 64) {
        return;
    }
    probe->rotations[probe->index] = node->transform.rotation;
    probe->positions[probe->index] = node->transform.position;
    probe->index++;
}

static void CompareNode(ComponentNode* node, void* userData) {
    AnimationProbe* probe = (AnimationProbe*)userData;
    if(node->animationRole == COMPONENT_ROLE_NONE || probe->index >= 64) {
        return;
    }
    Vector4 before = probe->rotations[probe->index];
    Vector4 beforePosition = probe->positions[probe->index];
    Vector4 now = node->transform.rotation;
    int moved =
        !NearlyEqual(before.x, now.x) || !NearlyEqual(before.y, now.y) || !NearlyEqual(before.z, now.z) ||
        !NearlyEqual(beforePosition.y, node->transform.position.y);
    probe->animatedCount++;
    if(!moved) {
        probe->staticAnimatedCount++;
    }
    probe->index++;
}

static void TestAnimatedDemos(void) {
    static const struct {
        SceneDemoMode mode;
        int animatedJoints;
    } expected[] = {
        {SCENE_DEMO_HUMANOID, 14},
        {SCENE_DEMO_ARM, 6},
        {SCENE_DEMO_EXCAVATOR, 4},
        {SCENE_DEMO_TURBINE, 2},
        {SCENE_DEMO_PLANETARY, 7},
        {SCENE_DEMO_FERRIS_WHEEL, 9},
        {SCENE_DEMO_ROBOT_HAND, 16}
    };

    for(size_t index = 0; index < sizeof(expected) / sizeof(expected[0]); index++) {
        const SceneDescriptor* descriptor = FindSceneDescriptorByMode(expected[index].mode);
        CHECK(descriptor != NULL && descriptor->build != NULL && descriptor->animate != NULL, "demo registrada");
        if(descriptor == NULL || descriptor->build == NULL || descriptor->animate == NULL) {
            continue;
        }

        ComponentNode* root = descriptor->build();
        AnimationProbe probe;
        memset(&probe, 0, sizeof(probe));
        probe.animate = descriptor->animate;

        probe.time = 0.37F;
        TraverseComponentTree(root, PoseNode, &probe);
        TraverseComponentTree(root, RecordNode, &probe);
        probe.time = 1.13F;
        probe.index = 0;
        TraverseComponentTree(root, PoseNode, &probe);
        TraverseComponentTree(root, CompareNode, &probe);

        char message[128];
        snprintf(message, sizeof(message), "%s: %d juntas animadas (esperado %d)",
            descriptor->displayName, probe.animatedCount, expected[index].animatedJoints);
        CHECK(probe.animatedCount == expected[index].animatedJoints, message);
        snprintf(message, sizeof(message), "%s: %d juntas animadas nao se moveram",
            descriptor->displayName, probe.staticAnimatedCount);
        CHECK(probe.staticAnimatedCount == 0, message);

        DestroyComponentTree(root, TRUE);
    }
}

static void TestSceneSwitching(void) {
    static const struct {
        SceneDemoMode mode;
        int nodesWithLight;
    } scenes[] = {
        {SCENE_DEMO_HUMANOID, 16},
        {SCENE_DEMO_ARM, 8},
        {SCENE_DEMO_EXCAVATOR, 11},
        {SCENE_DEMO_TURBINE, 9},
        {SCENE_DEMO_PLANETARY, 12},
        {SCENE_DEMO_FERRIS_WHEEL, 34},
        {SCENE_DEMO_ROBOT_HAND, 19},
        {SCENE_DEMO_EDITOR, 2}
    };

    my_scene_root = NULL;
    for(size_t index = 0; index < sizeof(scenes) / sizeof(scenes[0]); index++) {
        char message[128];
        snprintf(message, sizeof(message), "troca para a cena %d deve montar %d nos (com a luz)",
            (int)scenes[index].mode, scenes[index].nodesWithLight);
        CHECK(ReplaceScene(scenes[index].mode) && sceneDemoMode == scenes[index].mode &&
              CountComponentNodes(my_scene_root) == scenes[index].nodesWithLight, message);
    }

    ComponentNode* current = my_scene_root;
    CHECK(!ReplaceScene(SCENE_DEMO_MESH) && my_scene_root == current,
        "cena de malha STL nao e trocada em tempo de execucao e a cena atual continua valida");

    DestroyComponentTree(my_scene_root, TRUE);
    my_scene_root = NULL;
}

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    vector4Null = (Vector4){0};

    TestLocalMatrixOrder();
    TestTopDownWorldMatrices();
    TestTreeOperations();
    TestNormalMatrix();
    TestNearPlaneClipping();
    TestRasterizerWatertight();
    TestStlImport();
    TestAnimatedDemos();
    TestSceneSwitching();

    printf("%d verificacoes, %d falhas\n", checksRun, checksFailed);
    return checksFailed == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
