#include "editor_lists.hpp"
#include <cctype>

std::string listMarker(int style,int ordinal)
{
    if(style==1) return "-";
    if(style==2) return "•";
    if(ordinal<=0) return {};
    if(style==3 || style==4) return std::to_string(ordinal)+(style==4?")":".");
    if(style>=5 && style<=7)
    {
        std::string label;
        const char base=style==5?'A':'a';
        for(int n=ordinal;n>0;n=(n-1)/26)
            label.insert(label.begin(),static_cast<char>(base+(n-1)%26));
        return label+(style==7?")":".");
    }
    if(style==8 || style==9)
    {
        static const int values[]={1000,900,500,400,100,90,50,40,10,9,5,4,1};
        static const char* symbols[]={"M","CM","D","CD","C","XC","L","XL","X","IX","V","IV","I"};
        std::string label;
        // Evitar marcadores desmesurados en documentos extraordinariamente largos.
        if(ordinal>3999) return std::to_string(ordinal)+".";
        for(int i=0;i<13;++i)
            while(ordinal>=values[i]) { label+=symbols[i]; ordinal-=values[i]; }
        if(style==9)
            for(char& c:label) c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return label+".";
    }
    return {};
}

int plainMarkerOrdinal(const std::string& prefix,int style)
{
    if(style==1 || style==2) return prefix==listMarker(style,1)?1:0;
    if(style==3 || style==4)
    {
        if(prefix.size()<2 || prefix.back()!=(style==3?'.':')')) return 0;
        int n=0;
        for(std::size_t i=0;i+1<prefix.size();++i)
        {
            if(prefix[i]<'0'||prefix[i]>'9'||n>1000000) return 0;
            n=n*10+prefix[i]-'0';
        }
        return n>0 && listMarker(style,n)==prefix?n:0;
    }
    if(style>=5 && style<=7)
    {
        if(prefix.size()<2 || prefix.back()!=(style==7?')':'.')) return 0;
        int n=0; const char base=style==5?'A':'a';
        for(std::size_t i=0;i+1<prefix.size();++i)
        {
            if(prefix[i]<base||prefix[i]>base+25||n>1000000) return 0;
            n=n*26+prefix[i]-base+1;
        }
        return n>0 && listMarker(style,n)==prefix?n:0;
    }
    if(style==8 || style==9)
    {
        if(prefix.size()<2 || prefix.size()>16 || prefix.back()!='.') return 0;
        int n=0,previous=0;
        for(std::size_t i=prefix.size()-1;i>0;--i)
        {
            const char c=prefix[i-1];
            const char upper=static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
            const int value=upper=='I'?1:upper=='V'?5:upper=='X'?10:upper=='L'?50:upper=='C'?100:upper=='D'?500:upper=='M'?1000:0;
            if(!value) return 0;
            n+=value<previous?-value:value; previous=value;
        }
        return n>0 && listMarker(style,n)==prefix?n:0;
    }
    return 0;
}
