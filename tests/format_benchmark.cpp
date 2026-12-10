#include "character_styles.hpp"
#include "editor_operations.hpp"
#include <algorithm>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <memory>
#include <vector>
#include <string>

using laura::CharacterStyles;
using laura::equalStyle;
using Legacy=CharacterStyles::LegacyMap;
using Clock=std::chrono::steady_clock;

namespace {
struct AllocationCount { static std::size_t bytes; };
std::size_t AllocationCount::bytes=0;
template<class T> struct CountingAllocator {
    using value_type=T;
    CountingAllocator()=default;
    template<class U> CountingAllocator(const CountingAllocator<U>&) noexcept {}
    T* allocate(std::size_t n) {
        T* p=std::allocator<T>{}.allocate(n);
        AllocationCount::bytes+=n*sizeof(T);
        return p;
    }
    void deallocate(T* p,std::size_t n) noexcept {
        AllocationCount::bytes-=n*sizeof(T);
        std::allocator<T>{}.deallocate(p,n);
    }
    template<class U> bool operator==(const CountingAllocator<U>&) const noexcept { return true; }
    template<class U> bool operator!=(const CountingAllocator<U>&) const noexcept { return false; }
};
using CountedMap=std::map<std::size_t,TextStyle,std::less<std::size_t>,
    CountingAllocator<std::pair<const std::size_t,TextStyle>>>;
volatile std::uint64_t checksum=0;
template<class F> double elapsed(F f) {
    const auto begin=Clock::now(); f();
    return std::chrono::duration<double,std::milli>(Clock::now()-begin).count();
}
double median(std::vector<double> samples) {
    std::sort(samples.begin(),samples.end());
    return samples[samples.size()/2];
}
struct Workload { const char* name; std::size_t characters,block; bool sparse; };
struct Fixture {
    std::string text;
    std::vector<std::size_t> offsets;
    std::vector<TextStyle> styles;
    std::vector<bool> explicitKeys;
};
Fixture makeFixture(const Workload& w) {
    Fixture f; f.offsets.reserve(w.characters+1);
    f.styles.reserve(w.characters); f.explicitKeys.reserve(w.characters);
    for(std::size_t i=0;i<w.characters;++i) {
        f.offsets.push_back(f.text.size());
        f.text+=(i%13==0?"ñ":i%7==0?"é":"x");
        TextStyle s;
        if((i/w.block)%2) { s.bold=true; s.color=0xff335577u; s.size=18; }
        f.styles.push_back(s);
        f.explicitKeys.push_back(!w.sparse || (i/32)%3!=1);
    }
    f.offsets.push_back(f.text.size());
    return f;
}
void fill(Legacy& m,const Fixture& f) {
    for(std::size_t i=0;i<f.styles.size();++i)
        if(f.explicitKeys[i]) m[f.offsets[i]]=f.styles[i];
}
void fill(CharacterStyles& m,const Fixture& f) {
    for(std::size_t i=0;i<f.styles.size();++i)
        if(f.explicitKeys[i]) m.set(f.text,f.offsets[i],f.styles[i]);
}
void equivalent(const Legacy& old,const CharacterStyles& now,const std::string& text) {
    assert(!now.usesLegacyKeys() && now.spans().invariant());
    auto it=old.begin();
    now.forEachKey(text,0,std::string::npos,[&](std::size_t p,const TextStyle& s){
        assert(it!=old.end() && it->first==p && equalStyle(it->second,s)); ++it;
    });
    assert(it==old.end());
}
std::size_t legacyBytes(const Legacy& old) {
    assert(AllocationCount::bytes==0);
    std::size_t result=0;
    { CountedMap counted(old.begin(),old.end()); result=sizeof(counted)+AllocationCount::bytes; }
    assert(AllocationCount::bytes==0);
    return result;
}
void benchmark(const Workload& w) {
    const auto f=makeFixture(w);
    const auto middle=f.offsets[w.characters/2];
    const auto sliceStart=f.offsets[w.characters/4],sliceEnd=f.offsets[w.characters*3/4];
    std::vector<double> oldBuild,newBuild,oldRead,newRead,oldEdit,newEdit,oldCopy,newCopy,oldFormat,newFormat,previousFormat,oldLarge,newLarge;
    std::size_t entries=0,runs=0,oldBytes=0,newBytes=0;
    for(int trial=0;trial<3;++trial) {
        Legacy old; CharacterStyles now;
        // Alternate the initial order to reduce systematic warm-cache bias.
        if(trial%2) {
            newBuild.push_back(elapsed([&]{fill(now,f);}));
            oldBuild.push_back(elapsed([&]{fill(old,f);}));
        } else {
            oldBuild.push_back(elapsed([&]{fill(old,f);}));
            newBuild.push_back(elapsed([&]{fill(now,f);}));
        }
        equivalent(old,now,f.text);
        entries=old.size(); runs=now.spans().runs().size();
        oldBytes=legacyBytes(old);
        newBytes=sizeof(now)+now.spans().runs().capacity()*sizeof(laura::FormatRun);
        std::uint64_t a=0,b=0;
        oldRead.push_back(elapsed([&]{
            for(std::size_t i=0;i<w.characters;++i) {
                const auto it=old.find(f.offsets[i]);
                if(it!=old.end()) a+=it->second.color+static_cast<unsigned>(it->second.bold);
            }
        }));
        newRead.push_back(elapsed([&]{
            for(std::size_t i=0;i<w.characters;++i) {
                const auto* st=now.find(f.text,f.offsets[i]);
                if(st) b+=st->color+static_cast<unsigned>(st->bold);
            }
        }));
        assert(a==b); checksum+=a+b;
        // Only metadata shifting is timed; the identical string edit is excluded.
        oldEdit.push_back(elapsed([&]{
            for(int i=0;i<12;++i) {
                shiftCharacterStylesForInsertion(old,middle,2);
                eraseCharacterStyleRange(old,middle,middle+2);
            }
        }));
        newEdit.push_back(elapsed([&]{
            for(int i=0;i<12;++i) { now.insert(middle,2); now.erase(middle,middle+2); }
        }));
        equivalent(old,now,f.text);
        Legacy oldClip; CharacterStyles newClip;
        oldCopy.push_back(elapsed([&]{
            for(auto it=old.lower_bound(sliceStart);it!=old.end() && it->first<sliceEnd;++it)
                oldClip.emplace(it->first-sliceStart,it->second);
        }));
        newCopy.push_back(elapsed([&]{newClip=now.slice(f.text,sliceStart,sliceEnd);}));
        equivalent(oldClip,newClip,f.text.substr(sliceStart,sliceEnd-sliceStart));
        TextStyle replacement; replacement.underline=true; replacement.size=24;
        // Compare the legacy map, the previous per-glyph run path and the
        // production bulk operation on the exact same selection.
        const auto end=std::min(w.characters,w.characters/2+128);
        auto previous=now;
        oldFormat.push_back(elapsed([&]{
            for(auto i=w.characters/2;i<end;++i) old[f.offsets[i]]=replacement;
        }));
        previousFormat.push_back(elapsed([&]{
            for(auto i=w.characters/2;i<end;++i) previous.set(f.text,f.offsets[i],replacement);
        }));
        newFormat.push_back(elapsed([&]{
            now.transform(f.text,middle,f.offsets[end],TextStyle{},false,
                [&](TextStyle& st){st=replacement;});
        }));
        equivalent(old,previous,f.text);
        equivalent(old,now,f.text);
        // Realistic large selection: change a single attribute, retaining others.
        const TextStyle fallback;
        oldLarge.push_back(elapsed([&]{
            for(auto i=w.characters/4;i<w.characters*3/4;++i) {
                auto it=old.find(f.offsets[i]);
                TextStyle st=it==old.end()?fallback:it->second;
                st.italic=true; old[f.offsets[i]]=st;
            }
        }));
        newLarge.push_back(elapsed([&]{
            now.transform(f.text,sliceStart,sliceEnd,fallback,true,
                [](TextStyle& st){st.italic=true;});
        }));
        equivalent(old,now,f.text);
    }
    std::cout<<w.name<<','<<w.characters<<','<<f.text.size()<<','<<entries<<','<<runs<<','
        <<oldBytes<<','<<newBytes<<','<<median(oldBuild)<<','<<median(newBuild)<<','
        <<median(oldRead)<<','<<median(newRead)<<','<<median(oldEdit)<<','<<median(newEdit)<<','
        <<median(oldCopy)<<','<<median(newCopy)<<','<<median(oldFormat)<<','<<median(newFormat)<<','
        <<median(previousFormat)<<','<<median(oldLarge)<<','<<median(newLarge)<<'\n';
}
}

int main() {
    std::cout<<std::fixed<<std::setprecision(4);
    std::cout<<"case,characters,utf8_bytes,legacy_entries,runs,legacy_allocated_bytes,run_allocated_bytes,"
        "legacy_build_ms,runs_build_ms,legacy_lookup_ms,runs_lookup_ms,legacy_12_edit_pairs_ms,runs_12_edit_pairs_ms,"
        "legacy_copy_ms,runs_copy_ms,legacy_format128_ms,runs_format128_ms,previous_runs_format128_ms,legacy_format_half_ms,runs_format_half_ms\n";
    const Workload cases[]={
        {"uniform100k",100000,100000,false},
        {"mixed100k",100000,64,false},
        {"sparse100k",100000,128,true},
        {"alternating8k",8192,1,false},
        {"uniform500k",500000,500000,false}
    };
    for(const auto& w:cases) benchmark(w);
}
