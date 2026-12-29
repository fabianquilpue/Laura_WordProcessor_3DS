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
    const std::string longRtf="{\\rtf1\\ansi "+std::string(100000,'a')+"}";
    assert(parseRtfDocument(longRtf,decoded,styles,indents,alignments,spacings,lists,presets));
    assert(decoded.size()==100000 && !styles.usesLegacyKeys() && styles.spans().runs().size()==1);
    const std::string rawRtf="{\\rtf1\\ansi ñ}";
    assert(parseRtfDocument(rawRtf,decoded,styles,indents,alignments,spacings,lists,presets));
    assert(decoded=="ñ" && styles.usesLegacyKeys() && styles.find(decoded,0) && styles.find(decoded,1));
    assert(parseRtfDocument("{\\rtf1\\ansi "+std::string(2048,'x')+"}",decoded,styles,indents,alignments,spacings,lists,presets,1024,true));
    assert(decoded.size()==1024 && styles.spans().runs().size()==1);
    assert(!parseRtfDocument("not rtf",decoded,styles,indents,alignments,spacings,lists,presets));
    assert(!parseRtfDocument("{\\rtf1 unfinished",decoded,styles,indents,alignments,spacings,lists,presets));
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
    for(const char* state:{"","OPEN","CLOSE","CLOSED!"}) {
        assert(writeAtomicTextFile(path,state));
        assert(!sessionClosedCleanly(path));
    }
    assert(writeAtomicTextFile(path,"CLOSED") && sessionClosedCleanly(path));
    std::remove(path.c_str());
}
