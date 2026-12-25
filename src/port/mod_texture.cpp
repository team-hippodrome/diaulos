// The mods' pictures as libultraship texture resources (TextureOf, mod_model.h).
#include "mod_model.h"

#include <fast/resource/type/Texture.h>
#include <libultraship/libultraship.h>
#include <ship/resource/ResourceManager.h>

#include <memory>
#include <string>

namespace Mods {

const char* TextureOf(const Image& image) {
    if (image.resource != nullptr) return image.resource;
    static int count = 0; // (one thread draws)
    // Never freed: display lists hold the address. Fast3D knows a name from texels by the first seven characters.
    const std::string& name = *new std::string("__OTR__diaulos/mod-texture/" + std::to_string(count++));
    const std::string path = name.substr(7);
    auto init = std::make_shared<Ship::ResourceInitData>();
    init->Identifier = { path, 0, nullptr };
    auto texture = std::make_shared<Fast::Texture>(init);
    texture->Type = Fast::TextureType::RGBA32bpp;
    texture->Width = (uint16_t)image.width;
    texture->Height = (uint16_t)image.height;
    texture->ImageDataSize = (uint32_t)image.rgba.size();
    texture->ImageData = const_cast<uint8_t*>(image.rgba.data());
    texture->mImageBuffer = std::make_shared<std::vector<char>>(); // (the texels are not the resource's to free)
    ResourceGetResourceManager()->CacheExternalResource(path, texture);
    return image.resource = name.c_str();
}

} // namespace Mods
