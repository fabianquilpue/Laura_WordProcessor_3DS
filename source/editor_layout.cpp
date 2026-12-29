#include "editor_layout.hpp"
#include "editor_document_config.hpp"
#include "text_utils.hpp"
#include <algorithm>
#include <cmath>

namespace {
// A single pass has a constant fallback font. Cache common Latin glyphs by
// shape and size. Pointers into style runs never outlive this layout pass.
template<class Metric>
class PassMetrics
{
    struct Entry { const TextStyle* style=nullptr; Metric value{}; bool valid=false; };
    std::vector<Entry> entries;
    const laura::FormatRuns* spans=nullptr;
    std::size_t index=0;
public:
    PassMetrics(const laura::CharacterStyles* styles,std::size_t first,std::size_t last)
    {
        if(styles && !styles->usesLegacyKeys() && last-first>=1024)
        {
            spans=&styles->spans();
            index=spans->firstAffected(first);
            entries.resize(256);
        }
    }
    template<class Measure>
    Metric get(const std::string& text,std::size_t p,std::size_t next,bool& implicit,Measure measure)
    {
        const auto& runs=spans->runs();
        // A4 wrapping can revisit the word following a space.
        while(index && runs[index-1].end>p) --index;
        while(index<runs.size() && runs[index].end<=p) ++index;
        const auto* style=index<runs.size() && runs[index].begin<=p?&runs[index].style:nullptr;
        if(!style) implicit=true;
        unsigned key=static_cast<unsigned char>(text[p]);
        if(next-p==2 && (key==194 || key==195))
            key=(key-192)*64+(static_cast<unsigned char>(text[p+1])&63);
        else if(next-p!=1 || key>=128) return measure();
        auto& entry=entries[key];
        const auto* old=entry.style;
        if(!entry.valid || (old!=style && (!style || !old || old->family!=style->family ||
           old->size!=style->size || old->bold!=style->bold || old->italic!=style->italic)))
        {
            entry.value=measure();
            entry.valid=true;
        }
        entry.style=style;
        return entry.value;
    }
    bool active() const { return spans!=nullptr; }
};
}

float documentGlyphX(const std::string& glyph,float points,float left,float right)
{
    // At small sizes the thin vertical stroke can fall between pixel centres.
    if(points>=12.0f || glyph!="l" || right<=left) return left;
    const float halfWidth=(right-left)*0.5f;
    return std::floor(left+halfWidth)+0.5f-halfWidth;
}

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
    float lineWidth=0.0f,wordWidth=0.0f;
    PassMetrics<float> widths(source.reuseGlyphWidths?&source.characterStyles:nullptr,begin,end);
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
        if(!widths.active() && !usesTypingStyle)
        {
            usesTypingStyle=source.characterStyles.find(source.document,p)==nullptr;
        }
        const std::size_t next=nextUTF8(source.document,p);
        const float charWidth=widths.active()?widths.get(source.document,p,next,usesTypingStyle,
            [&](){ return source.getCharacterWidthAt(p); }):source.getCharacterWidthAt(p);

        if(p>start && lineWidth+charWidth>availableWidth)
        {
            if(lastBreak!=std::string::npos && lastBreak>start)
            {
                lines.push_back({start,lastBreak});
                start=lastBreak;
                lineWidth=source.reuseGlyphWidths?wordWidth:source.measureStyledRangeWidth(start,p);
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
        if(next-p==1 && (source.document[p]==' ' || source.document[p]=='\t'))
        {
            lastBreak=next;
            wordWidth=0.0f;
        }
        else if(lastBreak!=std::string::npos) wordWidth+=charWidth;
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
    countTextRange(document,0,document.size(),words,characters,progress);
}

void countTextRange(const std::string& document,std::size_t first,std::size_t last,
                    std::size_t& words,std::size_t& characters,void (*progress)())
{
    words=characters=0;
    bool inside=false;
    for(std::size_t p=first;p<last;)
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
    PrintLayoutCache cache;
    cache.rebuild(source,progress);
    return cache.pages();
}

void PrintLayoutCache::rebuild(const PrintLayoutSource& source,void (*progress)())
{
    paragraphs.clear();
    heights.clear();
    measure(source,0,source.document.size(),progress);
}

bool PrintLayoutCache::replace(const PrintLayoutSource& source,std::size_t start,
                               std::size_t oldEnd,std::size_t newEnd)
{
    if(start>oldEnd || start>newEnd || newEnd>source.document.size()) return false;
    const auto first=std::lower_bound(paragraphs.begin(),paragraphs.end(),start,
        [](const Paragraph& p,std::size_t pos){ return p.start<pos; });
    if(first==paragraphs.end() || first->start!=start) return false;
    auto last=first;
    while(last!=paragraphs.end() && last->start<=oldEnd) ++last;
    if(last==paragraphs.end()?newEnd!=source.document.size():last->start!=oldEnd+1) return false;

    PrintLayoutCache part;
    part.measure(source,start,newEnd,nullptr);
    const auto begin=first->line, end=last==paragraphs.end()?heights.size():last->line;
    for(auto& p:part.paragraphs) p.line+=begin;
    for(auto it=last;it!=paragraphs.end();++it)
    {
        it->start=it->start-oldEnd+newEnd;
        it->line=it->line-end+begin+part.heights.size();
    }
    auto splice=[](auto& dest,auto a,auto b,const auto& replacement)
    {
        if(static_cast<std::size_t>(b-a)==replacement.size())
            std::copy(replacement.begin(),replacement.end(),a);
        else
            dest.insert(dest.erase(a,b),replacement.begin(),replacement.end());
    };
    splice(heights,heights.begin()+begin,heights.begin()+end,part.heights);
    splice(paragraphs,first,last,part.paragraphs);
    return true;
}

std::size_t PrintLayoutCache::pages() const
{
    constexpr float usableHeight=297.0f*(72.0f/25.4f)-144.0f;
    std::size_t pages=1;
    float used=0;
    for(float height:heights)
    {
        // Negative entries represent explicit page breaks, including consecutive ones.
        if(height<0 || (used>0 && used+height>usableHeight))
        {
            ++pages;
            used=0;
        }
        if(height>=0) used+=height;
    }
    return pages;
}

void PrintLayoutCache::measure(const PrintLayoutSource& source,std::size_t first,
                               std::size_t last,void (*progress)())
{
    constexpr float usableWidth=210.0f*(72.0f/25.4f)-144.0f;
    unsigned work=0;
    PassMetrics<PrintGlyphMetrics> cache(source.styles,first,last);
    bool implicit=false;
    for(std::size_t paragraph=first;paragraph<=last;)
    {
        paragraphs.push_back({paragraph,heights.size()});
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
                const auto measure=[&](){
                    return source.printGlyphMetrics(source.plainTextMode?TextStyle{}:source.getCharacterStyleAt(p),
                        source.document.substr(p,next-p));
                };
                const auto metrics=cache.active()?cache.get(source.document,p,next,implicit,measure):measure();
                const bool space=next-p==1 && (source.document[p]==' ' || source.document[p]=='\t');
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
                if(space)
                {
                    lastBreak=p;
                    breakHeight=lineHeight;
                }
            }
            heights.push_back((lineHeight>0.0f?lineHeight:emptyHeight)*spacing);
            needsEmptyLine=false;
            if(p<end && source.document[p]=='\v')
            {
                ++p;
                needsEmptyLine=true;
            }
        }
        if(needsEmptyLine && !(paragraph==end && end<source.document.size() && source.document[end]=='\f'))
            heights.push_back(emptyHeight*spacing);
        if(end>=source.document.size()) break;
        if(source.document[end]=='\f') heights.push_back(-1.0f);
        paragraph=end+1;
    }
}

std::size_t firstLineForCursor(std::size_t first,std::size_t cursor,float (*height)(std::size_t))
{
    if(first>=cursor) return cursor;
    // Even at the minimum supported spacing (0.5), at most one screen can fit.
    // Read each height once, adding in drawing order to preserve float rounding.
    constexpr std::size_t capacity=1+static_cast<std::size_t>((TEXT_BOTTOM-TEXT_Y)/(LINE_HEIGHT*0.5f));
    float heights[capacity];
    heights[0]=height(cursor);
    std::size_t top=cursor;
    while(top>first && cursor-top+1<capacity)
    {
        const auto n=cursor-top+1;
        heights[n]=height(top-1);
        float y=TEXT_Y;
        for(auto i=n+1;i>0;--i) y+=heights[i-1];
        if(y>TEXT_BOTTOM) break;
        --top;
    }
    return top;
}

std::size_t adjacentScreen(std::size_t first,std::size_t count,bool forward,float (*height)(std::size_t))
{
    if(!count) return 0;
    first=std::min(first,count-1);
    if(!forward) return first?firstLineForCursor(0,first-1,height):0;

    // The renderer always shows the first line, even when it is oversized.
    float y=TEXT_Y+height(first);
    auto next=first+1;
    while(next<count && y<TEXT_BOTTOM)
    {
        y+=height(next);
        if(y>TEXT_BOTTOM) break;
        ++next;
    }
    return next;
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
