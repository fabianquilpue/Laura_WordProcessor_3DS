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

    source.characterStyles.forEachKey(source.document,a,b,[&](std::size_t p,const TextStyle& st){
        clipboard.styles.emplace(p-a,st);
    });
    return true;
}

void applyClipboardFormat(const ClipboardData& clipboard,const ClipboardDestination& target,std::size_t start)
{
    for(const auto& e:clipboard.styles)
        target.characterStyles.set(target.document,start+e.first,e.second);
    std::map<int,int> remappedIds;
    int nextListId=0;
    for(const auto& e:target.paragraphListIds) nextListId=std::max(nextListId,e.second/LIST_ID_BASE);
    for(const auto& e:clipboard.listIds)
    {
        int destinationId=0;
        if(e.second>0)
        {
            auto mapped=remappedIds.find(e.second);
            if(mapped==remappedIds.end())
                mapped=remappedIds.emplace(e.second,(++nextListId)*LIST_ID_BASE+listStyleOf(e.second)).first;
            destinationId=mapped->second;
        }
        const std::size_t destination=target.getParagraphStart(start+e.first);
        if(destinationId>0) target.paragraphListIds[destination]=destinationId;
        else target.paragraphListIds.erase(destination);
    }
    for(const auto& e:clipboard.paragraphStyles)
    {
        const std::size_t destination=target.getParagraphStart(start+e.first);
        if(e.second.id>=0)
        {
            target.paragraphTextStyles[destination]=e.second.id;
            target.paragraphAlignments[destination]=e.second.alignment;
            target.paragraphIndents[destination]=e.second.indent;
            target.paragraphLineSpacing[destination]=e.second.spacing;
        }
        else target.paragraphTextStyles.erase(destination);
    }
}
