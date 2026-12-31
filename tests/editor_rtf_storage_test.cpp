#include "editor_rtf.hpp"
#include "editor_storage.hpp"
#include "editor_text_io.hpp"
#include "editor_document_config.hpp"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

namespace {
std::size_t endParagraph(std::size_t) { return 8; }
int zero(std::size_t) { return 0; }
int absent(std::size_t) { return -1; }
float spacing(std::size_t) { return 1.0f; }
}
int main()
{
    AutosaveWarning warning;
    assert(!warning.take());
    warning.record(false);
    assert(warning.take() && !warning.take());
    warning.record(false);
    assert(!warning.take());
    warning.record(true);
    warning.record(false);
    assert(warning.take());
    warning={};
    warning.record(false);
    warning.record(true); // recovered before the notice could be displayed
    assert(!warning.take());

    std::string input="Hola ñ!";
    laura::CharacterStyles original;
    TextStyle fallback;
    TextStyle bold=fallback; bold.bold=true; bold.color=0xff123456u;
    original.set(input,0,bold);
    const RtfDocumentView view{input,original,fallback,false,endParagraph,zero,zero,zero,spacing,zero,absent};
    std::string encoded,decoded;
    laura::CharacterStyles styles;
    std::map<std::size_t,int> indents,alignments,lists,presets;
    std::map<std::size_t,float> spacings;
    assert(buildRtfDocument(view,encoded));
    assert(parseRtfDocument(encoded,decoded,styles,indents,alignments,spacings,lists,presets));
    assert(decoded==input);
    assert(styles.find(decoded,0) && styles.find(decoded,0)->bold && styles.find(decoded,0)->color==bold.color);
    assert(styles.find(decoded,1) && !styles.find(decoded,1)->bold);
    assert(!styles.usesLegacyKeys() && styles.spans().runs().size()==2);
    // One explicit style can span separators. Implicit gaps and UTF-8
    // boundaries must survive the sequential writer, including legacy keys.
    {
        const std::string text="año\nb\vc\fd!";
        const auto end=[](std::size_t p){ return p<5?std::size_t{4}:p<9?std::size_t{8}:std::size_t{11}; };
        laura::CharacterStyles mixed;
        for(auto pos:{1u,3u,4u,5u,6u,7u,8u,9u}) mixed.set(text,pos,bold);
        const RtfDocumentView source{text,mixed,fallback,false,end,zero,zero,zero,spacing,zero,absent};
        assert(buildRtfDocument(source,encoded));
        assert(parseRtfDocument(encoded,decoded,styles,indents,alignments,spacings,lists,presets));
        assert(decoded==text);
        for(auto pos:{0u,1u,3u,5u,7u,9u,10u})
            assert(styles.find(decoded,pos) && styles.find(decoded,pos)->bold==(pos>0 && pos<10));
        mixed.set(text,2,bold);
        assert(mixed.usesLegacyKeys());
        std::string legacy;
        assert(buildRtfDocument(source,legacy) && legacy==encoded);
    }
    const auto decode=[&](const std::string& data){
        return parseRtfDocument(data,decoded,styles,indents,alignments,spacings,lists,presets);
    };
    assert(decode(R"({\rtf1\ansi\uc1 caf\u233\'e9 con leche})") && decoded=="café con leche");
    assert(decode(R"({\rtf1\uc2 a\u241nyo})") && decoded=="año");
    assert(decode(R"({\rtf1\uc1 \u233\{x{\uc0\u241}\u233?})") && decoded=="éxñé");
    assert(decode(R"({\rtf1\uc1 \u-10179\'3f\u-8704\'3f!})") && decoded=="😀!");
    assert(decode(R"({\rtf1\uc0 \u-10179\u-8704!})") && decoded=="😀!");
    assert(!decode(R"({\rtf1\uc1 \u-10179?})"));
    assert(!decode(R"({\rtf1\fs9999999999999999 X})"));
    assert(decode(R"({\rtf1\ls1\li-2147483648 X})") && decoded=="X");
    {
        const std::string sample="ñ1 é 2\\\\\t{}\n😀3😀\\4\n";
        assert(buildPlainRecovery(sample,encoded) && decode(encoded) && decoded==sample);
        for(const std::string token:{"😀","\t"})
        {
            std::string txt;
            txt.reserve(MAX_DECODED_DOCUMENT_BYTES);
            while(txt.size()<MAX_DECODED_DOCUMENT_BYTES) txt+=token;
            assert(buildPlainRecovery(txt,encoded) && encoded.size()<=MAX_DOCUMENT_FILE_BYTES);
            assert(decode(encoded) && decoded==txt);
            assert(!buildPlainRecovery(txt+"x",encoded));
        }
    }
    // Paragraph properties can occur after text, even after a soft line break.
    assert(decode(R"({\rtf1 ab\qc\li240\sl360 cd\line ef\par gh\qr ij\page kl\ql})"));
    assert(decoded=="abcd\vef\nghij\fkl");
    assert(alignments.size()==3 && alignments.at(0)==2 && alignments.at(8)==1 && alignments.at(13)==0);
    assert(indents.size()==3 && indents.at(0)==1 && spacings.at(0)==1.5f);
    const std::string longRtf="{\\rtf1\\ansi "+std::string(100000,'a')+"}";
    assert(parseRtfDocument(longRtf,decoded,styles,indents,alignments,spacings,lists,presets));
    assert(decoded.size()==100000 && !styles.usesLegacyKeys() && styles.spans().runs().size()==1);
    const std::string rawRtf="{\\rtf1\\ansi ñ}";
    assert(parseRtfDocument(rawRtf,decoded,styles,indents,alignments,spacings,lists,presets));
    // Raw UTF-8 must keep a single style for the whole glyph, as escaped Unicode does.
    assert(decoded=="ñ" && !styles.usesLegacyKeys() && styles.find(decoded,0));
    assert(styles.spans().runs().size()==1 && styles.spans().runs().front().end==decoded.size());
    assert(parseRtfDocument("{\\rtf1\\ansi "+std::string(2048,'x')+"}",decoded,styles,indents,alignments,spacings,lists,presets,1024,true));
    assert(decoded.size()==1024 && styles.spans().runs().size()==1);
    assert(!parseRtfDocument("not rtf",decoded,styles,indents,alignments,spacings,lists,presets));
    assert(!parseRtfDocument("{\\rtf1 unfinished",decoded,styles,indents,alignments,spacings,lists,presets));
    {
        // A 2 MiB short-paragraph document used to exceed 8 MiB on export.
        constexpr std::size_t limit=2u*1024*1024;
        const std::string line="Una línea con acentos y texto breve.\n";
        std::string originalText;
        originalText.reserve(limit);
        while(originalText.size()+line.size()<=limit) originalText+=line;
        originalText.resize(limit,'x');
        static int ticks=0;
        const auto pulse=[](){ ++ticks; };
        assert(parsePlainDocument(originalText,decoded,pulse) && decoded==originalText && ticks>1);
        assert(!parsePlainDocument(originalText+"x",decoded));
        const auto paragraphEnd=[](std::size_t p) {
            const auto width=std::string_view("Una línea con acentos y texto breve.\n").size();
            return p+width<=MAX_DECODED_DOCUMENT_BYTES?p+width-1:MAX_DECODED_DOCUMENT_BYTES;
        };
        const laura::CharacterStyles empty;
        for(bool txt:{true,false})
        {
            const RtfDocumentView large{originalText,empty,fallback,txt,paragraphEnd,zero,zero,zero,spacing,zero,absent};
            assert(buildRtfDocument(large,encoded) && encoded.size()<=MAX_DOCUMENT_FILE_BYTES);
            ticks=0;
            assert(parseRtfDocument(encoded,decoded,styles,indents,alignments,spacings,lists,presets,0,false,nullptr,pulse));
            assert(decoded==originalText && ticks>1);
        }
        assert(!parseRtfDocument("{\\rtf1 "+std::string(limit+1,'x')+"}",decoded,styles,indents,alignments,spacings,lists,presets));
    }
    {
        const std::string paragraphs="A\nB\nC\nD";
        const auto ends=[](std::size_t p){return p+1;};
        const auto align=[](std::size_t p){return p<4?2:1;};
        const auto space=[](std::size_t p){return p<6?1.5f:1.0f;};
        const laura::CharacterStyles empty;
        const RtfDocumentView mixed{paragraphs,empty,fallback,false,ends,zero,align,zero,space,zero,absent};
        assert(buildRtfDocument(mixed,encoded));
        assert(parseRtfDocument(encoded,decoded,styles,indents,alignments,spacings,lists,presets));
        assert(decoded==paragraphs);
        for(std::size_t p=0;p<paragraphs.size();p+=2)
            assert(alignments.at(p)==align(p) && spacings.at(p)==space(p));
        bool complex=false;
        std::string dense="{\\rtf1 ";
        for(std::size_t i=0;i<=MAX_DOCUMENT_BREAKS;++i) dense+="\\line ";
        dense+="}";
        assert(!parseRtfDocument(dense,decoded,styles,indents,alignments,spacings,lists,presets,0,false,&complex) && complex);
        dense="{\\rtf1 ";
        for(std::size_t i=0;i<=MAX_DOCUMENT_RUNS;++i) dense+=(i%2?"\\b a":"\\b0 a");
        dense+="}";
        assert(!parseRtfDocument(dense,decoded,styles,indents,alignments,spacings,lists,presets,0,false,&complex) && complex);
    }
    assert(safeBrowserName("Prueba.RTF") && safeBrowserName("a.txt"));
    assert(!safeBrowserName("../a.rtf") && !safeBrowserName("a.exe"));
    assert(isProtectedLicensePath("sdmc:/3ds/Laura/LICENSE.RTF"));
    assert(scopedDocumentPath("sdmc:/3ds/Laura/a.rtf"));
    assert(!scopedDocumentPath("sdmc:/3ds/Laura/sub/a.rtf"));
    std::string plain;
    assert(parsePlainDocument("\xef\xbb\xbf" "año\r\nfin",plain) && plain=="año\nfin");
    assert(!parsePlainDocument("\xc3",plain));
    assert(!parsePlainDocument(std::string("a\0b",3),plain));
    const std::string path="/tmp/laura-storage-host-test.txt";
    assert(writeAtomicTextFile(path,"first"));
    assert(writeAtomicTextFile(path,"second"));
    std::ifstream file(path,std::ios::binary);
    const std::string data((std::istreambuf_iterator<char>(file)),{});
    assert(data=="second");
    file.close();
    const auto backup=path+".bak",temp=path+".tmp";
    assert(std::rename(path.c_str(),backup.c_str())==0);
    std::ofstream(temp)<<"partial";
    assert(restoreInterruptedWrite(path));
    const auto read=[&]() {
        std::ifstream in(path,std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(in),{});
    };
    assert(read()=="second");
    std::ofstream(backup)<<"older";
    assert(restoreInterruptedWrite(path) && read()=="second");
    assert(!std::ifstream(backup));
    std::remove(path.c_str());
    assert(!restoreInterruptedWrite(path)); // .tmp alone is not committed
    assert(!sessionClosedCleanly(path));
    assert(createExclusiveTextFile(path,"existing"));
    assert(!createExclusiveTextFile(path,"replacement") && read()=="existing");
    assert(std::remove(path.c_str())==0);
    assert(saveAtomicTextFile(path+"/missing","x")==AtomicWriteResult::CreateFailed);
    assert(saveAtomicTextFile(path,"")==AtomicWriteResult::Saved && read().empty());
    for(const char* state:{"","OPEN","CLOSE","CLOSED!"}) {
        assert(writeAtomicTextFile(path,state));
        assert(!sessionClosedCleanly(path));
    }
    assert(writeAtomicTextFile(path,"CLOSED") && sessionClosedCleanly(path));
    std::remove(path.c_str());
}
