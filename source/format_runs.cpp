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
std::size_t FormatRuns::firstAffected(std::size_t offset) const noexcept {
    return std::upper_bound(runs_.begin(),runs_.end(),offset,
        [](std::size_t p,const FormatRun& r){return p<r.end;})-runs_.begin();
}
const TextStyle* FormatRuns::find(std::size_t offset) const noexcept {
    const auto i=firstAffected(offset);
    return i<runs_.size() && runs_[i].begin<=offset?&runs_[i].style:nullptr;
}
void FormatRuns::assign(std::size_t begin,std::size_t end,const TextStyle& style) {
    if(begin>=end) return;
    // Copy before replacing storage: style can refer to a run inside this object.
    const FormatRun added{begin,end,style};
    // Sequential import/typing extends a run without rebuilding the vector.
    if(runs_.empty() || runs_.back().end<=begin) { append(runs_,added); return; }
    const auto first=runs_.begin()+firstAffected(begin);
    // Filling an insertion gap only touches the two neighbouring runs.
    if(first!=runs_.end() && first->begin>=end) {
        const bool joinRight=first->begin==end && equalStyle(first->style,added.style);
        if(first!=runs_.begin() && (first-1)->end==begin && equalStyle((first-1)->style,added.style)) {
            (first-1)->end=joinRight?first->end:end;
            if(joinRight) runs_.erase(first);
        } else if(joinRight) first->begin=begin;
        else runs_.insert(first,added);
        return;
    }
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
    auto i=firstAffected(position);
    if(i==runs_.size()) return;
    if(runs_[i].begin<position) {
        // Split only the run straddling the new gap.
        const FormatRun right{position,runs_[i].end,runs_[i].style};
        runs_[i].end=position;
        ++i;
        runs_.insert(runs_.begin()+i,right);
    }
    for(;i<runs_.size();++i) {
        runs_[i].begin+=length;
        runs_[i].end+=length;
    }
}
void FormatRuns::erase(std::size_t begin,std::size_t end) {
    if(begin>=end) return;
    const auto shifted=[begin,end](std::size_t p) {
        return p>=end?p-(end-begin):std::min(p,begin);
    };
    auto write=firstAffected(begin);
    // Compact in place. Deletion can bring identical styles together.
    for(auto read=write;read<runs_.size();++read) {
        auto r=runs_[read];
        r.begin=shifted(r.begin);
        r.end=shifted(r.end);
        if(r.begin>=r.end) continue;
        if(write && runs_[write-1].end==r.begin && equalStyle(runs_[write-1].style,r.style))
            runs_[write-1].end=r.end;
        else runs_[write++]=r;
    }
    runs_.resize(write);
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
