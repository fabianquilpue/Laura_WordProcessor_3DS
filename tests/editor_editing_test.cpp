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
    constexpr auto limit=MAX_DECODED_DOCUMENT_BYTES;
    assert(editFits(limit-1,0,1));
    assert(!editFits(limit,0,1));
    assert(!editFits(limit-1,0,std::string("ñ").size()));
    assert(editFits(limit,2,std::string("ñ").size()));
    assert(editFits(limit,10,0));
    assert(editFits(limit-6,2,4,3));
    assert(!editFits(limit-5,2,4,3));
    assert(!editFits(limit,0,static_cast<std::size_t>(-1),2));
    assert(editFits(limit,2,1,limit/2));
    assert(!editFits(limit,2,1,limit/2+1));

    EditRepeat key;
    assert(!key.poll(false,true,1000,350,65)); // held in another screen
    assert(key.poll(true,true,1100,350,65));
    assert(!key.poll(false,true,1449,350,65));
    assert(key.poll(false,true,1450,350,65));
    assert(!key.poll(false,true,1514,350,65));
    assert(key.poll(false,true,1515,350,65));
    assert(!key.poll(false,false,1516,350,65));
    assert(!key.poll(false,true,2000,350,65));
    assert(key.poll(true,true,2010,350,65));
    key={}; // modal frame
    assert(!key.poll(false,true,2900,350,65));

    // Compare deletion against the former copy-based paragraph map update.
    const std::map<std::size_t,int> original{{0,1},{2,2},{5,3},{6,4},{11,5},{19,6}};
    for(std::size_t a=0;a<=20;++a)
        for(std::size_t b=a;b<=20;++b)
        {
            auto actual=original;
            std::map<std::size_t,int> expected;
            for(const auto& entry:original)
                if(entry.first<=a || entry.first>b)
                    expected[entry.first>b?entry.first-(b-a):entry.first]=entry.second;
            shiftParagraphMapAfterDeletion(actual,a,b);
            assert(actual==expected);
            actual=original;
            expected.clear();
            for(const auto& entry:original)
                expected[entry.first>a?entry.first+b-a:entry.first]=entry.second;
            shiftParagraphMapAfterInsertion(actual,a,b-a);
            assert(actual==expected);
            shiftParagraphMapAfterDeletion(actual,a,b);
            assert(actual==original);
        }
    const std::string text="año";
    TextStyle bold; bold.bold=true;
    laura::CharacterStyles styles;
    styles.set(text,0,bold); styles.set(text,1,bold); styles.set(text,3,bold);
    const auto runs=captureHistoryStyles(text,styles,0,std::string::npos);
    assert(runs.size()==1 && runs[0].first==0 && runs[0].last==3);
    assert(captureHistoryStyles(text,styles,1,1).empty());
    const auto middle=captureHistoryStyles(text,styles,1,3);
    assert(middle.size()==1 && middle[0].first==1 && middle[0].last==1);
    laura::CharacterStyles mixed;
    mixed.set(text,0,bold);
    mixed.set(text,3,bold);
    assert(captureHistoryStyles(text,mixed,1,3).empty());
    const auto tail=captureHistoryStyles(text,mixed,3,4);
    assert(tail.size()==1 && tail[0].first==3 && tail[0].last==3 && tail[0].style.bold);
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
    assert(clip.text=="ño" && clip.styles.find(clip.text,0)->bold && clip.styles.find(clip.text,2));
    assert(clip.styles.spans().runs().size()==1);
    std::map<std::size_t,int> lists,presets,alignments,indents;
    std::map<std::size_t,float> spacings;
    restored.clear();
    const ClipboardDestination dest{clip.text,restored,lists,presets,alignments,indents,spacings,start};
    applyClipboardFormat(clip,dest,0);
    assert(lists.at(0)==19 && presets.at(0)==2 && restored.find(clip.text,2)->bold);
    // A copied implicit gap must preserve the destination's typing style.
    laura::CharacterStyles sparse, target;
    sparse.set(text,1,bold);
    TextStyle italic; italic.italic=true;
    for(std::size_t p=0;p<text.size();p=nextUTF8(text,p)) target.set(text,p,italic);
    target.overlay(text,0,text,sparse);
    assert(target.find(text,0)->italic && target.find(text,1)->bold && target.find(text,3)->italic);
    auto sliced=sparse.slice(text,1,4);
    assert(sliced.spans().runs().size()==1 && sliced.find("ño",0)->bold && !sliced.find("ño",2));
    laura::CharacterStyles unusual;
    unusual.set(text,1,bold); unusual.set(text,2,italic);
    auto unusualClip=unusual.slice(text,1,4);
    assert(unusualClip.usesLegacyKeys() && unusualClip.find("ño",1)->italic);
    target.overlay(text,1,"ño",unusualClip);
    assert(target.usesLegacyKeys() && target.find(text,2)->italic);
    TextStyle special; special.family=FONT_SPECIAL; special.italic=true;
    sparse.clear(); sparse.set(text,0,special);
    sparse.normalizeSpecialItalic();
    assert(!sparse.find(text,0)->italic);
    assert(composeDeadKey("´","a")=="á");
    assert(composeDeadKey("¨","U")=="Ü");
    assert(composeDeadKey("´","z")=="´z");
    // Undo and redo a multibyte insertion with distinct neighboring styles.
    std::string live=text;
    laura::CharacterStyles active;
    active.set(live,0,bold);
    active.set(live,1,italic);
    active.set(live,3,bold);
    EditorSnapshot edit{};
    edit.differential=true;
    edit.editPosition=1;
    edit.replaceLength=2;
    for(int i=0;i<10;++i) {
        exchangeHistoryContent(edit,live,active);
        assert(live=="ao" && edit.document=="ñ" && edit.replaceLength==0);
        assert(active.find(live,0)->bold && active.find(live,1)->bold);
        exchangeHistoryContent(edit,live,active);
        assert(live==text && edit.document.empty() && edit.replaceLength==2);
        assert(active.find(live,1)->italic && active.find(live,3)->bold);
    }
    EditorSnapshot full{};
    full.document="otro";
    live.reserve(4096);
    exchangeHistoryContent(full,live,active);
    assert(live=="otro" && active.empty() && full.document==text);
    assert(full.document.capacity()<4096);
    exchangeHistoryContent(full,live,active);
    assert(live==text && active.find(live,1)->italic && full.document=="otro");
    EditorSnapshot snap{};
    snap.differential=true; snap.editPosition=2; snap.replaceLength=2;
    assert(historyTargetValid(snap,4) && !historyTargetValid(snap,3));
    std::vector<EditorSnapshot> undo,redo;
    for(int i=0;i<110;++i) storeHistorySnapshot(undo,redo,EditorSnapshot{});
    assert(undo.size()==100);
}
