#include "editor_history.hpp"
#include "editor_clipboard.hpp"
#include "editor_operations.hpp"
#include <cassert>
#include <utility>
namespace {
std::size_t start(std::size_t) { return 0; }
std::size_t end(std::size_t) { return 4; }
int list(std::size_t) { return 19; }
int preset(std::size_t) { return 2; }
int zero(std::size_t) { return 0; }
float spacing(std::size_t) { return 1.0f; }
}
int main()
{
    const std::string text="año";
    TextStyle bold; bold.bold=true;
    std::map<std::size_t,TextStyle> styles{{0,bold},{1,bold},{3,bold}};
    const auto runs=captureHistoryStyles(text,styles,0,std::string::npos);
    assert(runs.size()==1 && runs[0].first==0 && runs[0].last==3);
    std::map<std::size_t,TextStyle> restored;
    restoreHistoryStyles(text,restored,runs,true);
    assert(restored.size()==3 && restored.at(1).bold);
    shiftCharacterStylesForInsertion(restored,1,2);
    assert(restored.count(3) && restored.count(5) && !restored.count(1));
    eraseCharacterStyleRange(restored,1,3);
    assert(restored.size()==3 && restored.count(1) && restored.count(3));
    ClipboardData clip;
    const ClipboardSource source{text,styles,start,end,list,preset,zero,zero,spacing};
    assert(copySelection(clip,source,1,4));
    assert(clip.text=="ño" && clip.styles.at(0).bold && clip.styles.count(2));
    std::map<std::size_t,int> lists,presets,alignments,indents;
    std::map<std::size_t,float> spacings;
    restored.clear();
    const ClipboardDestination dest{restored,lists,presets,alignments,indents,spacings,start};
    applyClipboardFormat(clip,dest,0);
    assert(lists.at(0)==19 && presets.at(0)==2 && restored.at(2).bold);
    assert(composeDeadKey("´","a")=="á");
    assert(composeDeadKey("¨","U")=="Ü");
    assert(composeDeadKey("´","z")=="´z");
    EditorSnapshot snap{};
    snap.differential=true; snap.editPosition=2; snap.replaceLength=2;
    assert(historyTargetValid(snap,4) && !historyTargetValid(snap,3));
    std::vector<EditorSnapshot> undo,redo;
    for(int i=0;i<110;++i) storeHistorySnapshot(undo,redo,EditorSnapshot{});
    assert(undo.size()==100);
}
