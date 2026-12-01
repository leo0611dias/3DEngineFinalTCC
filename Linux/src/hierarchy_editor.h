#ifndef HIERARCHY_EDITOR_H
#define HIERARCHY_EDITOR_H

#include <SDL2/SDL.h>

#include "./abstract_data_types.h"

/*
 * Scene Editor window: scene buttons, shape/light creation, hierarchy tree and
 * MOVE/ROTATE/SCALE. demoName is the name of an animated demo (its first joint
 * starts selected in ROTATE mode) or NULL for the editor and mesh scenes.
 * With startVisible = FALSE the window is created hidden (F1 shows it).
 */
int HierarchyEditorInitialize(
    SDL_Window* mainWindow,
    ComponentNode* root,
    const char* demoName,
    int startVisible
);
void HierarchyEditorSetScene(ComponentNode* root, const char* demoName);
void HierarchyEditorSetVisible(int visible);
int HierarchyEditorIsVisible(void);
void HierarchyEditorDestroy(void);
int HierarchyEditorHandleEvent(const SDL_Event* event);
void HierarchyEditorRender(void);
void HierarchyEditorToggle(void);
void HierarchyEditorSelectRelative(int direction);
void HierarchyEditorSelectRoot(void);
ComponentNode* HierarchyEditorGetSelectedNode(void);
int HierarchyEditorIsAnimationPaused(void);
void HierarchyEditorDeleteSelected(void);

#endif
