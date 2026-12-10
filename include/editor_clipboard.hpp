#pragma once
#include "text_style.hpp"
#include "character_styles.hpp"
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

struct CopiedParagraphStyle { int id,alignment,indent; float spacing; };

struct ClipboardData
{
    std::string text;
    std::map<std::size_t,TextStyle> styles;
    std::map<std::size_t,int> listIds;
    std::map<std::size_t,CopiedParagraphStyle> paragraphStyles;
};

struct ClipboardSource
{
    const std::string& document;
    const laura::CharacterStyles& characterStyles;
    std::size_t (*getParagraphStart)(std::size_t);
    std::size_t (*getParagraphEnd)(std::size_t);
    int (*getParagraphListId)(std::size_t);
    int (*explicitParagraphStyle)(std::size_t);
    int (*getParagraphAlignment)(std::size_t);
    int (*getParagraphIndent)(std::size_t);
    float (*getParagraphSpacing)(std::size_t);
};
struct ClipboardDestination
{
    const std::string& document;
    laura::CharacterStyles& characterStyles;
    std::map<std::size_t,int>& paragraphListIds;
    std::map<std::size_t,int>& paragraphTextStyles;
    std::map<std::size_t,int>& paragraphAlignments;
    std::map<std::size_t,int>& paragraphIndents;
    std::map<std::size_t,float>& paragraphLineSpacing;
    std::size_t (*getParagraphStart)(std::size_t);
};
bool copySelection(ClipboardData& clipboard,const ClipboardSource& source,std::size_t a,std::size_t b);
void applyClipboardFormat(const ClipboardData& clipboard,const ClipboardDestination& target,std::size_t start);
