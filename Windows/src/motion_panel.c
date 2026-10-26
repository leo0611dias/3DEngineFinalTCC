#include <math.h>
#include <stdio.h>
#include <string.h>

#include "./abstract_data_types.h"
#include "./motion_panel.h"
#include "./ui_text.h"

#define PI 3.14159265358979323846F
#define PANEL_MAX_ROWS 18
#define PANEL_NAME_CHARS 15
#define PANEL_X 8
#define PANEL_Y 8
#define PANEL_WIDTH 300
#define PANEL_PADDING 8
#define PANEL_ROW_HEIGHT 11
#define PANEL_VALUE_X 100
#define PANEL_VALUE_SPACING 46
#define PANEL_BAR_X 244
#define PANEL_BAR_HALF_WIDTH 24
#define PANEL_BAR_LIMIT_DEGREES 90.0F

typedef struct motionPanelRows {
    const ComponentNode* nodes[PANEL_MAX_ROWS];
    int count;
    int hidden;
} MotionPanelRows;

static const uint32_t TITLE_COLOR = 0xFFF1F3F5u;
static const uint32_t LABEL_COLOR = 0xFF99A0A8u;
static const uint32_t TEXT_COLOR = 0xFFDEE1E4u;
static const uint32_t SELECTED_COLOR = 0xFF4AC0CFu;
static const uint32_t AXIS_COLORS[3] = {0xFFE14C50u, 0xFF52BE6Du, 0xFF4E87E0u};

static void CollectAnimatedNode(ComponentNode* node, void* userData) {
    MotionPanelRows* rows = (MotionPanelRows*)userData;
    if(node->animationRole == COMPONENT_ROLE_NONE) {
        return;
    }

    if(rows->count < PANEL_MAX_ROWS) {
        rows->nodes[rows->count++] = node;
    } else {
        rows->hidden++;
    }
}

/* Angle of the current pose relative to the bind pose, wrapped to [-180, 180) degrees. */
static float DeltaDegrees(float current, float bind) {
    float degrees = (current - bind) * 180.0F / PI;
    degrees = fmodf(degrees + 180.0F, 360.0F);
    if(degrees < 0.0F) {
        degrees += 360.0F;
    }
    return degrees - 180.0F;
}

static uint32_t BlendPixel(uint32_t destination, uint32_t color, float alpha) {
    uint32_t result = 0xFF000000u;
    for(int shift = 0; shift <= 16; shift += 8) {
        float back = (float)((destination >> shift) & 0xFFu);
        float front = (float)((color >> shift) & 0xFFu);
        uint32_t mixed = (uint32_t)(back + (front - back) * alpha);
        result |= (mixed & 0xFFu) << shift;
    }
    return result;
}

static void FillRectangle(
    uint32_t* pixels,
    int width,
    int height,
    int x,
    int y,
    int rectangleWidth,
    int rectangleHeight,
    uint32_t color,
    float alpha
) {
    for(int row = y; row < y + rectangleHeight; row++) {
        if(row < 0 || row >= height) {
            continue;
        }
        for(int column = x; column < x + rectangleWidth; column++) {
            if(column >= 0 && column < width) {
                uint32_t* pixel = &pixels[row * width + column];
                *pixel = alpha >= 1.0F ? color : BlendPixel(*pixel, color, alpha);
            }
        }
    }
}

static void DrawMotionBar(uint32_t* pixels, int width, int height, int y, const float degrees[3]) {
    int dominantAxis = 0;
    for(int axis = 1; axis < 3; axis++) {
        if(fabsf(degrees[axis]) > fabsf(degrees[dominantAxis])) {
            dominantAxis = axis;
        }
    }

    int centerX = PANEL_X + PANEL_BAR_X + PANEL_BAR_HALF_WIDTH;
    FillRectangle(pixels, width, height, PANEL_X + PANEL_BAR_X, y + 3, PANEL_BAR_HALF_WIDTH * 2, 1, LABEL_COLOR, 0.45F);
    FillRectangle(pixels, width, height, centerX, y, 1, 7, LABEL_COLOR, 1.0F);

    float amount = degrees[dominantAxis] / PANEL_BAR_LIMIT_DEGREES;
    if(amount > 1.0F) amount = 1.0F;
    if(amount < -1.0F) amount = -1.0F;
    int length = (int)(amount * (float)PANEL_BAR_HALF_WIDTH);
    int barX = length >= 0 ? centerX + 1 : centerX + length;
    FillRectangle(pixels, width, height, barX, y + 1, length >= 0 ? length : -length, 5, AXIS_COLORS[dominantAxis], 1.0F);
}

void MotionPanelDraw(
    uint32_t* pixels,
    int width,
    int height,
    ComponentNode* root,
    const ComponentNode* selected,
    const char* sceneName
) {
    if(pixels == NULL || root == NULL) {
        return;
    }

    MotionPanelRows rows;
    memset(&rows, 0, sizeof(rows));
    TraverseComponentTree(root, CollectAnimatedNode, &rows);
    if(rows.count == 0) {
        return;
    }

    int extraRows = rows.hidden > 0 ? 1 : 0;
    int panelHeight = PANEL_PADDING * 2 + PANEL_ROW_HEIGHT * (rows.count + extraRows + 3) + 4;
    FillRectangle(pixels, width, height, PANEL_X, PANEL_Y, PANEL_WIDTH, panelHeight, 0xFF17191Cu, 0.82F);
    FillRectangle(pixels, width, height, PANEL_X, PANEL_Y, 3, panelHeight, 0xFFD73646u, 1.0F);

    int textX = PANEL_X + PANEL_PADDING;
    int y = PANEL_Y + PANEL_PADDING;
    char line[64];

    snprintf(line, sizeof(line), "MOVIMENTO  %s", sceneName != NULL ? sceneName : "");
    UIDrawTextToPixels(pixels, width, height, textX, y, line, 1, TITLE_COLOR);
    y += PANEL_ROW_HEIGHT + 4;

    static const char* axisLabels[3] = {"ROT X", "ROT Y", "ROT Z"};
    UIDrawTextToPixels(pixels, width, height, textX, y, "JUNTA", 1, LABEL_COLOR);
    for(int axis = 0; axis < 3; axis++) {
        int valueX = PANEL_X + PANEL_VALUE_X + axis * PANEL_VALUE_SPACING;
        UIDrawTextToPixels(pixels, width, height, valueX, y, axisLabels[axis], 1, AXIS_COLORS[axis]);
    }
    y += PANEL_ROW_HEIGHT;

    for(int index = 0; index < rows.count; index++) {
        const ComponentNode* node = rows.nodes[index];
        int isSelected = node == selected;
        if(isSelected) {
            FillRectangle(pixels, width, height, PANEL_X + 3, y - 2, PANEL_WIDTH - 3, PANEL_ROW_HEIGHT, 0xFF1E4E58u, 1.0F);
        }

        snprintf(line, sizeof(line), "%.*s", PANEL_NAME_CHARS, node->name);
        UIDrawTextToPixels(pixels, width, height, textX, y, line, 1, isSelected ? SELECTED_COLOR : TEXT_COLOR);

        float degrees[3] = {
            DeltaDegrees(node->transform.rotation.x, node->bindRotation.x),
            DeltaDegrees(node->transform.rotation.y, node->bindRotation.y),
            DeltaDegrees(node->transform.rotation.z, node->bindRotation.z)
        };
        for(int axis = 0; axis < 3; axis++) {
            snprintf(line, sizeof(line), "%+6.1f", (double)degrees[axis]);
            int valueX = PANEL_X + PANEL_VALUE_X + axis * PANEL_VALUE_SPACING;
            UIDrawTextToPixels(pixels, width, height, valueX, y, line, 1, TEXT_COLOR);
        }
        DrawMotionBar(pixels, width, height, y, degrees);
        y += PANEL_ROW_HEIGHT;
    }

    if(rows.hidden > 0) {
        snprintf(line, sizeof(line), "+%d JUNTAS", rows.hidden);
        UIDrawTextToPixels(pixels, width, height, textX, y, line, 1, LABEL_COLOR);
        y += PANEL_ROW_HEIGHT;
    }

    UIDrawTextToPixels(pixels, width, height, textX, y + 2, "GRAUS VS POSE BASE  -  TECLA 7", 1, LABEL_COLOR);
}
