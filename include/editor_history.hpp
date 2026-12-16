#pragma once
#include "text_style.hpp"
#include "character_styles.hpp"
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

// Inclusive endpoints of a sequence of explicitly styled UTF-8 characters.
// Missing style entries and noncanonical byte keys remain distinct.
struct HistoryStyleRun
{
    std::size_t first,last;
    TextStyle style;
};

struct EditorSnapshot
{
    std::string document;
    std::size_t cursor, anchor;
    bool selection, selectionMode;
    std::map<std::size_t,int> paragraphIndents;
    std::map<std::size_t,int> paragraphAlignments;
    std::map<std::size_t,float> paragraphLineSpacing;
    std::map<std::size_t,int> paragraphListIds,paragraphTextStyles;
    std::vector<HistoryStyleRun> characterStyles;
    bool bold, italic, underline;
    float typingSize;
    std::uint32_t typingColor,typingBackground;
    int typingFamily;
    bool differential=false;
    std::size_t editPosition=0,replaceLength=0;
};

std::vector<HistoryStyleRun> captureHistoryStyles(const std::string& document,
        const laura::CharacterStyles& characterStyles,std::size_t begin,std::size_t end);
void restoreHistoryStyles(const std::string& document,laura::CharacterStyles& characterStyles,
        const std::vector<HistoryStyleRun>& runs,bool clear);
bool historyTargetValid(const EditorSnapshot& state,std::size_t documentSize);
// The caller validates the range first. The entry receives the inverse edit.
void exchangeHistoryContent(EditorSnapshot& entry,std::string& document,laura::CharacterStyles& styles);
std::size_t historySnapshotBytes(const EditorSnapshot& s);
void storeHistorySnapshot(std::vector<EditorSnapshot>& destination,
                          std::vector<EditorSnapshot>& other,EditorSnapshot&& snapshot);
