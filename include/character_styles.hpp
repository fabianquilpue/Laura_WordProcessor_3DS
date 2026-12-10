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
        auto it=std::lower_bound(spans.begin(),spans.end(),a,
            [](const FormatRun& run,std::size_t p){return run.end<=p;});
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
