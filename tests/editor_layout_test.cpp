#include "editor_layout.hpp"
#include "text_utils.hpp"
#include <cassert>
#include <cmath>
namespace {
std::size_t start(std::size_t) { return 0; }
std::size_t end(std::size_t) { return 5; }
int zero(std::size_t) { return 0; }
int right(std::size_t) { return 1; }
int justify(std::size_t) { return 3; }
float marker(std::size_t) { return 0; }
float width(std::size_t) { return 100; }
float range(std::size_t a,std::size_t b) { return 100.0f*(b-a); }
float spacing(std::size_t) { return 1.0f; }
TextStyle style(std::size_t) { return {}; }
PrintGlyphMetrics print(const TextStyle&,const std::string&) { return {10.0f,12.0f}; }
float lineHeight(std::size_t i) { const float h[]={10,20,30,40}; return h[i]; }
int measurements=0;
float uniform(std::size_t) { ++measurements; return 12.5f; }
float varied(std::size_t i) { return 10.25f+(i%7)*3.1f; }
float tallLine(std::size_t) { return 100; }
}
static std::string edited;
static std::size_t paragraphEnd(std::size_t p)
{
    return std::min(edited.size(),edited.find_first_of("\n\f",p));
}

static void testIncrementalLayout()
{
    edited=std::string(3000,'a')+"\nuno dos\n"+std::string(3000,'b')+"\n";
    const PrintLayoutSource paper{edited,false,paragraphEnd,spacing,zero,zero,zero,style,
        [](const TextStyle& t,const std::string& g){ ++measurements; return print(t,g); }};
    PrintLayoutCache cache;
    cache.rebuild(paper);
    std::size_t words,chars;
    countDocumentWordsAndCharacters(edited,words,chars);
    auto edit=[&](std::size_t pos,std::size_t removed,const std::string& added)
    {
        const auto first=pos?edited.find_last_of("\n\f",pos-1)+1:0;
        const auto end=paragraphEnd(pos+removed);
        std::size_t w,c;
        countTextRange(edited,first,end,w,c);
        words-=w; chars-=c;
        edited.replace(pos,removed,added);
        const auto last=end-removed+added.size();
        measurements=0;
        assert(cache.replace(paper,first,end,last));
        if(last-first<50) assert(measurements<100);
        assert(cache.pages()==countA4Pages(paper));
        countTextRange(edited,first,last,w,c);
        words+=w; chars+=c;
        countDocumentWordsAndCharacters(edited,w,c);
        assert(words==w && chars==c);
    };
    edit(3004,1,"á");
    edit(3004,2,"\f\f\n\v");
    edit(3004,4," ");
    edit(edited.size(),0,"fin\n");
    edit(0,0,"\n");
    edit(0,1,"");
    edit(3000,1,"");
    edit(0,edited.size(),"");
    edit(0,0,"\f\f");
    assert(cache.pages()==3);
}

int main()
{
    testIncrementalLayout();
    for(int step=0;step<256;++step)
    {
        const float left=43.f+step/256.f;
        for(float size:{8.f,9.f,10.f,11.f,11.5f})
        {
            const float right=left+size*0.27f;
            const float x=documentGlyphX("l",size,left,right);
            const float center=x+(right-left)*0.5f;
            assert(std::fabs(center-std::floor(center)-0.5f)<0.00001f);
            assert(std::fabs(x-left)<=0.50001f);
            assert(documentGlyphX("I",size,left,right)==left);
            assert(documentGlyphX("1",size,left,right)==left);
            assert(documentGlyphX("l",12,left,right)==left);
        }
    }
    for(int size=8;size<=48;++size)
    {
        const float ascent=30.0f*TEXT_SCALE*(size/12.0f)*0.8f;
        const auto first=visibleCursorSpan(TEXT_Y,ascent,ascent,15);
        assert(first.top==TEXT_Y && first.bottom==TEXT_Y+15);
    }
    const auto partial=visibleCursorSpan(TEXT_Y-4,12,12,15);
    assert(partial.top==TEXT_Y && partial.bottom==TEXT_Y+11);
    const auto mixed=visibleCursorSpan(TEXT_Y,18,11,15);
    assert(mixed.top==TEXT_Y+7);
    const auto bottom=visibleCursorSpan(TEXT_BOTTOM-3,12,12,15);
    assert(bottom.bottom-bottom.top==3);
    const auto hidden=visibleCursorSpan(TEXT_Y-16,12,12,15);
    assert(hidden.bottom<=hidden.top);
    for(std::size_t first=0;first<35;++first)
        for(std::size_t cursor=0;cursor<35;++cursor)
        {
            auto expected=first<cursor?first:cursor;
            while(expected<cursor)
            {
                float y=TEXT_Y;
                for(auto i=expected;i<cursor;++i) y+=varied(i);
                if(y+varied(cursor)<=TEXT_BOTTOM) break;
                ++expected;
            }
            assert(firstLineForCursor(first,cursor,varied)==expected);
        }
    measurements=0;
    assert(firstLineForCursor(0,999,uniform)==986);
    assert(measurements==15);
    measurements=0;
    assert(adjacentScreen(0,0,true,uniform)==0);
    assert(adjacentScreen(0,50000,false,uniform)==0);
    assert(adjacentScreen(0,50000,true,uniform)==14);
    assert(adjacentScreen(14,50000,false,uniform)==0);
    assert(adjacentScreen(49994,50000,true,uniform)==50000);
    assert(adjacentScreen(40000,50000,true,uniform)==40014);
    assert(adjacentScreen(40014,50000,false,uniform)==40000);
    assert(measurements<=66);
    assert(adjacentScreen(1,3,true,tallLine)==2);
    assert(adjacentScreen(2,3,false,tallLine)==1);
    auto oversized=[](std::size_t){ return 200.0f; };
    assert(adjacentScreen(0,3,true,oversized)==1);
    assert(adjacentScreen(1,3,false,oversized)==0);
    for(std::size_t top=0;top<100;++top)
    {
        auto next=top;
        float y=TEXT_Y;
        while(next<100 && y+varied(next)<=TEXT_BOTTOM) y+=varied(next++);
        assert(adjacentScreen(top,100,true,varied)==next);
        if(top) assert(adjacentScreen(top,100,false,varied)<top);
    }
    std::string text="ab cd";
    laura::CharacterStyles styles;
    const LayoutSource source{text,styles,start,zero,marker,width,range,right};
    std::vector<std::pair<std::size_t,std::size_t>> lines;
    bool implicit=false;
    appendVisualLines(source,0,text.size(),lines,implicit);
    assert(lines.size()==2 && lines[0].first==0 && lines[0].second==3 && lines[1].first==3 && lines[1].second==5);
    assert(implicit);
    assert(getAlignedLineX(source,0,100)==253.0f);
    const LayoutSource justified{text,styles,start,zero,marker,width,range,justify};
    assert(getJustificationExtra(justified,0,3,300)==10.0f);
    assert(getJustificationExtra(justified,0,5,300)==0.0f);
    std::size_t words=0,characters=0;
    countDocumentWordsAndCharacters("año\tfin\n",words,characters);
    assert(words==2 && characters==8);
    const PrintLayoutSource printable{text,false,end,spacing,zero,zero,zero,style,print};
    assert(countA4Pages(printable)==1);
    {
        static int ticks=0;
        const auto pulse=[](){ ++ticks; };
        const std::string large(20000,'a');
        const LayoutSource screen{large,styles,start,zero,marker,width,range,zero};
        decltype(lines) expected,actual;
        bool a=false,b=false;
        appendVisualLines(screen,0,large.size(),expected,a);
        appendVisualLines(screen,0,large.size(),actual,b,pulse);
        assert(ticks>1 && expected==actual && a==b);
        ticks=0;
        countDocumentWordsAndCharacters(large,words,characters,pulse);
        assert(ticks>1 && words==1 && characters==large.size());
        ticks=0;
        const PrintLayoutSource paper{large,false,[](std::size_t){return std::size_t{20000};},spacing,zero,zero,zero,style,print};
        assert(countA4Pages(paper,pulse)==countA4Pages(paper) && ticks>1);
    }
    {
        static std::string body;
        for(int i=0;i<300;++i) body+="año azul ééé abc ";
        static laura::CharacterStyles rich;
        TextStyle bold; bold.bold=true;
        rich.transform(body,0,body.size(),TextStyle{},true,[](TextStyle&){});
        rich.transform(body,body.size()/3,2*body.size()/3,bold,true,[](TextStyle& st){ st.bold=true; });
        const auto lookup=[](std::size_t p){ return *rich.find(body,p); };
        const auto advance=[](std::size_t p){ ++measurements; return rich.find(body,p)->bold?13.f:7.f; };
        const auto rangeWidth=[](std::size_t a,std::size_t b){
            float total=0;
            for(;a<b;a=nextUTF8(body,a)) total+=rich.find(body,a)->bold?13.f:7.f;
            return total;
        };
        LayoutSource screen{body,rich,start,zero,marker,advance,rangeWidth,zero};
        decltype(lines) expected,actual;
        bool a=false,b=false;
        appendVisualLines(screen,0,body.size(),expected,a);
        screen.reuseGlyphWidths=true;
        measurements=0;
        appendVisualLines(screen,0,body.size(),actual,b);
        assert(expected==actual && !a && !b && measurements<80);
        PrintLayoutSource paper{body,false,[](std::size_t){return body.size();},spacing,zero,zero,zero,lookup,
            [](const TextStyle& st,const std::string&){ ++measurements; return PrintGlyphMetrics{st.bold?13.f:7.f,20.f}; }};
        const auto pages=countA4Pages(paper);
        paper.styles=&rich;
        measurements=0;
        assert(countA4Pages(paper)==pages && measurements<80);
    }
    std::size_t first=0; float offset=0;
    assert(scrollViewportPixels(first,offset,4,50,4,lineHeight));
    assert(first==0 && offset==4);
    assert(scrollViewportPixels(first,offset,4,50,11,lineHeight));
    assert(first==1 && offset==5);
    assert(scrollViewportPixels(first,offset,4,50,100,lineHeight));
    assert(first==2 && offset==20);
    assert(!scrollViewportPixels(first,offset,4,50,5,lineHeight));
    assert(scrollViewportPixels(first,offset,4,50,-25,lineHeight));
    assert(first==1 && offset==15);
    assert(scrollViewportPixels(first,offset,4,50,-100,lineHeight));
    assert(first==0 && offset==0);
    assert(!scrollViewportPixels(first,offset,2,50,10,lineHeight));
    assert(scrollViewportPixels(first,offset,1,50,100,tallLine));
    assert(first==0 && offset==50);
    assert(!scrollViewportPixels(first,offset,1,50,5,tallLine));
}
