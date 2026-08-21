#ifndef TEXTURE_ASSETS_H
#define TEXTURE_ASSETS_H

#include "./abstract_data_types.h"

int TextureCatalogInitialize(const char* assetRoot);
void TextureCatalogShutdown(void);
int TextureCatalogGetCount(void);
const char* TextureCatalogGetName(int index);
TextureAsset* TextureCatalogGet(int index);
Vector3 TextureSampleBilinear(const TextureAsset* texture, float u, float v);
void MaterialAssignTexture(Material* material, TextureAsset* texture);
void MaterialClearTexture(Material* material);

#endif
