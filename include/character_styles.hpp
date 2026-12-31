#pragma once
#include "format_runs.hpp"
#include "text_utils.hpp"
#include <algorithm>
#include <map>
#include <string>
#include <utility>

namespace laura {
// Live UTF-8 character style storage. Ordinary character keys are represented
// by byte spans; unusual legacy keys are retained in an exact compatibility map.
class CharacterStyles {
public:
    using LegacyMap=std::map<std::size_t,TextStyle>;
    bool empty() const noexcept { return legacyMode_?legacy_.empty():runs_.runs().empty(); }
    bool usesLegacyKeys() const noexcept { return legacyMode_; }
    const FormatRuns& spans() const noexcept { return runs_; }
    const LegacyMap& legacyKeys() const noexcept { return legacy_; }
    void clear() noexcept;
    const TextStyle* find(const std::string& text,std::size_t p) const noexcept;
    void set(const std::string& text,std::size_t p,const TextStyle& style);
    void importLegacy(const std::string& text,LegacyMap&& styles);
    // Copy explicit styles only, rebasing the selected byte range.
    CharacterStyles slice(const std::string& text,std::size_t a,std::size_t b) const;
    // Overlay source styles without replacing implicit gaps.
    void overlay(const std::string& text,std::size_t start,const std::string& sourceText,
                 const CharacterStyles& source);
    void normalizeSpecialItalic();
    // Transform a selection in a single ordered pass. Preserve implicit
    // gaps at skipped separators and all styles outside the selection.
    template<class F>
    void transform(const std::string& text,std::size_t a,std::size_t b,
                   const TextStyle& fallback,bool skipSeparators,F change,bool ignoreStored=false) {
        if(a>=b || b>text.size()) return;
        if(legacyMode_ || !boundary(text,a) || (b<text.size() && !boundary(text,b))) {
            for(std::size_t p=a;p<b;p=nextUTF8(text,p)) {
                if(skipSeparators && isSeparator(text[p])) continue;
                const auto* old=find(text,p);
                TextStyle st=old && !ignoreStored?*old:fallback;
                change(st); set(text,p,st);
            }
            return;
        }
        FormatRuns result;
        const auto& spans=runs_.runs();
        auto it=spans.begin();
        while(it!=spans.end() && it->end<=a) {
            result.assign(it->begin,it->end,it->style);
            ++it;
        }
        if(it!=spans.end() && it->begin<a)
            result.assign(it->begin,a,it->style);
        // Formatting changes are uniform within a run. Keep skipped breaks
        // and implicit gaps distinct, even when a run crosses paragraphs.
        for(std::size_t p=a;p<b;) {
            while(it!=spans.end() && it->end<=p) ++it;
            const TextStyle* old=it!=spans.end() && it->begin<=p?&it->style:nullptr;
            const auto limit=it==spans.end()?b:std::min(b,old?it->end:it->begin);
            if(skipSeparators && isSeparator(text[p])) {
                const auto next=nextUTF8(text,p);
                if(old) result.assign(p,next,*old);
                p=next;
                continue;
            }
            auto next=limit;
            if(skipSeparators) {
                next=p;
                while(next<limit && text[next]!='\n' && text[next]!='\v' && text[next]!='\f') ++next;
            }
            TextStyle st=old && !ignoreStored?*old:fallback;
            change(st);
            result.assign(p,next,st);
            p=next;
        }
        while(it!=spans.end() && it->end<=b) ++it;
        for(;it!=spans.end();++it)
            result.assign(std::max(b,it->begin),it->end,it->style);
        runs_=std::move(result);
    }
    void insert(std::size_t p,std::size_t length);
    void erase(std::size_t a,std::size_t b);
    bool hasInteriorKeys(std::size_t a,std::size_t b) const;
    void eraseLegacyBackspace(std::size_t a,std::size_t b);
    // Iterate explicit keys only, in the same order as the old map.
    template<class F>
    void forEachKey(const std::string& text,std::size_t a,std::size_t b,F f) const {
        if(legacyMode_) {
            for(auto it=legacy_.lower_bound(a);it!=legacy_.end() && it->first<b;++it)
                f(it->first,it->second);
            return;
        }
        const auto& spans=runs_.runs();
        auto it=spans.begin()+runs_.firstAffected(a);
        for(;it!=spans.end() && it->begin<b;++it) {
            auto p=std::max(a,it->begin);
            if(p>it->begin && !boundary(text,p)) p=nextUTF8(text,p);
            for(;p<it->end && p<b;p=nextUTF8(text,p)) f(p,it->style);
        }
    }
    template<class F>
    void forEachStyle(F f) const {
        if(legacyMode_) { for(const auto& entry:legacy_) f(entry.second); }
        else { for(const auto& span:runs_.runs()) f(span.style); }
    }
    // Used when restoring a snapshot into an unstyled gap.
    void restoreSpan(const std::string& text,std::size_t first,std::size_t last,const TextStyle& style);
private:
    FormatRuns runs_;
    LegacyMap legacy_;
    bool legacyMode_=false;
    static bool boundary(const std::string& text,std::size_t p) noexcept {
        return p<text.size() && (p==0 || (static_cast<unsigned char>(text[p])&0xc0)!=0x80);
    }
    void useLegacy(const std::string& text);
};
}
