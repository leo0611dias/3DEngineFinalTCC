#include <math.h>
#include <stdio.h>
#include <string.h>

#include <SDL2/SDL.h>

#include "./abstract_data_types.h"
#include "./constants.h"
#include "./globals.h"
#include "./hierarchy_editor.h"
#include "./scene_editing.h"
#include "./scene_lighting.h"
#include "./shape_factory.h"
#include "./texture_assets.h"
#include "./ui_text.h"

#define EDITOR_WIDTH 500
#define EDITOR_HEIGHT 832
#define SCENE_BAR_TOP 58
#define SCENE_BUTTON_HEIGHT 26
#define SCENE_BUTTONS_PER_ROW 4
#define CREATE_SHAPE_TOP 122
#define CREATE_LIGHT_TOP 158
#define TREE_TOP 196
#define TREE_HEIGHT 236
#define TREE_ROW_HEIGHT 24
#define TREE_INDENT 18
#define MAX_TREE_ROWS 512
#define INSPECTOR_TOP 442
#define MODE_BUTTON_TOP 490
#define AXIS_ROW_TOP 528
#define AXIS_ROW_SPACING 38
#define COMPONENT_PANEL_TOP 648
#define BOTTOM_BUTTON_TOP 790
#define EDITOR_MOVE_STEP 0.10F
#define EDITOR_ROTATION_STEP (PI / 36.0F)
#define EDITOR_SCALE_STEP 0.05F
#define PI 3.14159265358979323846F

typedef enum editorTransformMode {
    EDITOR_MODE_MOVE = 0,
    EDITOR_MODE_ROTATE,
    EDITOR_MODE_SCALE,
    EDITOR_MODE_COUNT
} EditorTransformMode;

typedef struct editorTreeRow {
    ComponentNode* node;
    int depth;
    SDL_Rect bounds;
} EditorTreeRow;

typedef struct hierarchyEditorState {
    SDL_Window* window;
    SDL_Window* mainWindow;
    SDL_Renderer* renderer;
    Uint32 windowId;
    int positioned;
    ComponentNode* root;
    ComponentNode* selected;
    EditorTransformMode mode;
    int animationPaused;
    int visible;
    int treeScroll;
    int maxTreeScroll;
    int mouseX;
    int mouseY;
    int assetIndex;
    const char* demoName;
    EditorTreeRow rows[MAX_TREE_ROWS];
    int rowCount;
} HierarchyEditorState;

static HierarchyEditorState editor = {0};

static SDL_Color Color(Uint8 r, Uint8 g, Uint8 b, Uint8 a) {
    SDL_Color color = {r, g, b, a};
    return color;
}

static void SetDrawColor(SDL_Color color) {
    SDL_SetRenderDrawColor(editor.renderer, color.r, color.g, color.b, color.a);
}

static void FillRectangle(SDL_Rect rectangle, SDL_Color color) {
    SetDrawColor(color);
    SDL_RenderFillRect(editor.renderer, &rectangle);
}

static void DrawRectangle(SDL_Rect rectangle, SDL_Color color) {
    SetDrawColor(color);
    SDL_RenderDrawRect(editor.renderer, &rectangle);
}

static int PointInside(int x, int y, SDL_Rect rectangle) {
    return x >= rectangle.x && x < rectangle.x + rectangle.w &&
        y >= rectangle.y && y < rectangle.y + rectangle.h;
}

static void AddTreeRows(ComponentNode* node, int depth) {
    if(node == NULL || editor.rowCount >= MAX_TREE_ROWS) {
        return;
    }

    EditorTreeRow* row = &editor.rows[editor.rowCount];
    row->node = node;
    row->depth = depth;
    row->bounds.x = 8;
    row->bounds.y = TREE_TOP + editor.rowCount * TREE_ROW_HEIGHT - editor.treeScroll;
    row->bounds.w = EDITOR_WIDTH - 16;
    row->bounds.h = TREE_ROW_HEIGHT;
    editor.rowCount++;

    ComponentNode* child = node->firstChild;
    while(child != NULL) {
        AddTreeRows(child, depth + 1);
        child = child->nextSibling;
    }
}

static void RebuildTreeRows(void) {
    editor.rowCount = 0;
    AddTreeRows(editor.root, 0);

    int contentHeight = editor.rowCount * TREE_ROW_HEIGHT;
    editor.maxTreeScroll = contentHeight > TREE_HEIGHT ? contentHeight - TREE_HEIGHT : 0;
    if(editor.treeScroll < 0) {
        editor.treeScroll = 0;
    }
    if(editor.treeScroll > editor.maxTreeScroll) {
        editor.treeScroll = editor.maxTreeScroll;
    }

    for(int index = 0; index < editor.rowCount; index++) {
        editor.rows[index].bounds.y = TREE_TOP + index * TREE_ROW_HEIGHT - editor.treeScroll;
    }
}

static SDL_Rect ModeButtonRectangle(int mode) {
    SDL_Rect rectangle = {12 + mode * 160, MODE_BUTTON_TOP, 152, 30};
    return rectangle;
}

static SDL_Rect AxisMinusRectangle(int axis) {
    SDL_Rect rectangle = {52, AXIS_ROW_TOP + axis * AXIS_ROW_SPACING, 44, 32};
    return rectangle;
}

static SDL_Rect AxisValueRectangle(int axis) {
    SDL_Rect rectangle = {108, AXIS_ROW_TOP + axis * AXIS_ROW_SPACING, 278, 32};
    return rectangle;
}

static SDL_Rect AxisPlusRectangle(int axis) {
    SDL_Rect rectangle = {398, AXIS_ROW_TOP + axis * AXIS_ROW_SPACING, 44, 32};
    return rectangle;
}

static SDL_Rect ResetButtonRectangle(void) {
    SDL_Rect rectangle = {12, BOTTOM_BUTTON_TOP, 130, 32};
    return rectangle;
}

static SDL_Rect AnimationButtonRectangle(void) {
    SDL_Rect rectangle = {154, BOTTOM_BUTTON_TOP, EDITOR_WIDTH - 166, 32};
    return rectangle;
}

static SDL_Rect ShapeButtonRectangle(int index) {
    SDL_Rect rectangle = {12 + index * 118, CREATE_SHAPE_TOP, 112, 30};
    return rectangle;
}

static SDL_Rect DirectionalLightButtonRectangle(void) {
    SDL_Rect rectangle = {12, CREATE_LIGHT_TOP, 160, 30};
    return rectangle;
}

static SDL_Rect PointLightButtonRectangle(void) {
    SDL_Rect rectangle = {178, CREATE_LIGHT_TOP, 160, 30};
    return rectangle;
}

static SDL_Rect DeleteNodeButtonRectangle(void) {
    SDL_Rect rectangle = {344, CREATE_LIGHT_TOP, 144, 30};
    return rectangle;
}

static SDL_Rect AssetPreviousButtonRectangle(void) {
    SDL_Rect rectangle = {12, COMPONENT_PANEL_TOP + 24, 40, 30};
    return rectangle;
}

static SDL_Rect AssetNameRectangle(void) {
    SDL_Rect rectangle = {58, COMPONENT_PANEL_TOP + 24, 330, 30};
    return rectangle;
}

static SDL_Rect AssetNextButtonRectangle(void) {
    SDL_Rect rectangle = {394, COMPONENT_PANEL_TOP + 24, 40, 30};
    return rectangle;
}

static SDL_Rect ApplyTextureButtonRectangle(void) {
    SDL_Rect rectangle = {12, COMPONENT_PANEL_TOP + 62, 230, 30};
    return rectangle;
}

static SDL_Rect ClearTextureButtonRectangle(void) {
    SDL_Rect rectangle = {254, COMPONENT_PANEL_TOP + 62, 234, 30};
    return rectangle;
}

static SDL_Rect LightMinusRectangle(int row) {
    SDL_Rect rectangle = {112, COMPONENT_PANEL_TOP + 22 + row * 36, 44, 30};
    return rectangle;
}

static SDL_Rect LightValueRectangle(int row) {
    SDL_Rect rectangle = {168, COMPONENT_PANEL_TOP + 22 + row * 36, 200, 30};
    return rectangle;
}

static SDL_Rect LightPlusRectangle(int row) {
    SDL_Rect rectangle = {380, COMPONENT_PANEL_TOP + 22 + row * 36, 44, 30};
    return rectangle;
}

static SDL_Rect LightEnabledRectangle(void) {
    SDL_Rect rectangle = {12, COMPONENT_PANEL_TOP + 96, 230, 30};
    return rectangle;
}

static SDL_Rect LightColorRectangle(void) {
    SDL_Rect rectangle = {254, COMPONENT_PANEL_TOP + 96, 234, 30};
    return rectangle;
}

static void DrawCenteredText(
    SDL_Rect rectangle,
    const char* text,
    int scale,
    SDL_Color color
) {
    int width = UIMeasureText(text, scale);
    int height = 7 * scale;
    int x = rectangle.x + (rectangle.w - width) / 2;
    int y = rectangle.y + (rectangle.h - height) / 2;
    UIDrawText(editor.renderer, x, y, text, scale, color);
}

static void DrawButton(SDL_Rect rectangle, const char* label, int active) {
    int hovered = PointInside(editor.mouseX, editor.mouseY, rectangle);
    SDL_Color background = Color(44, 48, 54, 255);
    SDL_Color border = Color(78, 84, 92, 255);
    SDL_Color text = Color(218, 221, 225, 255);

    if(hovered) {
        background = Color(57, 63, 70, 255);
    }
    if(active) {
        background = Color(31, 105, 119, 255);
        border = Color(74, 192, 207, 255);
        text = Color(246, 250, 251, 255);
    }

    FillRectangle(rectangle, background);
    DrawRectangle(rectangle, border);
    DrawCenteredText(rectangle, label, 2, text);
}

static SDL_Color AxisColor(int axis) {
    if(axis == 0) {
        return Color(225, 76, 80, 255);
    }
    if(axis == 1) {
        return Color(82, 190, 109, 255);
    }
    return Color(78, 135, 224, 255);
}

static float VectorAxis(Vector4 vector, int axis) {
    if(axis == 0) {
        return vector.x;
    }
    if(axis == 1) {
        return vector.y;
    }
    return vector.z;
}

static void FormatAxisValue(char* buffer, size_t size, int axis) {
    if(editor.selected == NULL) {
        snprintf(buffer, size, "0.00");
        return;
    }

    float value;
    if(editor.mode == EDITOR_MODE_MOVE) {
        value = VectorAxis(editor.selected->manualPositionOffset, axis);
        snprintf(buffer, size, "%+.2f", (double)value);
    } else if(editor.mode == EDITOR_MODE_ROTATE) {
        value = VectorAxis(editor.selected->manualRotationOffset, axis) * 180.0F / PI;
        snprintf(buffer, size, "%+.1f DEG", (double)value);
    } else {
        value = VectorAxis(editor.selected->manualScaleMultiplier, axis);
        snprintf(buffer, size, "%.2f", (double)value);
    }
}

static void DrawHeader(void) {
    SDL_Rect header = {0, 0, EDITOR_WIDTH, 50};
    SDL_Rect accent = {0, 0, 5, 50};
    FillRectangle(header, Color(38, 41, 46, 255));
    FillRectangle(accent, Color(215, 54, 70, 255));
    UIDrawText(
        editor.renderer,
        16,
        12,
        "SCENE EDITOR",
        2,
        Color(241, 243, 245, 255)
    );

    char subtitle[96];
    snprintf(
        subtitle,
        sizeof(subtitle),
        "%s   %s   F2-F9 CENAS",
        editor.demoName != NULL ? editor.demoName : "EDITOR",
        (SDL_GetModState() & KMOD_SHIFT) != 0 ? "WASD SELECTED" : "WASD ROOT"
    );
    UIDrawText(
        editor.renderer,
        16,
        36,
        subtitle,
        1,
        Color(74, 192, 207, 255)
    );

    char nodeCount[40];
    snprintf(
        nodeCount,
        sizeof(nodeCount),
        "NODES %d  LIGHTS %d",
        CountComponentNodes(editor.root),
        CountComponentLights(editor.root)
    );
    int countWidth = UIMeasureText(nodeCount, 1);
    UIDrawText(
        editor.renderer,
        EDITOR_WIDTH - countWidth - 14,
        22,
        nodeCount,
        1,
        Color(153, 160, 168, 255)
    );
}

/* Scenes reachable from the editor without restarting the program (same order as F2-F9). */
static const struct {
    SceneDemoMode mode;
    const char* label;
} SCENE_BUTTONS[] = {
    {SCENE_DEMO_HUMANOID, "HUMANOID"},
    {SCENE_DEMO_ARM, "ARM"},
    {SCENE_DEMO_EXCAVATOR, "EXCAVATOR"},
    {SCENE_DEMO_TURBINE, "TURBINE"},
    {SCENE_DEMO_PLANETARY, "PLANETS"},
    {SCENE_DEMO_FERRIS_WHEEL, "FERRIS"},
    {SCENE_DEMO_ROBOT_HAND, "HAND"},
    {SCENE_DEMO_EDITOR, "EDITOR"}
};

#define SCENE_BUTTON_COUNT ((int)(sizeof(SCENE_BUTTONS) / sizeof(SCENE_BUTTONS[0])))

static SDL_Rect SceneButtonRectangle(int index) {
    int column = index % SCENE_BUTTONS_PER_ROW;
    int row = index / SCENE_BUTTONS_PER_ROW;
    SDL_Rect rectangle = {
        12 + column * 120,
        SCENE_BAR_TOP + row * (SCENE_BUTTON_HEIGHT + 4),
        116,
        SCENE_BUTTON_HEIGHT
    };
    return rectangle;
}

static void DrawSceneBar(void) {
    for(int index = 0; index < SCENE_BUTTON_COUNT; index++) {
        DrawButton(SceneButtonRectangle(index), SCENE_BUTTONS[index].label, SCENE_BUTTONS[index].mode == sceneDemoMode);
    }
}

static void DrawCreationToolbar(void) {
    static const char* shapeLabels[4] = {"SQUARE", "RECT", "SPHERE", "POLYGON"};
    for(int index = 0; index < 4; index++) {
        DrawButton(ShapeButtonRectangle(index), shapeLabels[index], FALSE);
    }
    DrawButton(DirectionalLightButtonRectangle(), "DIR LIGHT", FALSE);
    DrawButton(PointLightButtonRectangle(), "POINT LIGHT", FALSE);
    DrawButton(
        DeleteNodeButtonRectangle(),
        editor.selected == editor.root ? "ROOT LOCKED" : "DELETE",
        FALSE
    );
}

static void DrawTree(void) {
    SDL_Rect treePanel = {8, TREE_TOP, EDITOR_WIDTH - 16, TREE_HEIGHT};
    FillRectangle(treePanel, Color(27, 29, 33, 255));
    DrawRectangle(treePanel, Color(58, 62, 69, 255));
    SDL_RenderSetClipRect(editor.renderer, &treePanel);

    for(int index = 0; index < editor.rowCount; index++) {
        EditorTreeRow* row = &editor.rows[index];
        if(row->bounds.y + row->bounds.h <= TREE_TOP || row->bounds.y >= TREE_TOP + TREE_HEIGHT) {
            continue;
        }

        int hovered = PointInside(editor.mouseX, editor.mouseY, row->bounds);
        if(row->node == editor.selected) {
            FillRectangle(row->bounds, Color(30, 78, 88, 255));
            SDL_Rect selectionAccent = {row->bounds.x, row->bounds.y, 4, row->bounds.h};
            FillRectangle(selectionAccent, Color(74, 192, 207, 255));
        } else if(hovered) {
            FillRectangle(row->bounds, Color(44, 48, 53, 255));
        }

        int centerY = row->bounds.y + TREE_ROW_HEIGHT / 2;
        int markerX = 20 + row->depth * TREE_INDENT;
        SetDrawColor(Color(70, 76, 84, 255));
        for(int depth = 0; depth < row->depth; depth++) {
            int lineX = 20 + depth * TREE_INDENT;
            SDL_RenderDrawLine(
                editor.renderer,
                lineX,
                row->bounds.y,
                lineX,
                row->bounds.y + TREE_ROW_HEIGHT
            );
        }
        if(row->depth > 0) {
            SDL_RenderDrawLine(editor.renderer, markerX - TREE_INDENT, centerY, markerX, centerY);
        }

        SDL_Rect marker = {markerX - 4, centerY - 4, 8, 8};
        SDL_Color markerColor = Color(136, 143, 151, 255);
        if(row->node->animationRole != COMPONENT_ROLE_NONE) {
            markerColor = Color(236, 120, 60, 255);
        } else if(row->node->componentType == COMPONENT_TYPE_MESH) {
            markerColor = Color(78, 186, 205, 255);
        } else if(row->node->componentType == COMPONENT_TYPE_LIGHT) {
            markerColor = Color(244, 198, 74, 255);
        }
        FillRectangle(marker, markerColor);
        UIDrawText(
            editor.renderer,
            markerX + 10,
            row->bounds.y + 5,
            row->node->name,
            2,
            Color(222, 225, 228, 255)
        );
    }

    SDL_RenderSetClipRect(editor.renderer, NULL);

    if(editor.maxTreeScroll > 0) {
        int trackHeight = TREE_HEIGHT - 4;
        int thumbHeight = TREE_HEIGHT * TREE_HEIGHT /
            (editor.rowCount * TREE_ROW_HEIGHT);
        if(thumbHeight < 30) {
            thumbHeight = 30;
        }
        int thumbY = TREE_TOP + 2 +
            editor.treeScroll * (trackHeight - thumbHeight) / editor.maxTreeScroll;
        SDL_Rect thumb = {EDITOR_WIDTH - 14, thumbY, 4, thumbHeight};
        FillRectangle(thumb, Color(87, 96, 105, 255));
    }
}

static void DrawMeshComponentInspector(void) {
    if(editor.selected == NULL || editor.selected->obj == NULL) {
        return;
    }

    char shapeLabel[64];
    snprintf(shapeLabel, sizeof(shapeLabel), "MESH  %s", GetShapeTypeName(editor.selected->shapeType));
    UIDrawText(
        editor.renderer,
        12,
        COMPONENT_PANEL_TOP + 4,
        shapeLabel,
        1,
        Color(135, 143, 152, 255)
    );

    int assetCount = TextureCatalogGetCount();
    if(assetCount > 0) {
        if(editor.assetIndex < 0) editor.assetIndex = assetCount - 1;
        if(editor.assetIndex >= assetCount) editor.assetIndex = 0;
    } else {
        editor.assetIndex = 0;
    }

    DrawButton(AssetPreviousButtonRectangle(), "<", FALSE);
    SDL_Rect assetName = AssetNameRectangle();
    DrawRectangle(assetName, Color(56, 61, 67, 255));
    DrawCenteredText(
        assetName,
        assetCount > 0 ? TextureCatalogGetName(editor.assetIndex) : "NO TEXTURE ASSETS",
        1,
        Color(206, 211, 216, 255)
    );
    DrawButton(AssetNextButtonRectangle(), ">", FALSE);
    DrawButton(ApplyTextureButtonRectangle(), "APPLY TEXTURE", FALSE);
    DrawButton(ClearTextureButtonRectangle(), "CLEAR TEXTURE", FALSE);

    const Material* material = &editor.selected->obj->material;
    char textureStatus[96];
    snprintf(
        textureStatus,
        sizeof(textureStatus),
        "MATERIAL  %s",
        material->textureEnabled && material->texture != NULL ? material->texture->name : "SOLID COLOR"
    );
    UIDrawText(
        editor.renderer,
        12,
        COMPONENT_PANEL_TOP + 103,
        textureStatus,
        1,
        Color(135, 143, 152, 255)
    );
}

static const char* GetLightColorName(Vector3 color) {
    if(color.z > color.x * 1.08F) {
        return "COLOR CYAN";
    }
    if(color.x > color.z * 1.08F) {
        return "COLOR WARM";
    }
    return "COLOR WHITE";
}

static void DrawLightComponentInspector(void) {
    if(editor.selected == NULL || editor.selected->componentType != COMPONENT_TYPE_LIGHT) {
        return;
    }

    char lightLabel[64];
    snprintf(lightLabel, sizeof(lightLabel), "LIGHT  %s", GetLightTypeName(editor.selected->light.type));
    UIDrawText(
        editor.renderer,
        12,
        COMPONENT_PANEL_TOP + 4,
        lightLabel,
        1,
        Color(244, 198, 74, 255)
    );

    static const char* rowLabels[2] = {"POWER", "RANGE"};
    for(int row = 0; row < 2; row++) {
        UIDrawText(
            editor.renderer,
            12,
            COMPONENT_PANEL_TOP + 32 + row * 36,
            rowLabels[row],
            1,
            Color(164, 170, 177, 255)
        );
        DrawButton(LightMinusRectangle(row), "-", FALSE);
        DrawButton(LightPlusRectangle(row), "+", FALSE);
        SDL_Rect valueBounds = LightValueRectangle(row);
        DrawRectangle(valueBounds, Color(56, 61, 67, 255));
        char value[32];
        snprintf(
            value,
            sizeof(value),
            "%.2f",
            (double)(row == 0 ? editor.selected->light.intensity : editor.selected->light.range)
        );
        DrawCenteredText(valueBounds, value, 2, Color(206, 211, 216, 255));
    }

    DrawButton(
        LightEnabledRectangle(),
        editor.selected->light.enabled ? "LIGHT ON" : "LIGHT OFF",
        editor.selected->light.enabled
    );
    DrawButton(
        LightColorRectangle(),
        GetLightColorName(editor.selected->light.color),
        FALSE
    );
}

static void DrawInspector(void) {
    SDL_Rect divider = {8, INSPECTOR_TOP, EDITOR_WIDTH - 16, 1};
    FillRectangle(divider, Color(62, 67, 74, 255));
    UIDrawText(editor.renderer, 12, INSPECTOR_TOP + 8, "SELECTED", 1, Color(135, 143, 152, 255));
    if(editor.selected != NULL && editor.selected->animationRole != COMPONENT_ROLE_NONE) {
        UIDrawText(editor.renderer, 72, INSPECTOR_TOP + 8, "JUNTA ANIMADA", 1, Color(236, 120, 60, 255));
    }
    UIDrawText(
        editor.renderer,
        12,
        INSPECTOR_TOP + 22,
        editor.selected != NULL ? editor.selected->name : "NONE",
        2,
        Color(242, 244, 246, 255)
    );

    static const char* modeLabels[EDITOR_MODE_COUNT] = {"MOVE", "ROTATE", "SCALE"};
    for(int mode = 0; mode < EDITOR_MODE_COUNT; mode++) {
        DrawButton(ModeButtonRectangle(mode), modeLabels[mode], (int)editor.mode == mode);
    }

    static const char* axisLabels[3] = {"X", "Y", "Z"};
    for(int axis = 0; axis < 3; axis++) {
        SDL_Rect row = {8, AXIS_ROW_TOP + axis * AXIS_ROW_SPACING, EDITOR_WIDTH - 16, 32};
        SDL_Rect stripe = {8, row.y, 4, row.h};
        FillRectangle(row, Color(31, 34, 38, 255));
        FillRectangle(stripe, AxisColor(axis));
        UIDrawText(editor.renderer, 22, row.y + 9, axisLabels[axis], 2, AxisColor(axis));
        DrawButton(AxisMinusRectangle(axis), "-", FALSE);
        DrawButton(AxisPlusRectangle(axis), "+", FALSE);

        char value[32];
        FormatAxisValue(value, sizeof(value), axis);
        SDL_Rect valueRectangle = AxisValueRectangle(axis);
        DrawRectangle(valueRectangle, Color(56, 61, 67, 255));
        DrawCenteredText(valueRectangle, value, 2, Color(206, 211, 216, 255));
    }

    SDL_Rect componentDivider = {8, COMPONENT_PANEL_TOP - 8, EDITOR_WIDTH - 16, 1};
    FillRectangle(componentDivider, Color(62, 67, 74, 255));
    if(editor.selected != NULL && editor.selected->componentType == COMPONENT_TYPE_LIGHT) {
        DrawLightComponentInspector();
    } else if(editor.selected != NULL && editor.selected->obj != NULL) {
        DrawMeshComponentInspector();
    } else {
        UIDrawText(
            editor.renderer,
            12,
            COMPONENT_PANEL_TOP + 4,
            "EMPTY NODE",
            1,
            Color(135, 143, 152, 255)
        );
    }

    DrawButton(ResetButtonRectangle(), "RESET", FALSE);
    DrawButton(
        AnimationButtonRectangle(),
        editor.animationPaused ? "ANIM PAUSED" : "ANIM ON",
        editor.animationPaused
    );
}

static void AdjustSelectedAxis(int axis, float direction) {
    if(editor.selected == NULL || axis < 0 || axis > 2) {
        return;
    }

    float x = axis == 0 ? direction : 0.0F;
    float y = axis == 1 ? direction : 0.0F;
    float z = axis == 2 ? direction : 0.0F;

    if(editor.mode == EDITOR_MODE_MOVE) {
        TranslateComponentManually(
            editor.selected,
            x * EDITOR_MOVE_STEP,
            y * EDITOR_MOVE_STEP,
            z * EDITOR_MOVE_STEP
        );
    } else if(editor.mode == EDITOR_MODE_ROTATE) {
        RotateComponentManually(
            editor.selected,
            x * EDITOR_ROTATION_STEP,
            y * EDITOR_ROTATION_STEP,
            z * EDITOR_ROTATION_STEP
        );
    } else {
        ScaleComponentManually(
            editor.selected,
            x * EDITOR_SCALE_STEP,
            y * EDITOR_SCALE_STEP,
            z * EDITOR_SCALE_STEP
        );
    }
}

static ComponentNode* SelectedParent(void) {
    return editor.selected != NULL ? editor.selected : editor.root;
}

static void AddShapeToSelection(ShapeType type) {
    ComponentNode* parent = SelectedParent();
    if(parent == NULL) {
        return;
    }

    ComponentNode* node = SceneAddShape(editor.root, parent, type);
    if(node == NULL) {
        fprintf(stderr, "ERROR, could not create editor shape\n");
        return;
    }
    editor.selected = node;
    RebuildTreeRows();
}

static void AddLightToSelection(LightType type) {
    ComponentNode* parent = SelectedParent();
    if(parent == NULL) {
        return;
    }

    ComponentNode* node = SceneAddLight(editor.root, parent, type);
    if(node == NULL) {
        fprintf(stderr, "ERROR, could not create editor light\n");
        return;
    }
    editor.selected = node;
    RebuildTreeRows();
}

static void DeleteSelectedNode(void) {
    if(editor.selected == NULL || editor.selected == editor.root) {
        return;
    }

    ComponentNode* nextSelection = SceneRemoveNode(editor.root, editor.selected);
    if(nextSelection != NULL) {
        editor.selected = nextSelection;
        RebuildTreeRows();
    }
}

static void ChangeAssetSelection(int direction) {
    int count = TextureCatalogGetCount();
    if(count <= 0 || direction == 0) {
        return;
    }
    editor.assetIndex += direction > 0 ? 1 : -1;
    if(editor.assetIndex < 0) editor.assetIndex = count - 1;
    if(editor.assetIndex >= count) editor.assetIndex = 0;
}

static void ApplySelectedTexture(void) {
    if(editor.selected == NULL || editor.selected->obj == NULL) {
        return;
    }
    TextureAsset* texture = TextureCatalogGet(editor.assetIndex);
    if(texture != NULL) {
        MaterialAssignTexture(&editor.selected->obj->material, texture);
    }
}

static void ClearSelectedTexture(void) {
    if(editor.selected != NULL && editor.selected->obj != NULL) {
        MaterialClearTexture(&editor.selected->obj->material);
    }
}

static void AdjustSelectedLight(int row, float direction) {
    if(editor.selected == NULL || editor.selected->componentType != COMPONENT_TYPE_LIGHT) {
        return;
    }

    if(row == 0) {
        editor.selected->light.intensity += direction * 0.25F;
        if(editor.selected->light.intensity < 0.0F) editor.selected->light.intensity = 0.0F;
        if(editor.selected->light.intensity > 20.0F) editor.selected->light.intensity = 20.0F;
    } else {
        editor.selected->light.range += direction * 0.5F;
        if(editor.selected->light.range < 0.5F) editor.selected->light.range = 0.5F;
        if(editor.selected->light.range > 100.0F) editor.selected->light.range = 100.0F;
    }
}

static void CycleSelectedLightColor(void) {
    if(editor.selected == NULL || editor.selected->componentType != COMPONENT_TYPE_LIGHT) {
        return;
    }

    Vector3 color = editor.selected->light.color;
    if(color.z > color.x * 1.08F) {
        editor.selected->light.color = (Vector3){1.0F, 1.0F, 1.0F};
    } else if(color.x > color.z * 1.08F) {
        editor.selected->light.color = (Vector3){0.48F, 0.82F, 1.0F};
    } else {
        editor.selected->light.color = (Vector3){1.0F, 0.72F, 0.42F};
    }
}

static void HandleEditorClick(int x, int y) {
    RebuildTreeRows();

    static const ShapeType shapeTypes[4] = {
        SHAPE_TYPE_SQUARE,
        SHAPE_TYPE_RECTANGLE,
        SHAPE_TYPE_SPHERE,
        SHAPE_TYPE_POLYGON
    };
    /* The scene is swapped by the main loop, after event handling, so the tree is not freed here. */
    for(int index = 0; index < SCENE_BUTTON_COUNT; index++) {
        if(PointInside(x, y, SceneButtonRectangle(index))) {
            requestedSceneMode = (int)SCENE_BUTTONS[index].mode;
            return;
        }
    }

    for(int index = 0; index < 4; index++) {
        if(PointInside(x, y, ShapeButtonRectangle(index))) {
            AddShapeToSelection(shapeTypes[index]);
            return;
        }
    }
    if(PointInside(x, y, DirectionalLightButtonRectangle())) {
        AddLightToSelection(LIGHT_TYPE_DIRECTIONAL);
        return;
    }
    if(PointInside(x, y, PointLightButtonRectangle())) {
        AddLightToSelection(LIGHT_TYPE_POINT);
        return;
    }
    if(PointInside(x, y, DeleteNodeButtonRectangle())) {
        DeleteSelectedNode();
        return;
    }

    for(int index = 0; index < editor.rowCount; index++) {
        EditorTreeRow* row = &editor.rows[index];
        if(
            y >= TREE_TOP && y < TREE_TOP + TREE_HEIGHT &&
            PointInside(x, y, row->bounds)
        ) {
            editor.selected = row->node;
            return;
        }
    }

    for(int mode = 0; mode < EDITOR_MODE_COUNT; mode++) {
        if(PointInside(x, y, ModeButtonRectangle(mode))) {
            editor.mode = (EditorTransformMode)mode;
            return;
        }
    }

    for(int axis = 0; axis < 3; axis++) {
        if(PointInside(x, y, AxisMinusRectangle(axis))) {
            AdjustSelectedAxis(axis, -1.0F);
            return;
        }
        if(PointInside(x, y, AxisPlusRectangle(axis))) {
            AdjustSelectedAxis(axis, 1.0F);
            return;
        }
    }

    if(editor.selected != NULL && editor.selected->obj != NULL) {
        if(PointInside(x, y, AssetPreviousButtonRectangle())) {
            ChangeAssetSelection(-1);
            return;
        }
        if(PointInside(x, y, AssetNextButtonRectangle())) {
            ChangeAssetSelection(1);
            return;
        }
        if(PointInside(x, y, ApplyTextureButtonRectangle())) {
            ApplySelectedTexture();
            return;
        }
        if(PointInside(x, y, ClearTextureButtonRectangle())) {
            ClearSelectedTexture();
            return;
        }
    }

    if(editor.selected != NULL && editor.selected->componentType == COMPONENT_TYPE_LIGHT) {
        for(int row = 0; row < 2; row++) {
            if(PointInside(x, y, LightMinusRectangle(row))) {
                AdjustSelectedLight(row, -1.0F);
                return;
            }
            if(PointInside(x, y, LightPlusRectangle(row))) {
                AdjustSelectedLight(row, 1.0F);
                return;
            }
        }
        if(PointInside(x, y, LightEnabledRectangle())) {
            editor.selected->light.enabled = !editor.selected->light.enabled;
            return;
        }
        if(PointInside(x, y, LightColorRectangle())) {
            CycleSelectedLightColor();
            return;
        }
    }

    if(PointInside(x, y, ResetButtonRectangle())) {
        ResetComponentManualTransform(editor.selected);
        return;
    }
    if(PointInside(x, y, AnimationButtonRectangle())) {
        editor.animationPaused = !editor.animationPaused;
    }
}

static void PositionEditorWindow(SDL_Window* mainWindow) {
    int displayIndex = SDL_GetWindowDisplayIndex(mainWindow);
    SDL_Rect displayBounds = {0, 0, 0, 0};
    SDL_GetDisplayBounds(displayIndex, &displayBounds);

    const int windowGap = 18;
    int combinedWidth = WINDOW_WIDTH + windowGap + EDITOR_WIDTH;
    int combinedHeight = EDITOR_HEIGHT > WINDOW_HEIGHT ? EDITOR_HEIGHT : WINDOW_HEIGHT;
    if(displayBounds.w >= combinedWidth && displayBounds.h >= combinedHeight) {
        int groupX = displayBounds.x + (displayBounds.w - combinedWidth) / 2;
        int groupY = displayBounds.y + (displayBounds.h - combinedHeight) / 2;
        int mainY = groupY + (combinedHeight - WINDOW_HEIGHT) / 2;
        SDL_SetWindowPosition(mainWindow, groupX, mainY);
        SDL_SetWindowPosition(editor.window, groupX + WINDOW_WIDTH + windowGap, groupY);
        return;
    }

    int mainX = 0;
    int mainY = 0;
    SDL_GetWindowPosition(mainWindow, &mainX, &mainY);

    int targetX = mainX + WINDOW_WIDTH + windowGap;
    int targetY = mainY;
    if(targetX + EDITOR_WIDTH > displayBounds.x + displayBounds.w) {
        targetX = mainX - EDITOR_WIDTH - windowGap;
    }
    if(targetX < displayBounds.x) {
        targetX = displayBounds.x;
    }
    if(targetY + EDITOR_HEIGHT > displayBounds.y + displayBounds.h) {
        targetY = displayBounds.y + displayBounds.h - EDITOR_HEIGHT;
    }
    if(targetY < displayBounds.y) {
        targetY = displayBounds.y;
    }

    SDL_SetWindowPosition(editor.window, targetX, targetY);
}

static ComponentNode* FindFirstAnimatedNode(ComponentNode* node) {
    if(node == NULL || node->animationRole != COMPONENT_ROLE_NONE) {
        return node;
    }

    for(ComponentNode* child = node->firstChild; child != NULL; child = child->nextSibling) {
        ComponentNode* found = FindFirstAnimatedNode(child);
        if(found != NULL) {
            return found;
        }
    }
    return NULL;
}

static void BindScene(ComponentNode* root, const char* demoName) {
    editor.root = root;
    editor.demoName = demoName;
    editor.selected = root;
    editor.mode = EDITOR_MODE_MOVE;
    editor.animationPaused = FALSE;
    editor.treeScroll = 0;
    /* In an animated demo the first joint starts selected, ready to be rotated. */
    if(demoName != NULL && FindFirstAnimatedNode(root) != NULL) {
        editor.selected = FindFirstAnimatedNode(root);
        editor.mode = EDITOR_MODE_ROTATE;
    }
}

int HierarchyEditorInitialize(
    SDL_Window* mainWindow,
    ComponentNode* root,
    const char* demoName,
    int startVisible
) {
    if(mainWindow == NULL || root == NULL) {
        return FALSE;
    }

    memset(&editor, 0, sizeof(editor));
    BindScene(root, demoName);
    editor.mainWindow = mainWindow;
    editor.visible = startVisible;
    editor.mouseX = -1;
    editor.mouseY = -1;

    editor.window = SDL_CreateWindow(
        "3D Engine - Scene Editor",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        EDITOR_WIDTH,
        EDITOR_HEIGHT,
        startVisible ? SDL_WINDOW_SHOWN : SDL_WINDOW_HIDDEN
    );
    if(editor.window == NULL) {
        fprintf(stderr, "ERROR, could not create hierarchy editor window: %s\n", SDL_GetError());
        return FALSE;
    }

    editor.renderer = SDL_CreateRenderer(editor.window, -1, SDL_RENDERER_SOFTWARE);
    if(editor.renderer == NULL) {
        fprintf(stderr, "ERROR, could not create hierarchy editor renderer: %s\n", SDL_GetError());
        SDL_DestroyWindow(editor.window);
        editor.window = NULL;
        return FALSE;
    }

    SDL_SetRenderDrawBlendMode(editor.renderer, SDL_BLENDMODE_BLEND);
    editor.windowId = SDL_GetWindowID(editor.window);
    /* A hidden editor is placed beside the 3D window only when it is first shown. */
    if(startVisible) {
        PositionEditorWindow(mainWindow);
        editor.positioned = TRUE;
    }
    RebuildTreeRows();
    SDL_RaiseWindow(mainWindow);
    fprintf(stderr, "Scene editor initialized (%d nodes)\n", editor.rowCount);
    return TRUE;
}

void HierarchyEditorSetScene(ComponentNode* root, const char* demoName) {
    if(editor.window == NULL || root == NULL) {
        return;
    }

    BindScene(root, demoName);
    RebuildTreeRows();
}

void HierarchyEditorDestroy(void) {
    if(editor.renderer != NULL) {
        SDL_DestroyRenderer(editor.renderer);
    }
    if(editor.window != NULL) {
        SDL_DestroyWindow(editor.window);
    }
    memset(&editor, 0, sizeof(editor));
}

int HierarchyEditorHandleEvent(const SDL_Event* event) {
    if(event == NULL || editor.window == NULL) {
        return FALSE;
    }

    if(event->type == SDL_WINDOWEVENT && event->window.windowID == editor.windowId) {
        if(event->window.event == SDL_WINDOWEVENT_CLOSE) {
            SDL_HideWindow(editor.window);
            editor.visible = FALSE;
        } else if(event->window.event == SDL_WINDOWEVENT_SHOWN) {
            editor.visible = TRUE;
        } else if(event->window.event == SDL_WINDOWEVENT_HIDDEN) {
            editor.visible = FALSE;
        }
        return TRUE;
    }

    if(event->type == SDL_MOUSEMOTION && event->motion.windowID == editor.windowId) {
        editor.mouseX = event->motion.x;
        editor.mouseY = event->motion.y;
        return TRUE;
    }

    if(event->type == SDL_MOUSEWHEEL && event->wheel.windowID == editor.windowId) {
        int wheelY = event->wheel.y;
        if(event->wheel.direction == SDL_MOUSEWHEEL_FLIPPED) {
            wheelY = -wheelY;
        }
        editor.treeScroll -= wheelY * TREE_ROW_HEIGHT * 2;
        RebuildTreeRows();
        return TRUE;
    }

    if(
        event->type == SDL_MOUSEBUTTONDOWN &&
        event->button.windowID == editor.windowId &&
        event->button.button == SDL_BUTTON_LEFT
    ) {
        editor.mouseX = event->button.x;
        editor.mouseY = event->button.y;
        HandleEditorClick(event->button.x, event->button.y);
        return TRUE;
    }

    return FALSE;
}

void HierarchyEditorRender(void) {
    if(editor.renderer == NULL || !editor.visible) {
        return;
    }

    RebuildTreeRows();
    SetDrawColor(Color(23, 25, 28, 255));
    SDL_RenderClear(editor.renderer);
    DrawHeader();
    DrawSceneBar();
    DrawCreationToolbar();
    DrawTree();
    DrawInspector();
    SDL_RenderPresent(editor.renderer);
}

void HierarchyEditorSetVisible(int visible) {
    if(editor.window == NULL || visible == editor.visible) {
        return;
    }

    if(!visible) {
        SDL_HideWindow(editor.window);
        editor.visible = FALSE;
        return;
    }

    if(!editor.positioned) {
        PositionEditorWindow(editor.mainWindow);
        editor.positioned = TRUE;
    }
    SDL_ShowWindow(editor.window);
    SDL_RaiseWindow(editor.window);
    editor.visible = TRUE;
}

int HierarchyEditorIsVisible(void) {
    return editor.window != NULL && editor.visible;
}

void HierarchyEditorToggle(void) {
    HierarchyEditorSetVisible(!editor.visible);
}

void HierarchyEditorSelectRelative(int direction) {
    if(editor.root == NULL || direction == 0) {
        return;
    }

    RebuildTreeRows();
    int currentIndex = 0;
    for(int index = 0; index < editor.rowCount; index++) {
        if(editor.rows[index].node == editor.selected) {
            currentIndex = index;
            break;
        }
    }

    int nextIndex = currentIndex + (direction > 0 ? 1 : -1);
    if(nextIndex < 0) {
        nextIndex = editor.rowCount - 1;
    } else if(nextIndex >= editor.rowCount) {
        nextIndex = 0;
    }
    editor.selected = editor.rows[nextIndex].node;

    int selectedTop = nextIndex * TREE_ROW_HEIGHT;
    int selectedBottom = selectedTop + TREE_ROW_HEIGHT;
    if(selectedTop < editor.treeScroll) {
        editor.treeScroll = selectedTop;
    } else if(selectedBottom > editor.treeScroll + TREE_HEIGHT) {
        editor.treeScroll = selectedBottom - TREE_HEIGHT;
    }
}

void HierarchyEditorSelectRoot(void) {
    editor.selected = editor.root;
    editor.treeScroll = 0;
}

ComponentNode* HierarchyEditorGetSelectedNode(void) {
    return editor.selected;
}

int HierarchyEditorIsAnimationPaused(void) {
    return editor.animationPaused;
}

void HierarchyEditorDeleteSelected(void) {
    DeleteSelectedNode();
}
