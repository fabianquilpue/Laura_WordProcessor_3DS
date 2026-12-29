#include "editor_layout.hpp"
#include "editor_document_config.hpp"
#include "text_utils.hpp"
#include <algorithm>

CursorSpan visibleCursorSpan(float lineY,float lineAscent,float cursorAscent,float height)
{
    // Subtract ascents first so matching metrics leave the first row exactly at TEXT_Y.
    const float top=lineY+std::max(0.0f,lineAscent-cursorAscent);
    return {std::max(TEXT_Y,top),std::min(TEXT_BOTTOM,top+height)};
}

void appendVisualLines(const LayoutSource& source,std::size_t begin,std::size_t end,
                       std::vector<std::pair<std::size_t,std::size_t>>& lines,
                       bool& usesTypingStyle,void (*progress)())
{
    std::size_t start=begin,p=begin,lastBreak=std::string::npos;
    float lineWidth=0.0f;
    float availableWidth=0.0f;
    bool paragraphWidthDirty=true;

    unsigned work=0;
    while(p<end)
    {
        if(progress && (++work%1024)==0) progress();
        if(isSeparator(source.document[p]))
        {
            lines.push_back({start,p});
            if(source.document[p]!='\v') paragraphWidthDirty=true;
            ++p;
            start=p;
            lineWidth=0.0f;
            lastBreak=std::string::npos;
            continue;
        }

        if(paragraphWidthDirty)
        {
            const std::size_t paragraphStart=source.getParagraphStart(start);
            availableWidth=std::max(40.0f,
                TEXT_WIDTH-source.getParagraphIndent(start)*INDENT_WIDTH-
                source.getNumberedListMarkerWidth(paragraphStart));
            paragraphWidthDirty=false;
        }
        if(!usesTypingStyle)
        {
            usesTypingStyle=source.characterStyles.find(source.document,p)==nullptr;
        }
        const float charWidth=source.getCharacterWidthAt(p);

        if(p>start && lineWidth+charWidth>availableWidth)
        {
            if(lastBreak!=std::string::npos && lastBreak>start)
            {
                lines.push_back({start,lastBreak});
                start=lastBreak;
                lineWidth=source.measureStyledRangeWidth(start,p);
            }
            else
            {
                lines.push_back({start,p});
                start=p;
                lineWidth=0.0f;
            }
            lastBreak=std::string::npos;
        }

        lineWidth+=charWidth;
        const std::size_t next=nextUTF8(source.document,p);
        if(next-p==1 && (source.document[p]==' ' || source.document[p]=='\t')) lastBreak=next;
        p=next;
    }

    lines.push_back({start,end});
}

float getAlignedLineX(const LayoutSource& source,std::size_t a,float lineWidth)
{
    const float baseX=TEXT_X+source.getParagraphIndent(a)*INDENT_WIDTH;
    const float markerWidth=source.getNumberedListMarkerWidth(a);
    const float contentX=baseX+markerWidth;
    const float contentWidth=std::max(40.0f,TEXT_WIDTH-markerWidth);
    const int alignment=source.getParagraphAlignment(a);
    if(alignment==1) return contentX+std::max(0.0f,contentWidth-lineWidth);
    if(alignment==2) return contentX+std::max(0.0f,(contentWidth-lineWidth)*0.5f);
    return contentX;
}

float getJustificationExtra(const LayoutSource& source,std::size_t a,std::size_t b,float lineWidth)
{
    if(source.getParagraphAlignment(a)!=3)
        return 0.0f;

    const bool isLastLine=(b>=source.document.size() || isSeparator(source.document[b]));

    if(isLastLine)
        return 0.0f;

    std::size_t spaces=0;

    for(std::size_t p=a;p<b;)
    {
        const std::size_t q=nextUTF8(source.document,p);

        if(q==p+1 && source.document[p]==' ')
            ++spaces;

        p=q;
    }

    const float availableWidth=std::max(40.0f,TEXT_WIDTH-source.getNumberedListMarkerWidth(a));
    if(!spaces || lineWidth>=availableWidth) return 0.0f;
    return (availableWidth-lineWidth)/spaces;
}

void countDocumentWordsAndCharacters(const std::string& document,std::size_t& words,std::size_t& characters,void (*progress)())
{
    words=characters=0;
    bool inside=false;
    for(std::size_t p=0;p<document.size();)
    {
        if(progress && (characters%8192)==0) progress();
        const std::size_t q=nextUTF8(document,p);
        // Preserve the original UTF-8 grouping and whitespace definition.
        const char ch=document[p];
        const bool space=q-p==1 && (ch==' ' || ch=='\t' || isSeparator(ch));
        if(!space && !inside) ++words;
        inside=!space;
        ++characters;
        p=q;
    }
}

std::size_t countA4Pages(const PrintLayoutSource& source,void (*progress)())
{
    constexpr float pointsPerMm=72.0f/25.4f;
    constexpr float usableWidth=210.0f*pointsPerMm-144.0f;
    constexpr float usableHeight=297.0f*pointsPerMm-144.0f;
    unsigned work=0;
    std::size_t pages=1;
    float usedHeight=0.0f;
    auto addLine=[&](float height)
    {
        if(usedHeight>0.0f && usedHeight+height>usableHeight)
        {
            ++pages;
            usedHeight=0.0f;
        }
        usedHeight+=height;
    };
    for(std::size_t paragraph=0;paragraph<=source.document.size();)
    {
        if(progress && (++work%1024)==0) progress();
        const auto end=source.getParagraphEnd(paragraph);
        const float spacing=source.getParagraphSpacing(paragraph);
        const float width=std::max(40.0f,usableWidth-12.0f*source.getParagraphIndent(paragraph)-
            (source.getParagraphListId(paragraph)>0?18.0f:0.0f));
        TextStyle defaultStyle;
        defaultStyle.size=paragraphStylePreset(source.getParagraphTextStyle(paragraph)).size;
        if(source.plainTextMode) defaultStyle=TextStyle{};
        else if(paragraph<end) defaultStyle=source.getCharacterStyleAt(paragraph);
        const float emptyHeight=source.printGlyphMetrics(defaultStyle,"M").lineHeight;
        std::size_t p=paragraph;
        bool needsEmptyLine=true;
        while(p<end)
        {
            const std::size_t start=p;
            std::size_t lastBreak=std::string::npos;
            float lineWidth=0.0f,lineHeight=0.0f,breakHeight=0.0f;
            while(p<end && source.document[p]!='\v')
            {
                if(progress && (++work%1024)==0) progress();
                const auto next=nextUTF8(source.document,p);
                const auto glyph=source.document.substr(p,next-p);
                const auto metrics=source.printGlyphMetrics(source.plainTextMode?TextStyle{}:source.getCharacterStyleAt(p),glyph);
                if(p>start && lineWidth+metrics.advance>width)
                {
                    if(lastBreak!=std::string::npos)
                    {
                        p=lastBreak;
                        lineHeight=breakHeight;
                    }
                    break;
                }
                lineWidth+=metrics.advance;
                lineHeight=std::max(lineHeight,metrics.lineHeight);
                p=next;
                if(glyph==" " || glyph=="\t")
                {
                    lastBreak=p;
                    breakHeight=lineHeight;
                }
            }
            addLine((lineHeight>0.0f?lineHeight:emptyHeight)*spacing);
            needsEmptyLine=false;
            if(p<end && source.document[p]=='\v')
            {
                ++p;
                needsEmptyLine=true;
            }
        }
        if(needsEmptyLine && !(paragraph==end && end<source.document.size() && source.document[end]=='\f'))
            addLine(emptyHeight*spacing);
        if(end>=source.document.size()) break;
        if(source.document[end]=='\f')
        {
            ++pages;
            usedHeight=0.0f;
        }
        paragraph=end+1;
    }
    return pages;
}


std::size_t firstLineForCursor(std::size_t first,std::size_t cursor,float (*height)(std::size_t))
{
    // Preserve forward rounding at the bottom edge. Stop at the first overflow
    // instead of measuring the whole distance to a far-away cursor each time.
    while(first<cursor)
    {
        float y=TEXT_Y;
        for(auto i=first;i<=cursor;++i)
        {
            y+=height(i);
            if(y>TEXT_BOTTOM) break;
            if(i==cursor) return first;
        }
        ++first;
    }
    return cursor;
}

bool scrollViewportPixels(std::size_t& first,float& offset,std::size_t count,float viewportHeight,
                          float delta,float (*lineHeight)(std::size_t))
{
    if(!count || viewportHeight<=0.0f || delta==0.0f) return false;
    const auto originalFirst=first;
    const float originalOffset=offset;
    first=std::min(first,count-1);
    const auto height=[&](std::size_t i){return std::max(0.01f,lineHeight(i));};
    offset=std::max(0.0f,std::min(offset,height(first)-0.001f));
    if(delta<0.0f)
    {
        offset+=delta;
        while(offset<0.0f && first>0) { --first; offset+=height(first); }
        offset=std::max(0.0f,offset);
    }
    else
    {
        // Compute the last legal viewport by walking only the visible suffix.
        std::size_t last=count-1;
        float tail=height(last);
        while(last>0 && tail<viewportHeight) { --last; tail+=height(last); }
        const float lastOffset=std::max(0.0f,tail-viewportHeight);
        // Cursor-following mode may start below this bound. Never jump
        // backwards when the user requests downward movement.
        if(first<last || (first==last && offset<lastOffset))
        {
            offset+=delta;
            while(first<last && offset>=height(first))
            {
                offset-=height(first);
                ++first;
            }
            if(first==last) offset=std::min(offset,lastOffset);
        }
    }
    return first!=originalFirst || offset!=originalOffset;
}
