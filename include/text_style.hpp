#pragma once
#include <cstdint>

// Packed RGBA, matching Citro2D without a hardware dependency.
enum FontFamily { FONT_NATIVE,FONT_LIBERATION,FONT_MONO,FONT_LORA,FONT_SPECIAL,FONT_COUNT };
struct TextStyle
{
    bool bold = false;
    bool italic = false;
    bool underline = false;
    float size = 12.0f;
    std::uint32_t color = 0xff1e1e1eu;
    std::uint32_t background = 0xffffffffu;
    int family=FONT_LIBERATION;
};
