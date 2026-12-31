#pragma once
#include "character_styles.hpp"
#include <algorithm>
#include "editor_document_config.hpp"
#include <cstddef>
#include <cstdint>
#include <map>
#include <iterator>
#include <string>
#include <vector>
#include <utility>

void shiftCharacterStylesForInsertion(std::map<std::size_t,TextStyle>& characterStyles,std::size_t p,std::size_t length);
void eraseCharacterStyleRange(std::map<std::size_t,TextStyle>& characterStyles,std::size_t a,std::size_t b);
std::string composeDeadKey(const std::string& dead,const std::string& value);

// Move from right to left so an insertion never collides with an old key.
template<class T>
void shiftParagraphMapAfterInsertion(std::map<std::size_t,T>& entries,
                                     std::size_t position,std::size_t length)
{
    auto hint=entries.end();
    while(hint!=entries.begin())
    {
        auto current=std::prev(hint);
        if(current->first<=position) break;
        auto node=entries.extract(current);
        node.key()+=length;
        hint=entries.insert(hint,std::move(node));
    }
}

// Keep the paragraph at a, discard starts in (a,b], then shift later nodes in place.
template<class T>
void shiftParagraphMapAfterDeletion(std::map<std::size_t,T>& entries,
                                     std::size_t a,std::size_t b)
{
    if(b<=a) return;
    auto it=entries.upper_bound(b);
    entries.erase(entries.upper_bound(a),it);
    while(it!=entries.end())
    {
        auto current=it++;
        auto node=entries.extract(current);
        node.key()-=b-a;
        entries.insert(it,std::move(node));
    }
}

// All lengths are UTF-8 bytes. Check a batch before changing selection or history.
inline bool editFits(std::size_t size,std::size_t removed,std::size_t added,std::size_t count=1)
{
    if(size>MAX_DECODED_DOCUMENT_BYTES || (removed && count>size/removed)) return false;
    return added<=removed || count<=(MAX_DECODED_DOCUMENT_BYTES-size)/(added-removed);
}

// A skipped input frame disarms repetition, even if the key stays down in a menu.
struct EditRepeat
{
    std::uint64_t next=0;
    bool poll(bool pressed,bool held,std::uint64_t now,std::uint64_t delay,std::uint64_t interval)
    {
        if(pressed) { next=now+delay; return true; }
        if(!held) next=0;
        if(!next || now<next) return false;
        next=now+interval;
        return true;
    }
};

// Sorted, non-overlapping UTF-8 matches, with no hard breaks in either term.
// The caller checks editFits before creating a history entry.
void replaceInlineMatches(std::string& text,laura::CharacterStyles* styles,
    const std::vector<std::size_t>& matches,std::size_t removed,const std::string& replacement,
    const TextStyle& fallback,void (*progress)()=nullptr);

// A match at the beginning of a paragraph leaves that paragraph's key in place.
template<class T>
void rebaseParagraphs(std::map<std::size_t,T>& entries,const std::vector<std::size_t>& matches,
                      std::size_t removed,std::size_t added)
{
    if(removed==added || matches.empty() || entries.empty()) return;
    std::map<std::size_t,T> moved;
    auto it=entries.upper_bound(matches.front());
    while(it!=entries.end())
    {
        auto node=entries.extract(it++);
        const std::size_t before=std::lower_bound(matches.begin(),matches.end(),node.key())-matches.begin();
        node.key()=node.key()-before*removed+before*added;
        moved.insert(moved.end(),std::move(node));
    }
    while(!moved.empty()) entries.insert(entries.end(),moved.extract(moved.begin()));
}
