#pragma once
#include "text_style.hpp"
#include "character_styles.hpp"
#include <map>
#include <string>
#include <cstddef>

struct RtfDocumentView
{
    const std::string& document;
    const laura::CharacterStyles& characterStyles;
    TextStyle fallbackStyle;
    bool plainTextMode;
    std::size_t (*getParagraphEnd)(std::size_t);
    int (*getParagraphListId)(std::size_t);
    int (*getParagraphAlignment)(std::size_t);
    int (*getParagraphIndent)(std::size_t);
    float (*getParagraphSpacing)(std::size_t);
    int (*getParagraphTextStyle)(std::size_t);
    int (*explicitParagraphStyle)(std::size_t);
};
bool buildRtfDocument(const RtfDocumentView& view,std::string& out);
bool parseRtfDocument(const std::string& input,std::string& out,
                      laura::CharacterStyles& styles,
                      std::map<std::size_t,int>& indents,
                      std::map<std::size_t,int>& alignments,
                      std::map<std::size_t,float>& spacings,
                      std::map<std::size_t,int>& listIds,
                      std::map<std::size_t,int>& textStyleIds,
                      std::size_t previewLimit=0,bool truncatedInput=false,bool* tooComplex=nullptr,void (*progress)()=nullptr);
