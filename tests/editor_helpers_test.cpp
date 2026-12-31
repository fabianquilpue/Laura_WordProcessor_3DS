#include "editor_lists.hpp"
#include "editor_text_io.hpp"
#include "editor_casefold.hpp"
#include <cassert>
#include <string>

int main()
{
    for(int style=1;style<=9;++style)
        for(int n=1;n<=100;++n)
            assert(plainMarkerOrdinal(listMarker(style,n),style)==(style<=2?1:n));
    assert(listMarker(5,27)=="AA.");
    assert(listMarker(8,49)=="XLIX.");
    assert(plainMarkerOrdinal("IIII.",8)==0);
    static int pulses=0;
    assert(foldSearchText(std::string(8192,'A'),[](){ ++pulses; })==std::string(8192,'a'));
    assert(pulses==2);
    const std::string longText=std::string(16383,'x')+"año"+std::string(33000,'x')+"fin";
    assert(findSearchTerm(longText,"año",0,nullptr)==16383);
    assert(findSearchTerm(longText,"fin",1,[](){ ++pulses; })==longText.size()-3);
    assert(pulses>2);
    assert(findSearchTerm(longText,"año",16384,nullptr)==std::string::npos);
    assert(foldSearchText("ÁÉÍÓÚ Ñ ABC")=="áéíóú ñ abc");
    assert(foldBrowserName("Test.RTF")=="test.rtf");
    assert(rtfEscapeText("á")=="\\u225?");
    assert(rtfEscapeText("\t\v\f\n")=="\\tab \\line \\page \\par\n");
    std::string out;
    appendCp1252(out,0x80);
    appendUtf8(out,0x1F600);
    assert(out=="€😀");
    assert(parsePlainDocument("\xef\xbb\xbf" "a\r\nb\rc\f",out));
    assert(out=="a\nb\nc\n");
    assert(!parsePlainDocument(std::string("\xc0\x80",2),out));
    assert(readRtfListStyles("").empty());
}
