#include "editor_rtf.hpp"
#include "editor_storage.hpp"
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
    std::string input="Hola ñ!";
    laura::CharacterStyles original;
    TextStyle fallback;
    TextStyle bold=fallback; bold.bold=true; bold.color=0xff123456u;
    original.set(input,0,bold);
    const RtfDocumentView view{input,original,fallback,false,endParagraph,zero,zero,zero,spacing,zero,absent};
    std::string encoded,decoded;
    std::map<std::size_t,TextStyle> styles;
    std::map<std::size_t,int> indents,alignments,lists,presets;
    std::map<std::size_t,float> spacings;
    assert(buildRtfDocument(view,encoded));
    assert(parseRtfDocument(encoded,decoded,styles,indents,alignments,spacings,lists,presets));
    assert(decoded==input);
    assert(styles.at(0).bold && styles.at(0).color==bold.color);
    assert(!styles.at(1).bold);
    assert(!parseRtfDocument("not rtf",decoded,styles,indents,alignments,spacings,lists,presets));
    assert(!parseRtfDocument("{\\rtf1 unfinished",decoded,styles,indents,alignments,spacings,lists,presets));
    assert(safeBrowserName("Prueba.RTF") && safeBrowserName("a.txt"));
    assert(!safeBrowserName("../a.rtf") && !safeBrowserName("a.exe"));
    assert(isProtectedLicensePath("sdmc:/3ds/Laura/LICENSE.RTF"));
    assert(scopedDocumentPath("sdmc:/3ds/Laura/a.rtf"));
    assert(!scopedDocumentPath("sdmc:/3ds/Laura/sub/a.rtf"));
    const std::string path="/tmp/laura-storage-host-test.txt";
    assert(writeAtomicTextFile(path,"first"));
    assert(writeAtomicTextFile(path,"second"));
    std::ifstream file(path,std::ios::binary);
    const std::string data((std::istreambuf_iterator<char>(file)),{});
    assert(data=="second");
    file.close();
    std::remove(path.c_str());
}
