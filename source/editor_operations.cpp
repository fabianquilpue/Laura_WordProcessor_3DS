#include "editor_operations.hpp"
#include <iterator>
#include <utility>

void shiftCharacterStylesForInsertion(std::map<std::size_t,TextStyle>& characterStyles,std::size_t p,std::size_t length)
{
    if(!length) return;
    auto hint=characterStyles.end();
    while(hint!=characterStyles.begin())
    {
        auto previous=std::prev(hint);
        if(previous->first<p) break;
        auto node=characterStyles.extract(previous);
        node.key()+=length;
        hint=characterStyles.insert(hint,std::move(node));
    }
}

void eraseCharacterStyleRange(std::map<std::size_t,TextStyle>& characterStyles,std::size_t a,std::size_t b)
{
    if(b<=a) return;
    auto it=characterStyles.lower_bound(b);
    characterStyles.erase(characterStyles.lower_bound(a),it);
    while(it!=characterStyles.end())
    {
        auto current=it++;
        auto node=characterStyles.extract(current);
        node.key()-=b-a;
        characterStyles.insert(it,std::move(node));
    }
}

std::string composeDeadKey(const std::string& dead,const std::string& value)
{
    struct C
    {
        const char*d;
        const char*l;
        const char*r;
    };

    static const C combos[]={
        {"´","a","á"},{"´","e","é"},{"´","i","í"},{"´","o","ó"},{"´","u","ú"},
        {"´","A","Á"},{"´","E","É"},{"´","I","Í"},{"´","O","Ó"},{"´","U","Ú"},
        {"¨","u","ü"},{"¨","U","Ü"},
        {"`","a","à"},{"`","e","è"},{"`","i","ì"},{"`","o","ò"},{"`","u","ù"},
        {"^","a","â"},{"^","e","ê"},{"^","i","î"},{"^","o","ô"},{"^","u","û"}
    };

    std::string result=dead+value;

    for(const C& c:combos)
    {
        if(dead==c.d && value==c.l)
        {
            result=c.r;
            break;
        }
    }
    return result;
}
