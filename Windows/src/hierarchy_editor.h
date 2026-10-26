#ifndef HIERARCHY_EDITOR_H
#define HIERARCHY_EDITOR_H

#include <SDL2/SDL.h>

#include "./abstract_data_types.h"

/*
 * demoName == NULL opens the full scene editor (create/delete shapes and lights).
 * For an animated demo, pass its name: the window becomes the joint motion panel,
 * which only selects and moves/rotates/scales existing joints.
 */
int HierarchyEditorInitialize(SDL_Window* mainWindow, ComponentNode* root, const char* demoName);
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
