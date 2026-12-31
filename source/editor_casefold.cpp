#include "editor_casefold.hpp"
#include <algorithm>
#include <cctype>
#include <cstdint>

std::string foldSearchText(const std::string& value)
{
    std::string folded=value;
    for(std::size_t i=0;i<folded.size();)
    {
        const unsigned char lead=static_cast<unsigned char>(folded[i]);
        if(lead<0x80) { folded[i]=static_cast<char>(std::tolower(lead)); ++i; }
        else if((lead&0xE0)==0xC0 && i+1<folded.size())
        {
            const unsigned char trail=static_cast<unsigned char>(folded[i+1]);
            std::uint32_t cp=((lead&0x1F)<<6)|(trail&0x3F);
            if((cp>=0x00C0 && cp<=0x00D6) || (cp>=0x00D8 && cp<=0x00DE)) cp+=0x20;
            folded[i]=static_cast<char>(0xC0|(cp>>6)); folded[i+1]=static_cast<char>(0x80|(cp&0x3F)); i+=2;
        }
        else if((lead&0xF0)==0xE0) i=std::min(folded.size(),i+3);
        else if((lead&0xF8)==0xF0) i=std::min(folded.size(),i+4);
        else ++i;
    }
    return folded;
}

std::string foldBrowserName(std::string name)
{
    std::transform(name.begin(),name.end(),name.begin(),[](unsigned char c){return static_cast<char>(std::tolower(c));});
    return name;
}
