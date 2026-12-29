#pragma once
#include "text_style.hpp"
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
