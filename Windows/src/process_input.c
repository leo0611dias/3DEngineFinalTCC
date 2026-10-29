#include <SDL2/SDL.h>

#include "./constants.h"
#include "./globals.h"
#include "./hierarchy_editor.h"
#include "./process_input.h"

static void AdvanceRenderMode(void) {
    int nextMode = ((int)renderMode + 1) % (int)RENDER_MODE_COUNT;
    renderMode = (RenderMode)nextMode;
}

/* F2-F8 open the seven animated demos, F9 the empty editor scene. */
static int SceneForFunctionKey(SDL_Keycode key) {
    switch(key) {
        case SDLK_F2: return SCENE_DEMO_HUMANOID;
        case SDLK_F3: return SCENE_DEMO_ARM;
        case SDLK_F4: return SCENE_DEMO_EXCAVATOR;
        case SDLK_F5: return SCENE_DEMO_TURBINE;
        case SDLK_F6: return SCENE_DEMO_PLANETARY;
        case SDLK_F7: return SCENE_DEMO_FERRIS_WHEEL;
        case SDLK_F8: return SCENE_DEMO_ROBOT_HAND;
        case SDLK_F9: return SCENE_DEMO_EDITOR;
        default: return -1;
    }
}

static void HandleKeyDown(SDL_Keycode key, SDL_Keymod modifiers, int isRepeated) {
    int scene = SceneForFunctionKey(key);
    if(scene >= 0) {
        if(!isRepeated) {
            requestedSceneMode = scene;
        }
        return;
    }

    switch(key) {
        case SDLK_ESCAPE:
            game_is_running = FALSE;
            break;
        case SDLK_F1:
            if(!isRepeated) {
                HierarchyEditorToggle();
            }
            break;
        case SDLK_TAB:
            if(!isRepeated) {
                int direction = (modifiers & KMOD_SHIFT) != 0 ? -1 : 1;
                HierarchyEditorSelectRelative(direction);
            }
            break;
        case SDLK_HOME:
            if(!isRepeated) {
                HierarchyEditorSelectRoot();
            }
            break;
        case SDLK_DELETE:
            if(!isRepeated) {
                HierarchyEditorDeleteSelected();
            }
            break;
        case SDLK_1:
            if(!isRepeated) {
                showNormals = !showNormals;
            }
            break;
        case SDLK_2:
            if(!isRepeated) {
                showTriangleCenters = !showTriangleCenters;
            }
            break;
        case SDLK_3:
            if(!isRepeated) {
                showWireframeOverlay = !showWireframeOverlay;
            }
            break;
        case SDLK_4:
            if(!isRepeated) {
                useFlatShading = !useFlatShading;
            }
            break;
        case SDLK_5:
            if(!isRepeated) {
                AdvanceRenderMode();
            }
            break;
        case SDLK_6:
            if(!isRepeated) {
                showHierarchyLinks = !showHierarchyLinks;
            }
            break;
        case SDLK_7:
            if(!isRepeated) {
                showMotionPanel = !showMotionPanel;
            }
            break;
        case SDLK_p:
            if(!isRepeated) {
                requestScreenshot = TRUE;
            }
            break;
        default:
            break;
    }
}

static float KeyboardAxis(
    const Uint8* keyboard,
    SDL_Scancode negative,
    SDL_Scancode positive
) {
    float negativeValue = keyboard[negative] != 0 ? 1.0F : 0.0F;
    float positiveValue = keyboard[positive] != 0 ? 1.0F : 0.0F;
    return positiveValue - negativeValue;
}

static void UpdateContinuousInput(void) {
    const Uint8* keyboard = SDL_GetKeyboardState(NULL);
    inputMoveX = KeyboardAxis(keyboard, SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT);
    inputMoveY = KeyboardAxis(keyboard, SDL_SCANCODE_UP, SDL_SCANCODE_DOWN);
    inputMoveZ = KeyboardAxis(keyboard, SDL_SCANCODE_Q, SDL_SCANCODE_E);
    inputRotateX = KeyboardAxis(keyboard, SDL_SCANCODE_W, SDL_SCANCODE_S);
    inputRotateY = KeyboardAxis(keyboard, SDL_SCANCODE_D, SDL_SCANCODE_A);
    inputRotateZ = 0.0F;
    specularAmountInput = (int)KeyboardAxis(keyboard, SDL_SCANCODE_Z, SDL_SCANCODE_X);
    specularThresholdInput = (int)KeyboardAxis(keyboard, SDL_SCANCODE_C, SDL_SCANCODE_V);
    shadowLiftInput = (int)KeyboardAxis(keyboard, SDL_SCANCODE_B, SDL_SCANCODE_N);
}

void process_input(void) {
    SDL_Event event;

    while(SDL_PollEvent(&event)) {
        if(HierarchyEditorHandleEvent(&event)) {
            continue;
        }

        switch(event.type) {
            case SDL_QUIT:
                game_is_running = FALSE;
                break;
            case SDL_WINDOWEVENT:
                if(
                    event.window.event == SDL_WINDOWEVENT_CLOSE &&
                    my_window != NULL &&
                    event.window.windowID == SDL_GetWindowID(my_window)
                ) {
                    game_is_running = FALSE;
                }
                break;
            case SDL_KEYDOWN:
                HandleKeyDown(
                    event.key.keysym.sym,
                    (SDL_Keymod)event.key.keysym.mod,
                    event.key.repeat != 0
                );
                break;
            default:
                break;
        }
    }

    UpdateContinuousInput();
}
