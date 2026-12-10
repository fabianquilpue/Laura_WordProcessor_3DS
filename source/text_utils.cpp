#include "text_utils.hpp"

std::size_t nextUTF8(const std::string& s,std::size_t p)
{
    if(p>=s.size()) return s.size();

    ++p;

    while(p<s.size() && (static_cast<unsigned char>(s[p])&0xC0)==0x80)
        ++p;

    return p;
}

std::size_t previousUTF8(const std::string& s,std::size_t p)
{
    if(!p) return 0;

    --p;

    while(p>0 && (static_cast<unsigned char>(s[p])&0xC0)==0x80)
        --p;

    return p;
}

std::size_t countCharacters(const std::string& s,std::size_t a,std::size_t b)
{
    std::size_t n=0;

    while(a<b)
    {
        a=nextUTF8(s,a);
        ++n;
    }

    return n;
}

bool isSeparator(char c)
{
    return c=='\n' || c=='\v' || c=='\f';
}

bool isWhitespace(const std::string& c)
{
    return c==" " || c=="\t" || c=="\n" || c=="\v" || c=="\f";
}

