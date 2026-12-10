#include "editor_history.hpp"
#include "text_utils.hpp"
#include <utility>
namespace {
constexpr std::size_t MAX_HISTORY = 100;
constexpr std::size_t HISTORY_BUDGET_BYTES=8u*1024u*1024u;
}

bool sameHistoryStyle(const TextStyle& a,const TextStyle& b)
{
    return a.bold==b.bold && a.italic==b.italic && a.underline==b.underline &&
        a.size==b.size && a.color==b.color && a.background==b.background && a.family==b.family;
}

std::vector<HistoryStyleRun> captureHistoryStyles(const std::string& document,
        const laura::CharacterStyles& characterStyles,std::size_t begin,std::size_t end)
{
    std::vector<HistoryStyleRun> runs;
    if(!characterStyles.usesLegacyKeys()) {
        for(const auto& span:characterStyles.spans().runs()) {
            if(span.end<=begin) continue;
            if(span.begin>=end) break;
            auto first=std::max(begin,span.begin);
            if(first>span.begin && first<document.size() &&
                (static_cast<unsigned char>(document[first])&0xc0)==0x80) first=nextUTF8(document,first);
            const auto limit=std::min(end,span.end);
            if(first>=limit) continue;
            runs.push_back({first,previousUTF8(document,limit),span.style});
        }
    } else {
        characterStyles.forEachKey(document,begin,end,[&](std::size_t p,const TextStyle& st){
            if(!runs.empty() && runs.back().last<document.size() && p<document.size() &&
                nextUTF8(document,runs.back().last)==p && sameHistoryStyle(runs.back().style,st))
                runs.back().last=p;
            else runs.push_back({p,p,st});
        });
    }
    return runs;
}

void restoreHistoryStyles(const std::string& document,laura::CharacterStyles& characterStyles,
        const std::vector<HistoryStyleRun>& runs,bool clear)
{
    if(clear) characterStyles.clear();
    for(const auto& run:runs) characterStyles.restoreSpan(document,run.first,run.last,run.style);
}

bool historyTargetValid(const EditorSnapshot& state,std::size_t documentSize)
{
    return !state.differential || (state.editPosition<=documentSize &&
        state.replaceLength<=documentSize-state.editPosition);
}

std::size_t historySnapshotBytes(const EditorSnapshot& s)
{
    // Account for allocated contiguous storage and conservatively estimate
    // remaining paragraph-map nodes, not the old per-character tree.
    const std::size_t paragraphNodes=s.paragraphIndents.size()+s.paragraphAlignments.size()+
        s.paragraphLineSpacing.size()+s.paragraphListIds.size()+s.paragraphTextStyles.size();
    return sizeof(EditorSnapshot)+s.document.capacity()+1+
        s.characterStyles.capacity()*sizeof(HistoryStyleRun)+paragraphNodes*64u;
}

void storeHistorySnapshot(std::vector<EditorSnapshot>& destination,
                          std::vector<EditorSnapshot>& other,EditorSnapshot&& snapshot)
{
    const std::size_t bytes=historySnapshotBytes(snapshot);
    if(bytes>HISTORY_BUDGET_BYTES)
    {
        // Never leave a gap through which an undo/redo could skip an edit.
        destination.clear();
        return;
    }
    std::size_t total=bytes;
    for(const auto& entry:destination) total+=historySnapshotBytes(entry);
    for(const auto& entry:other) total+=historySnapshotBytes(entry);
    while(total>HISTORY_BUDGET_BYTES || destination.size()+other.size()>=MAX_HISTORY)
    {
        // The front is the farthest state from the current document.
        auto& discard=!destination.empty()?destination:other;
        if(discard.empty()) break;
        total-=historySnapshotBytes(discard.front());
        discard.erase(discard.begin());
    }
    destination.push_back(std::move(snapshot));
}
