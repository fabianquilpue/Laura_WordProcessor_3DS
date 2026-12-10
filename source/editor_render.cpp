#include "editor_render.hpp"
#include "editor_document_config.hpp"
#include "text_utils.hpp"
#include <algorithm>
#include <cmath>
namespace laura_render {
constexpr u32 COLOR_BLANCO=0xffffffffu;
void drawHighlightSpan(float left,float right,float y,float height,u32 color,float depth)
{
    const float x0=std::round(left),x1=std::round(right);
    const float y0=std::round(y),y1=std::round(y+height);
    if(x1>x0 && y1>y0) C2D_DrawRectSolid(x0,y0,depth,x1-x0,y1-y0,color);
}

void drawTabMark(float x,float y,float width,u32 hint)
{
    const float cy=y+6.0f;
    const float end=x+std::min(width-2.0f,14.0f);

    if(end<=x+2.0f) return;

    C2D_DrawRectSolid(
        x,cy,0.30f,end-x,1.1f,hint
    );

    C2D_DrawRectSolid(
        end-3.0f,cy-2.0f,0.30f,1.1f,5.0f,hint
    );

    C2D_DrawRectSolid(
        end-3.0f,cy-2.0f,0.30f,3.0f,1.1f,hint
    );

    C2D_DrawRectSolid(
        end-3.0f,cy+2.0f,0.30f,3.0f,1.1f,hint
    );
}

void drawStyledLine(const LineSource& source,std::size_t start,std::size_t end,float x,float y,
                    float extraSpace,float lineHeight,const GlyphMetrics& metrics,bool clean)
{
    const float baselineY=y+metrics.ascent;
    const float underlineY=std::round(baselineY+1.0f);
    const float thickness=std::max(1.0f,std::round(metrics.ascent*0.055f));
    // Resolve visible colors once per glyph, reusing the contrast result
    // for adjacent glyphs with the same stored ink and visible background.
    // Never write these display-only colors back to characterStyles.
    struct GlyphRun { std::size_t p; float left,right; TextStyle style; u32 background; };
    std::vector<GlyphRun> glyphs;
    const bool dark=source.darkVisual();
    float left=x;
    u32 previousInk=0,previousBackground=0,previousVisibleInk=0;
    bool cached=false;
    for(std::size_t p=start;p<end;p=nextUTF8(source.document,p))
    {
        const auto ch=source.document.substr(p,nextUTF8(source.document,p)-p);
        TextStyle visual=source.getCharacterStyleAt(p);
        const float right=left+source.cachedGlyphWidth(visual,ch)+(ch==" "?extraSpace:0.0f);
        const u32 background=source.displayedGlyphBackground(p,visual,clean);
        if(dark)
        {
            if(!cached || previousInk!=visual.color || previousBackground!=background)
            {
                previousInk=visual.color;
                previousBackground=background;
                previousVisibleInk=source.visibleDocumentInk(visual.color,background);
                cached=true;
            }
            visual.color=previousVisibleInk;
        }
        glyphs.push_back({p,left,right,visual,background});
        left=right;
    }
    // Adjacent equal colors share integer pixel edges, including justified spaces.
    for(std::size_t i=0;i<glyphs.size();)
    {
        const u32 color=glyphs[i].background;
        std::size_t j=i+1;
        while(j<glyphs.size() && glyphs[j].background==color) ++j;
        if(color!=(dark?source.paper:COLOR_BLANCO))
            drawHighlightSpan(glyphs[i].left,glyphs[j-1].right,y,lineHeight,color,0.72f);
        i=j;
    }
    for(const auto& g:glyphs)
    {
        const auto ch=source.document.substr(g.p,nextUTF8(source.document,g.p)-g.p);
        if(ch=="\t")
        {
            if(!clean && source.showParagraphMarks) drawTabMark(g.left,y,g.right-g.left,source.hint);
            continue;
        }
        const float scale=TEXT_SCALE*(std::max(MIN_FONT_SIZE,std::min(MAX_FONT_SIZE,g.style.size))/12.0f);
        source.drawDocumentGlyph(g.style,ch,g.left,baselineY,scale,0.80f);
    }
    // Continuous underlines have a single position and thickness per visual line.
    for(std::size_t i=0;i<glyphs.size();)
    {
        if(!glyphs[i].style.underline) { ++i; continue; }
        const u32 color=glyphs[i].style.color;
        std::size_t j=i+1;
        while(j<glyphs.size() && glyphs[j].style.underline && glyphs[j].style.color==color) ++j;
        drawHighlightSpan(glyphs[i].left,glyphs[j-1].right,underlineY,thickness,color,0.85f);
        i=j;
    }
}
}
