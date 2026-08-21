#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "./abstract_data_types.h"
#include "./constants.h"
#include "./globals.h"
#include "./hierarchy_editor.h"
#include "./init_and_destroy.h"
#include "./process_input.h"
#include "./render.h"
#include "./scene_registry.h"
#include "./setup.h"
#include "./texture_assets.h"
#include "./update.h"

typedef struct programOptions {
    const char* meshPath;
    const char* metricLogPath;
    SceneDemoMode sceneMode;
    int showHierarchy;
    int screenshotDelayMs;
    int exitDelayMs;
    int showEditor;
} ProgramOptions;

typedef enum argumentParseResult {
    ARGUMENTS_OK,
    ARGUMENTS_SHOW_HELP,
    ARGUMENTS_INVALID
} ArgumentParseResult;

static void PrintUsage(const char* programName) {
    printf("Usage: %s [mesh_path] [scene-option] [options]\n", programName);
    printf("\nScene options:\n");
    for(size_t index = 0; index < GetSceneDescriptorCount(); index++) {
        const SceneDescriptor* descriptor = GetSceneDescriptorAt(index);
        printf("  %-20s %s\n", descriptor->argument, descriptor->helpText);
    }
    printf("\nOther options:\n");
    printf("  --show-hierarchy             Show parent-child links\n");
    printf("  --metrics-log FILE           Write frame metrics to CSV\n");
    printf("  --auto-screenshot-ms DELAY   Save one BMP after DELAY\n");
    printf("  --auto-exit-ms DELAY         Close the engine after DELAY\n");
    printf("  --no-editor                  Do not open the object hierarchy window\n");
    printf("  --help, -h                   Show this help\n");
    printf("\nExamples:\n");
    printf("  %s ./assets/monkey.stl\n", programName);
    printf("  %s --humanoid-demo --show-hierarchy\n", programName);
    printf("  %s --editor-scene\n", programName);
    printf("  %s --robot-hand-demo --metrics-log hand.csv\n", programName);
}

static ProgramOptions DefaultProgramOptions(void) {
    ProgramOptions options;
    options.meshPath = NULL;
    options.metricLogPath = NULL;
    options.sceneMode = SCENE_DEMO_MESH;
    options.showHierarchy = FALSE;
    options.screenshotDelayMs = -1;
    options.exitDelayMs = -1;
    options.showEditor = TRUE;
    return options;
}

static int TryParseSceneOption(const char* argument, SceneDemoMode* sceneMode) {
    const SceneDescriptor* descriptor = FindSceneDescriptorByArgument(argument);
    if(descriptor == NULL) {
        return FALSE;
    }

    *sceneMode = descriptor->mode;
    return TRUE;
}

static int ParseNonNegativeInteger(const char* text, int* value) {
    char* end = NULL;
    long parsedValue = strtol(text, &end, 10);

    if(text[0] == '\0' || end == NULL || *end != '\0') {
        return FALSE;
    }
    if(parsedValue < 0 || parsedValue > INT_MAX) {
        return FALSE;
    }

    *value = (int)parsedValue;
    return TRUE;
}

static int ReadDelayOption(
    int argumentCount,
    char* arguments[],
    int* argumentIndex,
    const char* optionName,
    int* delay
) {
    if(*argumentIndex + 1 >= argumentCount) {
        fprintf(stderr, "ERROR, %s requires a delay in milliseconds\n", optionName);
        return FALSE;
    }

    const char* value = arguments[++(*argumentIndex)];
    if(!ParseNonNegativeInteger(value, delay)) {
        fprintf(stderr, "ERROR, invalid delay for %s: %s\n", optionName, value);
        return FALSE;
    }

    return TRUE;
}

static ArgumentParseResult ParseArguments(
    int argumentCount,
    char* arguments[],
    ProgramOptions* options
) {
    for(int argumentIndex = 1; argumentIndex < argumentCount; argumentIndex++) {
        const char* argument = arguments[argumentIndex];

        if(strcmp(argument, "--help") == 0 || strcmp(argument, "-h") == 0) {
            return ARGUMENTS_SHOW_HELP;
        }
        if(TryParseSceneOption(argument, &options->sceneMode)) {
            continue;
        }
        if(strcmp(argument, "--show-hierarchy") == 0) {
            options->showHierarchy = TRUE;
            continue;
        }
        if(strcmp(argument, "--auto-screenshot-ms") == 0) {
            if(!ReadDelayOption(argumentCount, arguments, &argumentIndex, argument, &options->screenshotDelayMs)) {
                return ARGUMENTS_INVALID;
            }
            continue;
        }
        if(strcmp(argument, "--auto-exit-ms") == 0) {
            if(!ReadDelayOption(argumentCount, arguments, &argumentIndex, argument, &options->exitDelayMs)) {
                return ARGUMENTS_INVALID;
            }
            continue;
        }
        if(strcmp(argument, "--metrics-log") == 0) {
            if(argumentIndex + 1 >= argumentCount) {
                fprintf(stderr, "ERROR, --metrics-log requires an output file path\n");
                return ARGUMENTS_INVALID;
            }
            options->metricLogPath = arguments[++argumentIndex];
            continue;
        }
        if(strcmp(argument, "--no-editor") == 0) {
            options->showEditor = FALSE;
            continue;
        }
        if(argument[0] == '-') {
            fprintf(stderr, "ERROR, unknown option: %s\n", argument);
            return ARGUMENTS_INVALID;
        }
        if(options->meshPath != NULL) {
            fprintf(stderr, "ERROR, more than one mesh path was provided\n");
            return ARGUMENTS_INVALID;
        }

        options->meshPath = argument;
    }

    return ARGUMENTS_OK;
}

static void ApplyProgramOptions(const ProgramOptions* options) {
    sceneDemoMode = options->sceneMode;
    sceneElapsedTime = 0.0F;
    debugHierarchy = options->showHierarchy ? 1 : -1;
    autoScreenshotDelayMs = options->screenshotDelayMs;
    autoScreenshotTaken = FALSE;
    autoExitDelayMs = options->exitDelayMs;
}

static int OpenMetricLog(const char* metricLogPath) {
    if(metricLogPath == NULL) {
        return TRUE;
    }

    metricLogFile = fopen(metricLogPath, "w");
    if(metricLogFile == NULL) {
        fprintf(stderr, "ERROR, could not open metrics log: %s\n", metricLogPath);
        return FALSE;
    }

    fprintf(
        metricLogFile,
        "time_ms,fps,visible_triangles,total_triangles,rasterized_pixels,update_ms,render_ms,prep_ms,geo_ms,projection_ms,lighting_ms,visibility_ms\n"
    );
    fflush(metricLogFile);
    return TRUE;
}

static void ShutdownEngine(void) {
    HierarchyEditorDestroy();

    if(metricLogFile != NULL) {
        fclose(metricLogFile);
        metricLogFile = NULL;
    }

    if(my_scene_root != NULL) {
        DestroyComponentTree(my_scene_root, TRUE);
        my_scene_root = NULL;
        my_obj = NULL;
        my_mesh = NULL;
    } else {
        DestroyObj3D(my_obj);
        my_obj = NULL;
        my_mesh = NULL;
    }

    DestroyRenderResources();
    TextureCatalogShutdown();
    destroy_window(my_window, my_renderer);
    my_window = NULL;
    my_renderer = NULL;
}

int main(int argc, char* argv[]) {
    ProgramOptions options = DefaultProgramOptions();
    ArgumentParseResult parseResult = ParseArguments(argc, argv, &options);

    if(parseResult == ARGUMENTS_SHOW_HELP) {
        PrintUsage(argv[0]);
        return EXIT_SUCCESS;
    }
    if(parseResult == ARGUMENTS_INVALID) {
        PrintUsage(argv[0]);
        return EXIT_FAILURE;
    }

    ApplyProgramOptions(&options);

    game_is_running = initialize_window(&my_window, &my_renderer);
    if(!game_is_running) {
        return EXIT_FAILURE;
    }

    setup(options.meshPath, options.sceneMode);
    TextureCatalogInitialize("./assets");
    if(
        options.showEditor &&
        !HierarchyEditorInitialize(my_window, my_scene_root)
    ) {
        ShutdownEngine();
        return EXIT_FAILURE;
    }
    if(!OpenMetricLog(options.metricLogPath)) {
        ShutdownEngine();
        return EXIT_FAILURE;
    }

    while(game_is_running) {
        process_input();
        update();
        render();
        HierarchyEditorRender();
    }

    ShutdownEngine();
    return EXIT_SUCCESS;
}
