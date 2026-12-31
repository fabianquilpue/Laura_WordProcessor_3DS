#pragma once
#include "text_style.hpp"
#include "character_styles.hpp"
#include <cstddef>
#include <map>
#include <string>
#include <utility>
#include <vector>

inline constexpr float TEXT_X = 43.0f, TEXT_Y = 29.0f;
inline constexpr float TEXT_SCALE = 0.48f, LINE_HEIGHT = 12.5f;
inline constexpr float INDENT_WIDTH = 12.0f;
inline constexpr float TEXT_WIDTH = 310.0f;
inline constexpr float TEXT_BOTTOM = 213.0f;

// Drawing only. Keep logical advances and hit testing at their original precision.
float documentGlyphX(const std::string& glyph,float points,float left,float right);

struct CursorSpan { float top,bottom; };
CursorSpan visibleCursorSpan(float lineY,float lineAscent,float cursorAscent,float height);

struct LayoutSource
{
    const std::string& document;
    const laura::CharacterStyles& characterStyles;
    std::size_t (*getParagraphStart)(std::size_t);
    int (*getParagraphIndent)(std::size_t);
    float (*getNumberedListMarkerWidth)(std::size_t);
    float (*getCharacterWidthAt)(std::size_t);
    float (*measureStyledRangeWidth)(std::size_t,std::size_t);
    int (*getParagraphAlignment)(std::size_t);
    bool reuseGlyphWidths=false;
};
struct GlyphMetrics { float ascent,descent; };
struct PrintGlyphMetrics { float advance,lineHeight; };
struct PrintLayoutSource
{
    const std::string& document;
    bool plainTextMode;
    std::size_t (*getParagraphEnd)(std::size_t);
    float (*getParagraphSpacing)(std::size_t);
    int (*getParagraphIndent)(std::size_t);
    int (*getParagraphListId)(std::size_t);
    int (*getParagraphTextStyle)(std::size_t);
    TextStyle (*getCharacterStyleAt)(std::size_t);
    PrintGlyphMetrics (*printGlyphMetrics)(const TextStyle&,const std::string&);
    const laura::CharacterStyles* styles=nullptr;
};
void appendVisualLines(const LayoutSource& source,std::size_t begin,std::size_t end,
                       std::vector<std::pair<std::size_t,std::size_t>>& lines,
                       bool& usesTypingStyle,void (*progress)()=nullptr);
float getAlignedLineX(const LayoutSource& source,std::size_t a,float lineWidth);
float getJustificationExtra(const LayoutSource& source,std::size_t a,std::size_t b,float lineWidth);
void countDocumentWordsAndCharacters(const std::string& document,std::size_t& words,std::size_t& characters,void (*progress)()=nullptr);
std::size_t countA4Pages(const PrintLayoutSource& source,void (*progress)()=nullptr);

// Returns count when advancing past the final screen.
std::size_t adjacentScreen(std::size_t first,std::size_t count,bool forward,float (*height)(std::size_t));
std::size_t firstLineForCursor(std::size_t first,std::size_t cursor,float (*height)(std::size_t));

// Move a variable-height viewport by a signed pixel distance. Positive is down.
bool scrollViewportPixels(std::size_t& first,float& offset,std::size_t count,float viewportHeight,
                          float delta,float (*lineHeight)(std::size_t));

// Paragraph starts index a flat sequence of printed line heights.
class PrintLayoutCache
{
    struct Paragraph { std::size_t start,line; };
    std::vector<Paragraph> paragraphs;
    std::vector<float> heights;
    void measure(const PrintLayoutSource&,std::size_t first,std::size_t last,void (*progress)());
public:
    void rebuild(const PrintLayoutSource&,void (*progress)()=nullptr);
    bool replace(const PrintLayoutSource&,std::size_t start,std::size_t oldEnd,std::size_t newEnd);
    std::size_t pages() const;
};

void countTextRange(const std::string&,std::size_t first,std::size_t last,
                    std::size_t& words,std::size_t& characters,void (*progress)()=nullptr);
