#include "editor_clipboard.hpp"
#include "editor_document_config.hpp"
#include <algorithm>

bool copySelection(ClipboardData& clipboard,const ClipboardSource& source,std::size_t a,std::size_t b)
{
    if(a>=b || b>source.document.size()) return false;
    clipboard.text=source.document.substr(a,b-a);
    clipboard.styles.clear();
    clipboard.listIds.clear();
    clipboard.paragraphStyles.clear();
    const std::size_t firstParagraph=source.getParagraphStart(a);
    for(std::size_t paragraph=firstParagraph;paragraph<b;)
    {
        const std::size_t offset=paragraph<=a?0:paragraph-a;
        clipboard.listIds[offset]=source.getParagraphListId(paragraph);
        clipboard.paragraphStyles[offset]={source.explicitParagraphStyle(paragraph),source.getParagraphAlignment(paragraph),
                                           source.getParagraphIndent(paragraph),source.getParagraphSpacing(paragraph)};
        const std::size_t end=source.getParagraphEnd(paragraph);
        if(end>=b || end>=source.document.size()) break;
        paragraph=end+1;
    }

    clipboard.styles=source.characterStyles.slice(source.document,a,b);
    return true;
}

void applyClipboardFormat(const ClipboardData& clipboard,const ClipboardDestination& target,std::size_t start)
{
    target.characterStyles.overlay(target.document,start,clipboard.text,clipboard.styles);
    // A fragment sharing a paragraph with existing text keeps the destination's
    // paragraph settings. Its individual character styles still travel with it.
    const auto end=start+clipboard.text.size();
    const auto first=target.getParagraphStart(start);
    const auto last=target.getParagraphStart(end);
    const bool hasSuffix=end<target.document.size() && target.document[end]!='\n' && target.document[end]!='\f';
    const auto ownsParagraph=[&](std::size_t offset){
        return (offset!=0 || first==start) && (!hasSuffix || start+offset<last);
    };
    std::map<int,int> remappedIds;
    int nextListId=0;
    for(const auto& e:target.paragraphListIds) nextListId=std::max(nextListId,e.second/LIST_ID_BASE);
    for(const auto& e:clipboard.listIds)
    {
        if(!ownsParagraph(e.first)) continue;
        int destinationId=0;
        if(e.second>0)
        {
            auto mapped=remappedIds.find(e.second);
            if(mapped==remappedIds.end())
                mapped=remappedIds.emplace(e.second,(++nextListId)*LIST_ID_BASE+listStyleOf(e.second)).first;
            destinationId=mapped->second;
        }
        const std::size_t destination=start+e.first;
        if(destinationId>0) target.paragraphListIds[destination]=destinationId;
        else target.paragraphListIds.erase(destination);
    }
    for(const auto& e:clipboard.paragraphStyles)
    {
        if(!ownsParagraph(e.first)) continue;
        const auto destination=start+e.first;
        if(e.second.id>=0) target.paragraphTextStyles[destination]=e.second.id;
        else target.paragraphTextStyles.erase(destination);
        target.paragraphAlignments[destination]=e.second.alignment;
        target.paragraphIndents[destination]=e.second.indent;
        target.paragraphLineSpacing[destination]=e.second.spacing;
    }
}
