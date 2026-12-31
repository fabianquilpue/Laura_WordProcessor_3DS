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

void replaceInlineMatches(std::string& text,laura::CharacterStyles* styles,
    const std::vector<std::size_t>& matches,std::size_t removed,const std::string& replacement,
    const TextStyle& fallback,void (*progress)())
{
    if(matches.empty()) return;
    std::string result;
    result.reserve(text.size()-removed*matches.size()+replacement.size()*matches.size());
    laura::CharacterStyles rebuilt;
    std::size_t source=0,run=0;
    const auto appendStyle=[&](std::size_t begin,std::size_t end,const TextStyle& style){
        if(begin<end) rebuilt.restoreSpan(result,begin,previousUTF8(result,end),style);
    };
    // Copy surviving portions of the old runs, leaving implicit gaps unstyled.
    const auto copyUntil=[&](std::size_t stop){
        const auto base=result.size();
        result.append(text,source,stop-source);
        if(!styles) return;
        const auto& spans=styles->spans().runs();
        while(run<spans.size() && spans[run].begin<stop)
        {
            const auto& span=spans[run];
            if(span.end>source)
                appendStyle(base+(std::max(source,span.begin)-source),
                            base+(std::min(stop,span.end)-source),span.style);
            if(span.end>stop) break;
            ++run;
        }
    };
    unsigned work=0;
    for(const auto at:matches)
    {
        copyUntil(at);
        const auto begin=result.size();
        result+=replacement;
        if(styles && !replacement.empty())
        {
            const auto& spans=styles->spans().runs();
            const bool styled=run<spans.size() && spans[run].begin<=at && at<spans[run].end;
            appendStyle(begin,result.size(),styled?spans[run].style:fallback);
        }
        source=at+removed;
        if(progress && ++work%1024==0) progress();
    }
    copyUntil(text.size());
    text.swap(result);
    if(styles) *styles=std::move(rebuilt);
}
