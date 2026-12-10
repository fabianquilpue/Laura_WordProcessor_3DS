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
    laura::CharacterStyles styles;
    styles.set(text,0,bold); styles.set(text,1,bold); styles.set(text,3,bold);
    const auto runs=captureHistoryStyles(text,styles,0,std::string::npos);
    assert(runs.size()==1 && runs[0].first==0 && runs[0].last==3);
    laura::CharacterStyles restored;
    restoreHistoryStyles(text,restored,runs,true);
    assert(restored.spans().runs().size()==1 && restored.find(text,1)->bold);
    restored.insert(1,2);
    assert(restored.find("a  ño",3) && restored.find("a  ño",5) && !restored.find("a  ño",1));
    restored.erase(1,3);
    assert(restored.spans().runs().size()==1 && restored.find(text,1) && restored.find(text,3));
    ClipboardData clip;
    const ClipboardSource source{text,styles,start,end,list,preset,zero,zero,spacing};
    assert(copySelection(clip,source,1,4));
    assert(clip.text=="ño" && clip.styles.at(0).bold && clip.styles.count(2));
    std::map<std::size_t,int> lists,presets,alignments,indents;
    std::map<std::size_t,float> spacings;
    restored.clear();
    const ClipboardDestination dest{clip.text,restored,lists,presets,alignments,indents,spacings,start};
    applyClipboardFormat(clip,dest,0);
    assert(lists.at(0)==19 && presets.at(0)==2 && restored.find(clip.text,2)->bold);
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
