#pragma once

#include "math/Struct.h"

namespace Bonjin {

enum class Color : uint32_t {
    kWhite = 0xFFFFFFFF,
    kBlack = 0x000000FF,
    kRed = 0xFF0000FF,
    kGreen = 0x00FF00FF,
    kBlue = 0x0000FFFF,
    kYellow = 0xFFFF00FF,
    kCyan = 0x00FFFFFF,
    kMagenta = 0xFF00FFFF,
    kTransparent = 0x00000000,
    kFavorite = 0xDDA0DDFF,
};

// enum Color から Vector4 に変換するユーティリティ関数
inline Vector4 ToVector4(Color color) {
    uint32_t colorValue = static_cast<uint32_t>(color);

    float r = ((colorValue >> 24) & 0xFF) / 255.0f;
    float g = ((colorValue >> 16) & 0xFF) / 255.0f;
    float b = ((colorValue >> 8) & 0xFF) / 255.0f;
    float a = (colorValue & 0xFF) / 255.0f;

    return Vector4(r, g, b, a);
}

//imgui::comboで使うための配列
namespace ColorUtils {
    const std::vector<std::pair<const char*, Color>> ColorList = {
        {"White", Color::kWhite},
        {"Black", Color::kBlack},
        {"Red", Color::kRed},
        {"Green", Color::kGreen},
        {"Blue", Color::kBlue},
        {"Yellow", Color::kYellow},
        {"Cyan", Color::kCyan},
        {"Magenta", Color::kMagenta},
        {"Transparent", Color::kTransparent},
        {"Favorite (Light Purple)", Color::kFavorite},
    };
}

} // namespace Bonjin
