#ifndef HIERARCHY_EDITOR_H
#define HIERARCHY_EDITOR_H

#include <SDL2/SDL.h>

#include "./abstract_data_types.h"

int HierarchyEditorInitialize(SDL_Window* mainWindow, ComponentNode* root);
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
