#pragma once
#include "text_style.hpp"
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>
#include <utility>

void shiftCharacterStylesForInsertion(std::map<std::size_t,TextStyle>& characterStyles,std::size_t p,std::size_t length);
void eraseCharacterStyleRange(std::map<std::size_t,TextStyle>& characterStyles,std::size_t a,std::size_t b);
std::string composeDeadKey(const std::string& dead,const std::string& value);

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
