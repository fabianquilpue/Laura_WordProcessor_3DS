#include "character_styles.hpp"
#include <limits>
namespace laura {
void CharacterStyles::clear() noexcept {
    runs_.clear(); legacy_.clear(); legacyMode_=false;
}
const TextStyle* CharacterStyles::find(const std::string& text,std::size_t p) const noexcept {
    if(legacyMode_) {
        const auto it=legacy_.find(p);
        return it==legacy_.end()?nullptr:&it->second;
    }
    return boundary(text,p)?runs_.find(p):nullptr;
}
void CharacterStyles::useLegacy(const std::string& text) {
    if(legacyMode_) return;
    forEachKey(text,0,std::string::npos,[&](std::size_t p,const TextStyle& s){legacy_.emplace(p,s);});
    runs_.clear(); legacyMode_=true;
}
void CharacterStyles::set(const std::string& text,std::size_t p,const TextStyle& style) {
    const TextStyle value=style;
    if(!legacyMode_ && !boundary(text,p)) useLegacy(text);
    if(legacyMode_) legacy_[p]=value;
    else runs_.assign(p,nextUTF8(text,p),value);
}
void CharacterStyles::importLegacy(const std::string& text,LegacyMap&& styles) {
    clear();
    for(const auto& entry:styles) {
        if(!boundary(text,entry.first)) {
            runs_.clear(); legacy_=std::move(styles); legacyMode_=true; return;
        }
        runs_.assign(entry.first,nextUTF8(text,entry.first),entry.second);
    }
    styles.clear();
}
void CharacterStyles::insert(std::size_t p,std::size_t length) {
    if(!length) return;
    if(!legacyMode_) { runs_.insert(p,length); return; }
    auto hint=legacy_.end();
    while(hint!=legacy_.begin()) {
        auto previous=std::prev(hint);
        if(previous->first<p) break;
        auto node=legacy_.extract(previous);
        node.key()+=length;
        hint=legacy_.insert(hint,std::move(node));
    }
}
void CharacterStyles::erase(std::size_t a,std::size_t b) {
    if(b<=a) return;
    if(!legacyMode_) { runs_.erase(a,b); return; }
    auto it=legacy_.lower_bound(b);
    legacy_.erase(legacy_.lower_bound(a),it);
    while(it!=legacy_.end()) {
        auto current=it++;
        auto node=legacy_.extract(current);
        node.key()-=b-a;
        legacy_.insert(it,std::move(node));
    }
}
bool CharacterStyles::hasInteriorKeys(std::size_t a,std::size_t b) const {
    if(!legacyMode_) return false;
    auto it=legacy_.upper_bound(a);
    return it!=legacy_.end() && it->first<b;
}
void CharacterStyles::eraseLegacyBackspace(std::size_t a,std::size_t b) {
    if(!legacyMode_) { runs_.erase(a,b); return; }
    LegacyMap result;
    for(const auto& entry:legacy_) {
        if(entry.first<a) result[entry.first]=entry.second;
        else if(entry.first>a) result[entry.first-(b-a)]=entry.second;
    }
    legacy_.swap(result);
}
void CharacterStyles::restoreSpan(const std::string& text,std::size_t first,std::size_t last,const TextStyle& style) {
    if(!legacyMode_ && boundary(text,first) && boundary(text,last)) {
        const auto end=nextUTF8(text,last);
        const auto& spans=runs_.runs();
        auto it=std::lower_bound(spans.begin(),spans.end(),first,
            [](const FormatRun& r,std::size_t p){return r.end<=p;});
        if(it==spans.end() || it->begin>=end) {
            runs_.assign(first,end,style); return;
        }
    }
    for(std::size_t p=first;;) {
        if(!find(text,p)) set(text,p,style);
        if(p==last) break;
        const auto next=nextUTF8(text,p);
        if(next<=p || next>last) { if(!find(text,last)) set(text,last,style); break; }
        p=next;
    }
}

CharacterStyles CharacterStyles::slice(const std::string& text,std::size_t a,std::size_t b) const {
    CharacterStyles result;
    if(a>=b || b>text.size()) return result;
    if(!legacyMode_ && boundary(text,a) && (b==text.size() || boundary(text,b))) {
        const auto& spans=runs_.runs();
        auto it=std::lower_bound(spans.begin(),spans.end(),a,
            [](const FormatRun& r,std::size_t p){return r.end<=p;});
        for(;it!=spans.end() && it->begin<b;++it)
            result.runs_.assign(std::max(a,it->begin)-a,std::min(b,it->end)-a,it->style);
    } else {
        // Preserve exact legacy keys, even when the first selected byte
        // is itself a continuation byte.
        result.legacyMode_=true;
        forEachKey(text,a,b,[&](std::size_t p,const TextStyle& st){
            result.legacy_.emplace(p-a,st);
        });
    }
    return result;
}
void CharacterStyles::overlay(const std::string& text,std::size_t start,const std::string& sourceText,
                              const CharacterStyles& source) {
    if(this==&source) {
        const CharacterStyles copy=source;
        overlay(text,start,sourceText,copy); return;
    }
    if(!legacyMode_ && !source.legacyMode_ && start<=text.size() &&
       sourceText.size()<=text.size()-start &&
       (sourceText.empty() || boundary(text,start)) &&
       (start+sourceText.size()==text.size() || boundary(text,start+sourceText.size()))) {
        for(const auto& span:source.runs_.runs())
            runs_.assign(start+span.begin,start+span.end,span.style);
    } else {
        source.forEachKey(sourceText,0,std::string::npos,[&](std::size_t p,const TextStyle& st){
            set(text,start+p,st);
        });
    }
}
void CharacterStyles::normalizeSpecialItalic() {
    if(legacyMode_) {
        for(auto& entry:legacy_)
            if(entry.second.family==FONT_SPECIAL) entry.second.italic=false;
        return;
    }
    FormatRuns normalized;
    for(const auto& span:runs_.runs()) {
        TextStyle st=span.style;
        if(st.family==FONT_SPECIAL) st.italic=false;
        normalized.assign(span.begin,span.end,st);
    }
    runs_=std::move(normalized);
}

}
