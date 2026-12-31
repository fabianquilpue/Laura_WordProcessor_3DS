#include "editor_history.hpp"
#include "text_utils.hpp"
#include <utility>
namespace {
constexpr std::size_t MAX_HISTORY = 100;
constexpr std::size_t HISTORY_BUDGET_BYTES=8u*1024u*1024u;
}

std::vector<HistoryStyleRun> captureHistoryStyles(const std::string& document,
        const laura::CharacterStyles& characterStyles,std::size_t begin,std::size_t end)
{
    std::vector<HistoryStyleRun> runs;
    if(begin>=end) return runs;
    if(!characterStyles.usesLegacyKeys()) {
        const auto& styles=characterStyles.spans();
        const auto& spans=styles.runs();
        for(auto i=styles.firstAffected(begin);i<spans.size();++i) {
            const auto& span=spans[i];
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
                nextUTF8(document,runs.back().last)==p && laura::equalStyle(runs.back().style,st))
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

void exchangeHistoryContent(EditorSnapshot& entry,std::string& document,laura::CharacterStyles& styles)
{
    const auto begin=entry.differential?entry.editPosition:0;
    const auto end=entry.differential?begin+entry.replaceLength:document.size();
    auto inverseStyles=captureHistoryStyles(document,styles,begin,end);
    if(entry.differential)
    {
        auto removed=document.substr(begin,entry.replaceLength);
        document.replace(begin,entry.replaceLength,entry.document);
        styles.erase(begin,end);
        styles.insert(begin,entry.document.size());
        entry.replaceLength=entry.document.size();
        entry.document=std::move(removed);
    }
    else
    {
        // Keep unused editing capacity out of the history budget.
        if(document.capacity()>document.size())
        {
            std::string compact(document);
            document=std::move(entry.document);
            entry.document=std::move(compact);
        }
        else document.swap(entry.document);
    }
    restoreHistoryStyles(document,styles,entry.characterStyles,!entry.differential);
    entry.characterStyles=std::move(inverseStyles);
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
