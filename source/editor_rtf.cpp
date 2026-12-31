#include "editor_rtf.hpp"
#include "editor_document_config.hpp"
#include "editor_text_io.hpp"
#include "text_utils.hpp"
#include <algorithm>
#include <cmath>
#include <cctype>
#include <cstdlib>
#include <charconv>
#include <vector>
#include <cstdint>

namespace {
using u32=std::uint32_t;
constexpr u32 packedRgba(unsigned r,unsigned g,unsigned b,unsigned a)
{
    return (r&255u)|((g&255u)<<8)|((b&255u)<<16)|((a&255u)<<24);
}
constexpr u32 COLOR_CARBON=0xff1e1e1eu,COLOR_BLANCO=0xffffffffu;

std::vector<u32> collectRtfColors(const RtfDocumentView& view)
{
    std::vector<u32> colors={COLOR_CARBON,COLOR_BLANCO};
    auto add=[&](u32 c){ if(std::find(colors.begin(),colors.end(),c)==colors.end()) colors.push_back(c); };
    add(view.fallbackStyle.color); add(view.fallbackStyle.background);
    view.characterStyles.forEachStyle([&](const TextStyle& st){add(st.color); add(st.background);});
    return colors;
}

int rtfColorIndex(const std::vector<u32>& colors,u32 color)
{
    auto it=std::find(colors.begin(),colors.end(),color);
    return it==colors.end()?0:static_cast<int>(it-colors.begin())+1;
}

std::map<int,int> readRtfParagraphStyleIds(const std::string& input)
{
    std::map<int,int> result;
    const auto begin=input.find("{\\stylesheet");
    if(begin==std::string::npos) return result;
    int depth=1;
    std::size_t child=std::string::npos;
    for(std::size_t p=begin+12;p<input.size() && depth>0;++p)
    {
        if(input[p]=='\\') { if(p+1<input.size()) ++p; continue; }
        if(input[p]=='{')
        {
            if(depth==1) child=p;
            ++depth;
        }
        else if(input[p]=='}')
        {
            --depth;
            if(depth!=1 || child==std::string::npos) continue;
            const std::string group=input.substr(child,p-child+1);
            child=std::string::npos;
            std::size_t tag=group.find("\\s");
            while(tag!=std::string::npos && (tag+2>=group.size() ||
                !std::isdigit(static_cast<unsigned char>(group[tag+2]))))
                tag=group.find("\\s",tag+2);
            if(tag==std::string::npos) continue;
            const int number=rtfParameter(group.c_str()+tag+2);
            const auto semicolon=group.rfind(';');
            if(semicolon==std::string::npos) continue;
            std::string name=group.substr(0,semicolon);
            while(!name.empty() && std::isspace(static_cast<unsigned char>(name.back()))) name.pop_back();
            for(int id=0;id<PARAGRAPH_STYLE_COUNT;++id)
            {
                const auto& preset=paragraphStylePreset(id);
                for(const char* label:{preset.rtfName,preset.label})
                {
                    const std::string candidate=label;
                    if(name.size()>=candidate.size() &&
                        name.compare(name.size()-candidate.size(),candidate.size(),candidate)==0 &&
                        (name.size()==candidate.size() || std::isspace(static_cast<unsigned char>(name[name.size()-candidate.size()-1]))))
                        result[number]=id;
                }
            }
        }
    }
    return result;
}

std::map<int,int> readRtfFontFamilies(const std::string& input)
{
    std::map<int,int> result;
    const auto begin=input.find("{\\fonttbl");
    if(begin==std::string::npos) return result;
    int depth=1;
    for(std::size_t p=begin+9;p<input.size() && depth>0;)
    {
        if(input[p]=='{') { ++depth; ++p; continue; }
        if(input[p]=='}') { --depth; ++p; continue; }
        if(input.compare(p,2,"\\f")==0 && p+2<input.size() && std::isdigit(static_cast<unsigned char>(input[p+2])))
        {
            const int n=rtfParameter(input.c_str()+p+2);
            const auto end=input.find(';',p+2);
            if(end==std::string::npos) break;
            const std::string entry=input.substr(p,end-p);
            int family=FONT_LIBERATION;
            for(int i=1;i<FONT_COUNT;++i)
                if(entry.find(FONT_RTF_NAMES[i])!=std::string::npos) family=i;
            result[n]=family; p=end+1; continue;
        }
        ++p;
    }
    return result;
}
}

bool buildRtfDocument(const RtfDocumentView& view,std::string& out)
{
    if(view.document.size()>MAX_DECODED_DOCUMENT_BYTES) return false;
    // Start at a power of two to keep geometric growth aligned with the 8 MiB limit.
    if(view.document.size()>=65536) out.reserve(65536);
    std::map<std::size_t,int> rtfParagraphOverrides;
    std::vector<int> rtfListStyles;
    int previousId=0,currentOverride=0;
    for(std::size_t p=0;p<=view.document.size();)
    {
        const int id=view.getParagraphListId(p);
        if(id>0)
        {
            if(id!=previousId)
            {
                rtfListStyles.push_back(listStyleOf(id));
                currentOverride=static_cast<int>(rtfListStyles.size());
            }
            rtfParagraphOverrides[p]=currentOverride;
        }
        previousId=id;
        const auto end=view.getParagraphEnd(p);
        if(end>=view.document.size()) break;
        p=end+1;
    }
    const auto colors=collectRtfColors(view);
    out="{\\rtf1\\ansi\\ansicpg1252\\deff1\\uc1\\viewkind4\n{\\fonttbl";
    for(int family=0;family<FONT_COUNT;++family)
        out+="{\\f"+std::to_string(family)+(family==FONT_LORA?"\\froman ":(family==FONT_SPECIAL||family==FONT_MONO)?"\\fmodern ":"\\fswiss ")+FONT_RTF_NAMES[family]+";}";
    out+="}\n{\\colortbl;";
    for(u32 c:colors)
    {
        out+="\\red"+std::to_string(c&255);
        out+="\\green"+std::to_string((c>>8)&255);
        out+="\\blue"+std::to_string((c>>16)&255)+";";
    }
    out+="}\n{\\stylesheet";
    for(int id=0;id<PARAGRAPH_STYLE_COUNT;++id)
    {
        const auto& preset=paragraphStylePreset(id);
        out+="{\\s"+std::to_string(id);
        if(id!=0) out+="\\sbasedon0";
        out+="\\snext"+std::to_string(preset.next);
        out+=(preset.alignment==2?"\\qc":"\\ql");
        out+="\\li"+std::to_string(preset.indent*240)+"\\fi0\\sl240\\slmult1\\f1\\fs"+
            std::to_string(static_cast<int>(preset.size*2.0f));
        out+=(preset.bold?"\\b":"\\b0");
        out+=(preset.italic?"\\i":"\\i0");
        out+="\\ulnone";
        if(preset.outline>=0) out+="\\outlinelevel"+std::to_string(preset.outline);
        out+=" "+std::string(preset.rtfName)+";}";
    }
    out+="}\n";
    if(!rtfListStyles.empty())
    {
        static const int nfc[]={0,23,23,0,0,3,4,4,1,2};
        out+="{\\*\\listtable";
        for(int style=1;style<LIST_STYLE_COUNT;++style)
        {
            const std::string id=std::to_string(style);
            out+="{\\list\\listtemplateid"+id+"\\listsimple1{\\listlevel\\levelnfc"+std::to_string(nfc[style])+"\\leveljc0\\levelfollow0\\levelstartat1";
            if(style==1 || style==2)
                out+=style==1?"{\\leveltext\\'01-;}{\\levelnumbers;}":"{\\leveltext\\'01\\u8226?;}{\\levelnumbers;}";
            else
                out+=(style==4 || style==7)?"{\\leveltext\\'02\\'00);}{\\levelnumbers\\'01;}":"{\\leveltext\\'02\\'00.;}{\\levelnumbers\\'01;}";
            out+="\\fi-360\\li360\\tx360}\\listrestarthdn0\\listid"+id+"}";
        }
        out+="}\n{\\*\\listoverridetable";
        for(std::size_t i=0;i<rtfListStyles.size();++i)
            out+="{\\listoverride\\listid"+std::to_string(rtfListStyles[i])+"\\listoverridecount0\\ls"+std::to_string(i+1)+"}";
        out+="}\n";
    }
    out+="\\pard\\ql\\f0\\fs24 ";
    std::size_t paragraph=0,groups=0;
    int lastAlign=-1,lastIndent=-1,lastListId=-1,lastStyle=-1; float lastSpacing=-1.0f;
    auto appendParagraphFormat=[&](std::size_t p)
    {
        const int align=view.getParagraphAlignment(p);
        const int indent=view.getParagraphIndent(p);
        const float spacing=view.getParagraphSpacing(p);
        const int internalListId=view.getParagraphListId(p);
        const auto listOverride=rtfParagraphOverrides.find(p);
        const int styleId=view.getParagraphTextStyle(p);
        // RTF inherits paragraph properties across \\par. A new \\pard resets them all.
        if(!internalListId && lastListId==0 && styleId==lastStyle &&
           align==lastAlign && indent==lastIndent && spacing==lastSpacing) return;
        lastStyle=styleId;
        lastAlign=align; lastIndent=indent; lastListId=internalListId; lastSpacing=spacing;
        const auto& preset=paragraphStylePreset(styleId);
        out+="\\pard\\s"+std::to_string(styleId)+"\\f1\\fs"+
             std::to_string(static_cast<int>(preset.size*2.0f))+
             (preset.bold?"\\b":"\\b0")+(preset.italic?"\\i":"\\i0")+"\\ulnone ";
        out+="\\ls"+std::to_string(listOverride==rtfParagraphOverrides.end()?0:listOverride->second)+"\\ilvl0 ";
        out+=(align==1?"\\qr ":align==2?"\\qc ":align==3?"\\qj ":"\\ql ");
        out+="\\li"+std::to_string(indent*240+(internalListId>0?360:0))+
             "\\fi"+std::to_string(internalListId>0?-360:0)+" ";
        out+="\\sl"+std::to_string(static_cast<int>(spacing*240.0f))+"\\slmult1 ";
    };
    // Serialisation visits offsets in order. Advance through explicit styles
    // once, including implicit gaps, instead of a binary search per glyph.
    const auto& runs=view.characterStyles.spans().runs();
    auto run=runs.begin();
    const auto styleAt=[&](std::size_t p)
    {
        if(view.plainTextMode) return TextStyle{};
        if(view.characterStyles.usesLegacyKeys())
        {
            const auto* style=view.characterStyles.find(view.document,p);
            return style?*style:view.fallbackStyle;
        }
        while(run!=runs.end() && run->end<=p) ++run;
        return run!=runs.end() && run->begin<=p?run->style:view.fallbackStyle;
    };
    for(std::size_t p=0;p<view.document.size();)
    {
        if(out.size()>=MAX_DOCUMENT_FILE_BYTES) return false;
        if(p==paragraph) appendParagraphFormat(p);
        if(view.document[p]=='\n')
        {
            out+="\\par\n"; ++p; paragraph=p; continue;
        }
        if(view.document[p]=='\v') { out+="\\line "; ++p; continue; }
        if(view.document[p]=='\f') { out+="\\page "; ++p; paragraph=p; lastAlign=-1; lastIndent=-1; lastListId=-1; lastSpacing=-1.0f; continue; }
        if(++groups>MAX_DOCUMENT_RUNS) return false;
        const TextStyle st=styleAt(p);
        std::size_t q=p;
        do
        {
            if(!view.plainTextMode && view.characterStyles.usesLegacyKeys())
                q=nextUTF8(view.document,q);
            else
            {
                auto limit=view.document.size();
                if(!view.plainTextMode && run!=runs.end())
                    limit=std::min(limit,q<run->begin?run->begin:run->end);
                while(q<limit && view.document[q]!='\n' && view.document[q]!='\v' && view.document[q]!='\f') ++q;
            }
        } while(q<view.document.size() && !isSeparator(view.document[q]) && laura::equalStyle(st,styleAt(q)));
        out+="{\\f"+std::to_string(validFamily(st.family))+" ";
        out+=(st.bold?"\\b ":"\\b0 ");
        out+=(st.italic && st.family!=FONT_SPECIAL?"\\i ":"\\i0 ");
        out+=(st.underline?"\\ul ":"\\ulnone ");
        out+="\\fs"+std::to_string(std::max(static_cast<int>(MIN_FONT_SIZE*2.0f),
            std::min(static_cast<int>(MAX_FONT_SIZE*2.0f),static_cast<int>(st.size*2.0f))));
        out+="\\cf"+std::to_string(rtfColorIndex(colors,st.color));
        out+="\\highlight"+std::to_string(rtfColorIndex(colors,st.background))+" ";
        if(!appendRtfText(out,std::string_view(view.document).substr(p,q-p))) return false;
        out+="}";
        p=q;
    }
    if(view.document.empty())
    {
        if(view.getParagraphListId(0)>0 || view.explicitParagraphStyle(0)>=0)
        {
            appendParagraphFormat(0);
        }
    }
    else if(view.document.back()=='\n' || view.document.back()=='\f')
    {
        appendParagraphFormat(view.document.size());
    }
    out+="}";
    return out.size()<=MAX_DOCUMENT_FILE_BYTES;
}

bool parseRtfDocument(const std::string& input,std::string& out,
                      laura::CharacterStyles& styles,
                      std::map<std::size_t,int>& indents,
                      std::map<std::size_t,int>& alignments,
                      std::map<std::size_t,float>& spacings,
                      std::map<std::size_t,int>& listIds,
                      std::map<std::size_t,int>& textStyleIds,
                      std::size_t previewLimit,bool truncatedInput,bool* tooComplex,void (*progress)())
{
    if(tooComplex) *tooComplex=false;
    std::size_t breaks=0;
    const std::size_t bom=input.compare(0,3,"\xef\xbb\xbf")==0?3:0;
    const auto header=input.find_first_not_of(" \r\n\t",bom);
    if(header==std::string::npos || input.compare(header,5,"{\\rtf")!=0) return false;
    const auto importedListStyles=readRtfListStyles(input);
    const auto importedTextStyles=readRtfParagraphStyleIds(input);
    const auto importedFontFamilies=readRtfFontFamilies(input);
    // Los RTF de Laura anteriores a los estilos invertían qc/qr al escribir.
    // Reconocer su cabecera propia para conservar la apariencia al reabrirlos.
    const bool legacyLauraAlignment=input.compare(0,
        sizeof("{\\rtf1\\ansi\\ansicpg1252\\deff0\\uc1\\viewkind4\n{\\colortbl;")-1,
        "{\\rtf1\\ansi\\ansicpg1252\\deff0\\uc1\\viewkind4\n{\\colortbl;")==0 &&
        importedTextStyles.empty();
    std::map<int,int> importedListIds;
    std::vector<u32> colors;
    const std::size_t ct=input.find("{\\colortbl");
    if(ct!=std::string::npos)
    {
        const std::size_t ce=input.find('}',ct);
        if(ce!=std::string::npos)
        {
            std::size_t q=ct;
            while((q=input.find("\\red",q))!=std::string::npos && q<ce)
            {
                q+=4; int r=rtfParameter(input.c_str()+q);
                const auto gpos=input.find("\\green",q); if(gpos==std::string::npos||gpos>ce) break;
                int g=rtfParameter(input.c_str()+gpos+6);
                const auto bpos=input.find("\\blue",gpos); if(bpos==std::string::npos||bpos>ce) break;
                int b=rtfParameter(input.c_str()+bpos+5);
                colors.push_back(packedRgba(r,g,b,255)); q=bpos+5;
            }
        }
    }
    struct State { TextStyle style; int align=0; int indent=0; float spacing=1.0f; int listId=0; int paragraphStyle=-1; int uc=1; bool skip=false; };
    int defaultFamily=FONT_LIBERATION;
    State st; std::vector<State> stack; out.clear(); styles.clear(); indents.clear(); alignments.clear(); spacings.clear(); listIds.clear(); textStyleIds.clear();
    if(!previewLimit && input.size()>=65536) out.reserve(65536);
    indents[0]=0; alignments[0]=0; spacings[0]=1.0f;
    auto recordParagraphFormat=[&]()
    {
        indents[out.size()]=st.indent;
        alignments[out.size()]=st.align;
        spacings[out.size()]=st.spacing;
        if(st.listId>0) listIds[out.size()]=st.listId;
        else listIds.erase(out.size());
        const std::size_t separator=out.find_last_of("\n\f");
        const std::size_t start=separator==std::string::npos?0:separator+1;
        if(st.paragraphStyle>=0) textStyleIds[start]=st.paragraphStyle;
        else textStyleIds.erase(start);
    };
    int fallback=0;
    std::uint32_t highSurrogate=0;
    unsigned work=0;
    for(std::size_t i=header;i<input.size();)
    {
        if(progress && (++work%4096)==0) progress();
        if(previewLimit && out.size()>=previewLimit) return true;
        if(out.size()>MAX_DECODED_DOCUMENT_BYTES || stack.size()>256) return false;
        if(indents.size()>MAX_DOCUMENT_BREAKS+1 || styles.spans().runs().size()>MAX_DOCUMENT_RUNS)
        {
            if(tooComplex) *tooComplex=true;
            return false;
        }
        char c=input[i++];
        if(c=='{' || c=='}') fallback=0;
        if(highSurrogate && !fallback && c!='\r' && c!='\n' &&
           (c!='\\' || i>=input.size() || input[i]!='u')) return false;
        if(c=='{') { stack.push_back(st); continue; }
        if(c=='}') { if(stack.empty()) return false; st=stack.back(); stack.pop_back(); continue; }
        if(st.skip)
        {
            if(c=='\\' && i<input.size() && (input[i]=='{' || input[i]=='}' || input[i]=='\\')) ++i;
            continue;
        }
        if(c!='\\')
        {
            if(c=='\r'||c=='\n') continue;
            if(fallback) { --fallback; continue; }
            const auto pos=out.size();
            // Consume a raw UTF-8 sequence as one glyph. Styling each continuation
            // byte would expand the whole document into a per-byte legacy map.
            const auto lead=static_cast<unsigned char>(c);
            if((lead&0xc0)==0x80) return false;
            out.push_back(c);
            if(lead>=0xc0)
            {
                const unsigned tails=lead<0xe0?1:lead<0xf0?2:3;
                for(unsigned n=0;n<tails && i<input.size() &&
                    (static_cast<unsigned char>(input[i])&0xc0)==0x80;++n) out.push_back(input[i++]);
            }
            styles.set(out,pos,st.style);
            continue;
        }
        if(i>=input.size()) break;
        char sym=input[i++];
        // RTF counts each escaped character or control word as one fallback unit.
        if(fallback && !std::isalpha(static_cast<unsigned char>(sym)))
        {
            if(sym=='\'')
            {
                if(i+2>input.size()) return false;
                i+=2;
            }
            --fallback;
            continue;
        }
        if(sym=='\\'||sym=='{'||sym=='}') { const std::size_t pos=out.size(); out.push_back(sym); styles.set(out,pos,st.style); continue; }
        if(sym=='\'')
        {
            if(i+1<input.size())
            {
                char hex[3]={input[i],input[i+1],0}; i+=2;
                const unsigned char v=static_cast<unsigned char>(std::strtoul(hex,nullptr,16));
                const std::size_t pos=out.size(); appendCp1252(out,v); styles.set(out,pos,st.style);
            }
            continue;
        }
        if(!std::isalpha(static_cast<unsigned char>(sym)))
        {
            if(sym=='~') { const std::size_t pos=out.size(); out.push_back(' '); styles.set(out,pos,st.style); }
            else if(sym=='-'||sym=='_') { const std::size_t pos=out.size(); out.push_back('-'); styles.set(out,pos,st.style); }
            continue;
        }
        std::string word(1,sym);
        while(i<input.size() && std::isalpha(static_cast<unsigned char>(input[i]))) word.push_back(input[i++]);
        const auto start=i;
        if(i<input.size() && input[i]=='-') ++i;
        const auto digits=i;
        while(i<input.size() && std::isdigit(static_cast<unsigned char>(input[i]))) ++i;
        const bool hasNumber=i>digits;
        int number=0;
        if(hasNumber && std::from_chars(input.data()+start,input.data()+i,number).ec!=std::errc{}) return false;
        if(i<input.size()&&input[i]==' ') ++i;
        if(fallback) { --fallback; continue; }
        if(highSurrogate && (word!="u" || !hasNumber)) return false;
        if(word=="fonttbl"||word=="stylesheet"||word=="info"||word=="generator"||word=="colortbl"||word=="listtable"||word=="listoverridetable"||word=="listtext"||word=="pntext"||word=="pict"||word=="object"||word=="header"||word=="footer") { st.skip=true; continue; }
        if(word=="pard") { st.align=0; st.indent=0; st.spacing=1.0f; st.listId=0; st.paragraphStyle=-1; recordParagraphFormat(); }
        else if(word=="s"&&hasNumber)
        {
            const auto style=importedTextStyles.find(number);
            st.paragraphStyle=style==importedTextStyles.end()?-1:style->second;
            if(st.paragraphStyle>=0)
            {
                const auto& preset=paragraphStylePreset(st.paragraphStyle);
                st.style.size=preset.size;
                st.style.bold=preset.bold;
                st.style.italic=preset.italic;
                st.style.underline=false;
                st.align=preset.alignment;
                st.indent=preset.indent;
                st.spacing=1.0f;
            }
            recordParagraphFormat();
        }
        else if(word=="deff" && hasNumber)
        {
            const auto f=importedFontFamilies.find(number);
            defaultFamily=f==importedFontFamilies.end()?FONT_LIBERATION:f->second;
            st.style.family=defaultFamily;
        }
        else if(word=="plain") { st.style=TextStyle{}; st.style.family=defaultFamily; }
        else if(word=="f" && hasNumber)
        {
            const auto f=importedFontFamilies.find(number);
            st.style.family=f==importedFontFamilies.end()?FONT_LIBERATION:f->second;
        }
        else if(word=="b") st.style.bold=!hasNumber||number!=0;
        else if(word=="i") st.style.italic=!hasNumber||number!=0;
        else if(word=="ul") st.style.underline=true;
        else if(word=="ulnone") st.style.underline=false;
        else if(word=="fs"&&hasNumber) st.style.size=std::max(MIN_FONT_SIZE,std::min(MAX_FONT_SIZE,number/2.0f));
        else if(word=="cf"&&hasNumber) st.style.color=(number>0&&static_cast<std::size_t>(number)<=colors.size())?colors[number-1]:COLOR_CARBON;
        else if(word=="highlight"&&hasNumber) st.style.background=(number>0&&static_cast<std::size_t>(number)<=colors.size())?colors[number-1]:COLOR_BLANCO;
        else if(word=="ql") { st.align=0; recordParagraphFormat(); }
        else if(word=="qc") { st.align=legacyLauraAlignment?1:2; recordParagraphFormat(); }
        else if(word=="qr") { st.align=legacyLauraAlignment?2:1; recordParagraphFormat(); }
        else if(word=="qj") { st.align=3; recordParagraphFormat(); }
        else if(word=="li"&&hasNumber) { const int manualIndent=std::max(0,number)-(st.listId>0?360:0); st.indent=std::max(0,std::min(MAX_INDENT_LEVEL,manualIndent/240)); recordParagraphFormat(); }
        else if(word=="ls"&&hasNumber)
        {
            st.listId=0;
            if(number>0)
            {
                auto it=importedListIds.find(number);
                if(it==importedListIds.end())
                {
                    const auto style=importedListStyles.find(number);
                    const int value=(static_cast<int>(importedListIds.size())+1)*LIST_ID_BASE+
                        (style==importedListStyles.end()?3:style->second);
                    it=importedListIds.emplace(number,value).first;
                }
                st.listId=it->second;
            }
            recordParagraphFormat();
        }
        else if(word=="sl"&&hasNumber) { st.spacing=std::max(0.5f,std::min(3.0f,std::fabs(number/240.0f))); recordParagraphFormat(); }
        else if(word=="uc"&&hasNumber) st.uc=std::max(0,number);
        else if(word=="u"&&hasNumber)
        {
            if(number < -32768 || number > 65535) return false;
            std::uint32_t cp=static_cast<std::uint16_t>(number);
            fallback=st.uc;
            if(highSurrogate)
            {
                if(cp<0xDC00 || cp>0xDFFF) return false;
                cp=0x10000+((highSurrogate-0xD800)<<10)+(cp-0xDC00);
                highSurrogate=0;
            }
            else if(cp>=0xD800 && cp<=0xDBFF) { highSurrogate=cp; continue; }
            else if(cp>=0xDC00 && cp<=0xDFFF) return false;
            const auto pos=out.size();
            appendUtf8(out,cp);
            styles.set(out,pos,st.style);
        }
        else if(word=="par"||word=="line"||word=="page"||word=="tab")
        {
            const std::size_t pos=out.size();
            if(word!="tab" && ++breaks>MAX_DOCUMENT_BREAKS)
            {
                if(tooComplex) *tooComplex=true;
                return false;
            }
            if(word=="par") { out.push_back('\n'); indents[pos+1]=st.indent; alignments[pos+1]=st.align; spacings[pos+1]=st.spacing; if(st.listId>0) listIds[pos+1]=st.listId; else listIds.erase(pos+1); if(st.paragraphStyle>=0) textStyleIds[pos+1]=st.paragraphStyle; else textStyleIds.erase(pos+1); }
            else if(word=="line") out.push_back('\v');
            else if(word=="page") { out.push_back('\f'); indents[pos+1]=st.indent; alignments[pos+1]=st.align; spacings[pos+1]=st.spacing; if(st.listId>0) listIds[pos+1]=st.listId; else listIds.erase(pos+1); if(st.paragraphStyle>=0) textStyleIds[pos+1]=st.paragraphStyle; else textStyleIds.erase(pos+1); }
            else { out.push_back('\t'); styles.set(out,pos,st.style); }
        }
    }
    if(((!stack.empty() || highSurrogate) && !(previewLimit && truncatedInput)) || out.size()>MAX_DECODED_DOCUMENT_BYTES) return false;
    styles.normalizeSpecialItalic();
    return true;
}
