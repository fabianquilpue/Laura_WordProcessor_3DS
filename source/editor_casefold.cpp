#include "editor_casefold.hpp"
#include <algorithm>
#include <cctype>
#include <cstdint>

std::string foldSearchText(const std::string& value,void (*progress)())
{
    std::string folded=value;
    unsigned work=0;
    for(std::size_t i=0;i<folded.size();)
    {
        if(progress && ++work%4096==0) progress();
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

// Bound the time between progress checks even when matches are far apart.
std::size_t findSearchTerm(std::string_view text,std::string_view needle,
                           std::size_t start,void (*progress)())
{
    constexpr std::size_t step=16384;
    if(needle.empty()) return text.find(needle,start);
    while(start<text.size())
    {
        // Include the tail of matches beginning in the last bytes of this window.
        const auto window=text.substr(start,step+needle.size()-1);
        const auto found=window.find(needle);
        if(found!=std::string_view::npos) return start+found;
        if(window.size()==text.size()-start) break;
        start+=step;
        if(progress) progress();
    }
    return std::string_view::npos;
}
