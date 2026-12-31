#include "editor_text_io.hpp"
#include "editor_document_config.hpp"
#include <algorithm>
#include <cctype>
#include <charconv>

int rtfParameter(const char* value)
{
    const char* end=value;
    if(*end=='-') ++end;
    while(*end>='0' && *end<='9') ++end;
    int result=0;
    return std::from_chars(value,end,result).ec==std::errc{}?result:0;
}

std::string rtfEscapeText(const std::string& input)
{
    std::string out;
    if(!appendRtfText(out,input)) return {};
    return out;
}

static bool encodeRtfText(std::string& out,std::string_view input,bool compact)
{
    for(std::size_t i=0;i<input.size(); )
    {
        if(out.size()>=MAX_DOCUMENT_FILE_BYTES) return false;
        const unsigned char c=static_cast<unsigned char>(input[i]);
        if(c<0x80)
        {
            if(c=='\\' || c=='{' || c=='}') { out.push_back('\\'); out.push_back(static_cast<char>(c)); }
            else if(c=='\n') out+="\\par\n";
            else if(c=='\v') out+="\\line ";
            else if(c=='\f') out+="\\page ";
            else if(c=='\t' && !compact) out+="\\tab ";
            else out.push_back(static_cast<char>(c));
            ++i;
            continue;
        }
        std::uint32_t cp=0; std::size_t n=1;
        if((c&0xE0)==0xC0 && i+1<input.size()) { cp=((c&0x1F)<<6)|(static_cast<unsigned char>(input[i+1])&0x3F); n=2; }
        else if((c&0xF0)==0xE0 && i+2<input.size()) { cp=((c&0x0F)<<12)|((static_cast<unsigned char>(input[i+1])&0x3F)<<6)|(static_cast<unsigned char>(input[i+2])&0x3F); n=3; }
        else if((c&0xF8)==0xF0 && i+3<input.size()) { cp=((c&7)<<18)|((static_cast<unsigned char>(input[i+1])&0x3F)<<12)|((static_cast<unsigned char>(input[i+2])&0x3F)<<6)|(static_cast<unsigned char>(input[i+3])&0x3F); n=4; }
        const auto unit=[&](int value)
        {
            out+="\\u"+std::to_string(static_cast<int>(static_cast<std::int16_t>(value)));
            if(!compact) out+='?';
        };
        if(cp<=0xFFFF) unit(cp);
        else
        {
            cp-=0x10000;
            unit(0xD800+(cp>>10));
            unit(0xDC00+(cp&0x3FF));
        }
        // With uc0, delimit the last unit only when the next byte needs it.
        if(compact && i+n<input.size() && (input[i+n]==' ' ||
            std::isdigit(static_cast<unsigned char>(input[i+n])))) out+=' ';
        i+=n;
    }
    return out.size()<=MAX_DOCUMENT_FILE_BYTES;
}

bool appendRtfText(std::string& out,std::string_view input)
{
    return encodeRtfText(out,input,false);
}

// TXT snapshots need no per-paragraph style groups or ANSI fallback bytes.
// Keep recovery.rtf compatible with the existing browser and recovery flow.
bool buildPlainRecovery(const std::string& document,std::string& out)
{
    if(document.size()>MAX_DECODED_DOCUMENT_BYTES) return false;
    out="{\\rtf1\\ansi\\uc0 ";
    if(document.size()>=65536) out.reserve(65536);
    if(!encodeRtfText(out,document,true)) return false;
    out+='}';
    return out.size()<=MAX_DOCUMENT_FILE_BYTES;
}

void appendUtf8(std::string& out,std::uint32_t cp)
{
    if(cp<=0x7F) out.push_back(static_cast<char>(cp));
    else if(cp<=0x7FF) { out.push_back(static_cast<char>(0xC0|(cp>>6))); out.push_back(static_cast<char>(0x80|(cp&0x3F))); }
    else if(cp<=0xFFFF) { out.push_back(static_cast<char>(0xE0|(cp>>12))); out.push_back(static_cast<char>(0x80|((cp>>6)&0x3F))); out.push_back(static_cast<char>(0x80|(cp&0x3F))); }
    else { out.push_back(static_cast<char>(0xF0|(cp>>18))); out.push_back(static_cast<char>(0x80|((cp>>12)&0x3F))); out.push_back(static_cast<char>(0x80|((cp>>6)&0x3F))); out.push_back(static_cast<char>(0x80|(cp&0x3F))); }
}

void appendCp1252(std::string& out,unsigned char value)
{
    static const std::uint16_t table[32]={
        0x20AC,0x0081,0x201A,0x0192,0x201E,0x2026,0x2020,0x2021,
        0x02C6,0x2030,0x0160,0x2039,0x0152,0x008D,0x017D,0x008F,
        0x0090,0x2018,0x2019,0x201C,0x201D,0x2022,0x2013,0x2014,
        0x02DC,0x2122,0x0161,0x203A,0x0153,0x009D,0x017E,0x0178
    };
    const std::uint32_t cp=(value>=0x80&&value<=0x9F)?table[value-0x80]:value;
    appendUtf8(out,cp);
}

std::map<int,int> readRtfListStyles(const std::string& input)
{
    std::map<int,int> definitions,overrides;
    auto groupEnd=[&](std::size_t start)
    {
        int depth=0;
        for(std::size_t p=start;p<input.size();++p)
        {
            if(input[p]=='\\') { if(p+1<input.size()) ++p; continue; }
            if(input[p]=='{') ++depth;
            else if(input[p]=='}' && --depth==0) return p;
        }
        return input.size();
    };
    auto controlInt=[](const std::string& group,const std::string& word,int fallback)
    {
        const std::string key="\\"+word;
        std::size_t p=0;
        while((p=group.find(key,p))!=std::string::npos)
        {
            p+=key.size();
            if(p<group.size() && (std::isdigit(static_cast<unsigned char>(group[p])) || group[p]=='-'))
                return rtfParameter(group.c_str()+p);
        }
        return fallback;
    };
    auto scan=[&](const std::string& table,const std::string& child,bool definition)
    {
        const auto tableStart=input.find(table);
        if(tableStart==std::string::npos) return;
        const auto end=groupEnd(tableStart);
        std::size_t p=tableStart+table.size();
        while((p=input.find(child,p))!=std::string::npos && p<end)
        {
            const std::size_t childEnd=groupEnd(p);
            if(childEnd>end) break;
            const std::string group=input.substr(p,childEnd-p+1);
            const int id=controlInt(group,"listid",0);
            if(definition && id!=0)
            {
                const int nfc=controlInt(group,"levelnfc",0);
                const auto start=group.find("\\leveltext");
                const auto finish=start==std::string::npos?start:group.find('}',start);
                const std::string levelText=start==std::string::npos?"":group.substr(start,finish-start);
                const bool paren=levelText.find(')')!=std::string::npos;
                int style=3;
                switch(nfc)
                {
                    case 23: style=(levelText.find('-')!=std::string::npos ||
                                    levelText.find("\\'2d")!=std::string::npos ||
                                    levelText.find("\\'96")!=std::string::npos)?1:2; break;
                    case 0: style=paren?4:3; break;
                    case 1: style=8; break;
                    case 2: style=9; break;
                    case 3: style=5; break;
                    case 4: style=paren?7:6; break;
                }
                definitions[id]=style;
            }
            else if(!definition)
            {
                const int ls=controlInt(group,"ls",0);
                const auto it=definitions.find(id);
                if(ls>0) overrides[ls]=it==definitions.end()?3:it->second;
            }
            p=childEnd+1;
        }
    };
    scan("{\\*\\listtable","{\\list\\",true);
    scan("{\\*\\listoverridetable","{\\listoverride\\",false);
    return overrides;
}

bool parsePlainDocument(const std::string& data,std::string& out,void (*progress)())
{
    out.clear(); out.reserve(std::min(data.size(),MAX_DECODED_DOCUMENT_BYTES+1));
    std::size_t i=data.compare(0,3,"\xef\xbb\xbf")==0?3:0;
    unsigned work=0;
    while(i<data.size())
    {
        if(progress && (++work%8192)==0) progress();
        if(out.size()>MAX_DECODED_DOCUMENT_BYTES) return false;
        const unsigned char c=data[i];
        if(c<128)
        {
            if(c==0 || (c<32 && c!='\t' && c!='\r' && c!='\n' && c!='\f' && c!='\v')) return false;
            if(c=='\r')
            { out+='\n'; ++i; if(i<data.size() && data[i]=='\n') ++i; }
            else { out+=(c=='\f'||c=='\v')?'\n':static_cast<char>(c); ++i; }
            continue;
        }
        const int n=c>=0xc2 && c<=0xdf?2:c>=0xe0 && c<=0xef?3:c>=0xf0 && c<=0xf4?4:0;
        if(!n || i+static_cast<std::size_t>(n)>data.size()) return false;
        for(int j=1;j<n;++j) if((static_cast<unsigned char>(data[i+j])&0xc0)!=0x80) return false;
        const unsigned char next=data[i+1];
        if((c==0xe0 && next<0xa0)||(c==0xed && next>=0xa0)||(c==0xf0 && next<0x90)||(c==0xf4 && next>=0x90)) return false;
        out.append(data,i,n); i+=n;
    }
    return out.size()<=MAX_DECODED_DOCUMENT_BYTES;
}
