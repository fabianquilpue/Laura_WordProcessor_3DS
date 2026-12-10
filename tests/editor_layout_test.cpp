#include "editor_layout.hpp"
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
}
int main()
{
    std::string text="ab cd";
    std::map<std::size_t,TextStyle> styles;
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
}
