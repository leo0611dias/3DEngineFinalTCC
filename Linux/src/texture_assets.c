#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL2/SDL.h>

#include "./abstract_data_types.h"
#include "./texture_assets.h"

#define MAX_TEXTURE_ASSETS 32
#define CATALOG_LINE_MAX 256

typedef struct textureCatalogEntry {
    TextureAsset asset;
    int loadAttempted;
} TextureCatalogEntry;

static TextureCatalogEntry catalog[MAX_TEXTURE_ASSETS];
static int catalogCount = 0;

static float Clamp(float value, float minimum, float maximum) {
    if(value < minimum) return minimum;
    if(value > maximum) return maximum;
    return value;
}

static void TrimLine(char* line) {
    if(line == NULL) {
        return;
    }

    size_t length = strlen(line);
    while(length > 0) {
        char character = line[length - 1];
        if(character != '\r' && character != '\n' && character != ' ' && character != '\t') {
            break;
        }
        line[--length] = '\0';
    }

    size_t start = 0;
    while(line[start] == ' ' || line[start] == '\t') {
        start++;
    }
    if(start > 0) {
        memmove(line, line + start, strlen(line + start) + 1);
    }
}

static int IsSafeCatalogName(const char* name) {
    if(name == NULL || name[0] == '\0' || strstr(name, "..") != NULL) {
        return 0;
    }
    return strchr(name, '/') == NULL && strchr(name, '\\') == NULL;
}

int TextureCatalogInitialize(const char* assetRoot) {
    TextureCatalogShutdown();
    if(assetRoot == NULL || assetRoot[0] == '\0') {
        return 0;
    }

    char catalogPath[TEXTURE_PATH_MAX];
    snprintf(catalogPath, sizeof(catalogPath), "%s/textures/catalog.txt", assetRoot);
    FILE* file = fopen(catalogPath, "r");
    if(file == NULL) {
        fprintf(stderr, "Texture catalog not found: %s\n", catalogPath);
        return 0;
    }

    char line[CATALOG_LINE_MAX];
    while(catalogCount < MAX_TEXTURE_ASSETS && fgets(line, sizeof(line), file) != NULL) {
        TrimLine(line);
        if(line[0] == '\0' || line[0] == '#' || !IsSafeCatalogName(line)) {
            continue;
        }

        static const char textureDirectory[] = "/textures/";
        size_t rootLength = strlen(assetRoot);
        size_t nameLength = strlen(line);
        size_t directoryLength = sizeof(textureDirectory) - 1;
        if(
            nameLength >= TEXTURE_NAME_MAX ||
            rootLength + directoryLength + nameLength >= TEXTURE_PATH_MAX
        ) {
            fprintf(stderr, "Texture catalog entry is too long: %s\n", line);
            continue;
        }

        TextureCatalogEntry* entry = &catalog[catalogCount++];
        memset(entry, 0, sizeof(*entry));
        memcpy(entry->asset.name, line, nameLength + 1);
        memcpy(entry->asset.path, assetRoot, rootLength);
        memcpy(entry->asset.path + rootLength, textureDirectory, directoryLength);
        memcpy(
            entry->asset.path + rootLength + directoryLength,
            line,
            nameLength + 1
        );
    }
    fclose(file);
    fprintf(stderr, "Texture catalog initialized (%d assets)\n", catalogCount);
    return catalogCount;
}

void TextureCatalogShutdown(void) {
    for(int index = 0; index < catalogCount; index++) {
        free(catalog[index].asset.pixels);
    }
    memset(catalog, 0, sizeof(catalog));
    catalogCount = 0;
}

int TextureCatalogGetCount(void) {
    return catalogCount;
}

const char* TextureCatalogGetName(int index) {
    if(index < 0 || index >= catalogCount) {
        return "NO ASSET";
    }
    return catalog[index].asset.name;
}

static int LoadTextureAsset(TextureCatalogEntry* entry) {
    if(entry == NULL || entry->loadAttempted) {
        return entry != NULL && entry->asset.pixels != NULL;
    }
    entry->loadAttempted = 1;

    SDL_Surface* source = SDL_LoadBMP(entry->asset.path);
    if(source == NULL) {
        fprintf(stderr, "Could not load texture %s: %s\n", entry->asset.path, SDL_GetError());
        return 0;
    }

    SDL_Surface* converted = SDL_ConvertSurfaceFormat(source, SDL_PIXELFORMAT_ARGB8888, 0);
    SDL_FreeSurface(source);
    if(converted == NULL) {
        fprintf(stderr, "Could not convert texture %s: %s\n", entry->asset.path, SDL_GetError());
        return 0;
    }

    if(
        converted->w <= 0 ||
        converted->h <= 0 ||
        (size_t)converted->w > SIZE_MAX / (size_t)converted->h
    ) {
        SDL_FreeSurface(converted);
        return 0;
    }
    size_t pixelCount = (size_t)converted->w * (size_t)converted->h;
    if(pixelCount > SIZE_MAX / sizeof(uint32_t)) {
        SDL_FreeSurface(converted);
        return 0;
    }

    uint32_t* pixels = malloc(pixelCount * sizeof(uint32_t));
    if(pixels == NULL) {
        SDL_FreeSurface(converted);
        return 0;
    }

    int locked = 0;
    if(SDL_MUSTLOCK(converted)) {
        if(SDL_LockSurface(converted) != 0) {
            fprintf(stderr, "Could not lock texture %s: %s\n", entry->asset.path, SDL_GetError());
            free(pixels);
            SDL_FreeSurface(converted);
            return 0;
        }
        locked = 1;
    }

    for(int y = 0; y < converted->h; y++) {
        const unsigned char* sourceRow =
            (const unsigned char*)converted->pixels + y * converted->pitch;
        memcpy(
            pixels + (size_t)y * (size_t)converted->w,
            sourceRow,
            (size_t)converted->w * sizeof(uint32_t)
        );
    }

    if(locked) {
        SDL_UnlockSurface(converted);
    }
    entry->asset.width = converted->w;
    entry->asset.height = converted->h;
    entry->asset.pixels = pixels;
    SDL_FreeSurface(converted);
    fprintf(
        stderr,
        "Loaded texture %s (%dx%d)\n",
        entry->asset.name,
        entry->asset.width,
        entry->asset.height
    );
    return 1;
}

TextureAsset* TextureCatalogGet(int index) {
    if(index < 0 || index >= catalogCount) {
        return NULL;
    }
    TextureCatalogEntry* entry = &catalog[index];
    return LoadTextureAsset(entry) ? &entry->asset : NULL;
}

static Vector3 UnpackColor(uint32_t pixel) {
    return (Vector3){
        (float)((pixel >> 16) & 0xFFu) / 255.0F,
        (float)((pixel >> 8) & 0xFFu) / 255.0F,
        (float)(pixel & 0xFFu) / 255.0F
    };
}

static Vector3 LerpColor(Vector3 first, Vector3 second, float amount) {
    return (Vector3){
        first.x + (second.x - first.x) * amount,
        first.y + (second.y - first.y) * amount,
        first.z + (second.z - first.z) * amount
    };
}

static int WrapIndex(int index, int extent) {
    int wrapped = index % extent;
    return wrapped < 0 ? wrapped + extent : wrapped;
}

Vector3 TextureSampleBilinear(const TextureAsset* texture, float u, float v) {
    if(texture == NULL || texture->pixels == NULL || texture->width <= 0 || texture->height <= 0) {
        return (Vector3){1.0F, 1.0F, 1.0F};
    }

    u -= floorf(u);
    v -= floorf(v);
    float x = u * (float)texture->width - 0.5F;
    float y = v * (float)texture->height - 0.5F;
    int sourceX = (int)floorf(x);
    int sourceY = (int)floorf(y);
    int x0 = WrapIndex(sourceX, texture->width);
    int y0 = WrapIndex(sourceY, texture->height);
    int x1 = x0 + 1 == texture->width ? 0 : x0 + 1;
    int y1 = y0 + 1 == texture->height ? 0 : y0 + 1;
    float tx = Clamp(x - floorf(x), 0.0F, 1.0F);
    float ty = Clamp(y - floorf(y), 0.0F, 1.0F);

    size_t topRow = (size_t)y0 * (size_t)texture->width;
    size_t bottomRow = (size_t)y1 * (size_t)texture->width;
    Vector3 topLeft = UnpackColor(texture->pixels[topRow + (size_t)x0]);
    Vector3 topRight = UnpackColor(texture->pixels[topRow + (size_t)x1]);
    Vector3 bottomLeft = UnpackColor(texture->pixels[bottomRow + (size_t)x0]);
    Vector3 bottomRight = UnpackColor(texture->pixels[bottomRow + (size_t)x1]);
    Vector3 top = LerpColor(topLeft, topRight, tx);
    Vector3 bottom = LerpColor(bottomLeft, bottomRight, tx);
    return LerpColor(top, bottom, ty);
}

void MaterialAssignTexture(Material* material, TextureAsset* texture) {
    if(material == NULL) {
        return;
    }
    material->texture = texture;
    material->textureEnabled = texture != NULL;
}

void MaterialClearTexture(Material* material) {
    MaterialAssignTexture(material, NULL);
}
