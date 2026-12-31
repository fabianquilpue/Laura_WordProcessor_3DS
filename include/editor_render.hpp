#pragma once
#include "editor_layout.hpp"
#include <citro2d.h>
namespace laura_render {
struct LineSource
{
    const std::string& document;
    bool showParagraphMarks;
    bool (*darkVisual)();
    TextStyle (*getCharacterStyleAt)(std::size_t);
    float (*cachedGlyphWidth)(const TextStyle&,const std::string&);
    u32 (*displayedGlyphBackground)(std::size_t,const TextStyle&,bool);
    u32 (*visibleDocumentInk)(u32,u32);
    void (*drawDocumentGlyph)(const TextStyle&,const std::string&,float,float,float,float);
    u32 paper,hint;
};
void drawHighlightSpan(float left,float right,float y,float height,u32 color,float depth);
void drawTabMark(float x,float y,float width,u32 hint);
void invalidateLines();
void drawStyledLine(const LineSource& source,std::size_t line,const TextStyle& fallback,
                    std::size_t start,std::size_t end,float x,float y,
                    float extraSpace,float lineHeight,const GlyphMetrics& metrics,bool clean);
}
