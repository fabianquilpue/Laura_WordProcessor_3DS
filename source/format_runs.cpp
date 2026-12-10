#include "format_runs.hpp"
#include <algorithm>
#include <limits>
#include <utility>

namespace laura {
bool equalStyle(const TextStyle& a,const TextStyle& b) noexcept {
    return a.bold==b.bold && a.italic==b.italic && a.underline==b.underline &&
        a.size==b.size && a.color==b.color && a.background==b.background && a.family==b.family;
}
void FormatRuns::append(std::vector<FormatRun>& out,FormatRun run) {
    if(run.begin>=run.end) return;
    if(!out.empty() && out.back().end==run.begin && equalStyle(out.back().style,run.style))
        out.back().end=run.end;
    else out.push_back(run);
}
const TextStyle* FormatRuns::find(std::size_t offset) const noexcept {
    auto it=std::upper_bound(runs_.begin(),runs_.end(),offset,
        [](std::size_t p,const FormatRun& r){return p<r.begin;});
    if(it==runs_.begin()) return nullptr;
    --it;
    return offset<it->end?&it->style:nullptr;
}
void FormatRuns::assign(std::size_t begin,std::size_t end,const TextStyle& style) {
    if(begin>=end) return;
    // Copy before replacing storage: style can refer to a run inside this object.
    const FormatRun added{begin,end,style};
    // Sequential import/typing extends a run without rebuilding the vector.
    if(runs_.empty() || runs_.back().end<=begin) { append(runs_,added); return; }
    const auto first=std::lower_bound(runs_.begin(),runs_.end(),begin,
        [](const FormatRun& r,std::size_t p){return r.end<=p;});
    if(first!=runs_.end() && first->begin<=begin && first->end>=end &&
        equalStyle(first->style,added.style)) return;
    std::vector<FormatRun> out;
    out.reserve(runs_.size()+2);
    bool emitted=false;
    for(const auto& r:runs_) {
        if(r.end<=begin) { append(out,r); continue; }
        if(r.begin>=end) {
            if(!emitted) { append(out,added); emitted=true; }
            append(out,r); continue;
        }
        if(r.begin<begin) append(out,{r.begin,begin,r.style});
        if(!emitted) { append(out,added); emitted=true; }
        if(r.end>end) append(out,{end,r.end,r.style});
    }
    if(!emitted) append(out,added);
    runs_.swap(out);
}
void FormatRuns::clearRange(std::size_t begin,std::size_t end) {
    if(begin>=end) return;
    std::vector<FormatRun> out;
    out.reserve(runs_.size()+1);
    for(const auto& r:runs_) {
        if(r.end<=begin || r.begin>=end) append(out,r);
        else {
            if(r.begin<begin) append(out,{r.begin,begin,r.style});
            if(r.end>end) append(out,{end,r.end,r.style});
        }
    }
    runs_.swap(out);
}
void FormatRuns::insert(std::size_t position,std::size_t length) {
    if(!length || position>std::numeric_limits<std::size_t>::max()-length ||
        (!runs_.empty() && runs_.back().end>std::numeric_limits<std::size_t>::max()-length)) return;
    std::vector<FormatRun> out;
    out.reserve(runs_.size()+1);
    for(const auto& r:runs_) {
        if(r.end<=position) append(out,r);
        else if(r.begin>=position) append(out,{r.begin+length,r.end+length,r.style});
        else {
            append(out,{r.begin,position,r.style});
            append(out,{position+length,r.end+length,r.style});
        }
    }
    runs_.swap(out);
}
void FormatRuns::erase(std::size_t begin,std::size_t end) {
    if(begin>=end) return;
    const auto length=end-begin;
    std::vector<FormatRun> out;
    out.reserve(runs_.size());
    for(const auto& r:runs_) {
        if(r.end<=begin) append(out,r);
        else if(r.begin>=end) append(out,{r.begin-length,r.end-length,r.style});
        else {
            if(r.begin<begin) append(out,{r.begin,begin,r.style});
            if(r.end>end) append(out,{begin,r.end-length,r.style});
        }
    }
    runs_.swap(out);
}
bool FormatRuns::invariant() const noexcept {
    for(std::size_t i=0;i<runs_.size();++i) {
        const auto& r=runs_[i];
        if(r.begin>=r.end) return false;
        if(i && (runs_[i-1].end>r.begin ||
            (runs_[i-1].end==r.begin && equalStyle(runs_[i-1].style,r.style)))) return false;
    }
    return true;
}
}
