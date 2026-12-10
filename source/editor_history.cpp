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
        const std::map<std::size_t,TextStyle>& characterStyles,std::size_t begin,std::size_t end)
{
    std::vector<HistoryStyleRun> runs;
    for(auto it=characterStyles.lower_bound(begin);it!=characterStyles.end() && it->first<end;++it)
    {
        const auto& entry=*it;
        if(!runs.empty() && runs.back().last<document.size() &&
           entry.first<document.size() &&
           nextUTF8(document,runs.back().last)==entry.first &&
           sameHistoryStyle(runs.back().style,entry.second))
            runs.back().last=entry.first;
        else
            runs.push_back({entry.first,entry.first,entry.second});
    }
    return runs;
}

void restoreHistoryStyles(const std::string& document,std::map<std::size_t,TextStyle>& characterStyles,
        const std::vector<HistoryStyleRun>& runs,bool clear)
{
    if(clear) characterStyles.clear();
    for(const auto& run:runs)
    {
        const auto hint=characterStyles.lower_bound(run.first);
        for(std::size_t p=run.first;;)
        {
            characterStyles.emplace_hint(hint,p,run.style);
            if(p==run.last) break;
            p=nextUTF8(document,p);
        }
    }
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
