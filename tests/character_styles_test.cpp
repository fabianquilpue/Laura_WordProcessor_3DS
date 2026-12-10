#include "character_styles.hpp"
#include <cassert>
#include <random>
#include <vector>
using laura::CharacterStyles;
using laura::equalStyle;
int main() {
    const std::string sample="año áéíóú ü\n";
    CharacterStyles store;
    TextStyle a,b; b.bold=true; b.color=0xff112233u;
    for(std::size_t p=0;p<sample.size();p=nextUTF8(sample,p)) store.set(sample,p,a);
    assert(store.spans().runs().size()==1 && !store.find(sample,2));
    store.set(sample,1,b);
    assert(store.find(sample,1)->bold && !store.find(sample,2));
    CharacterStyles::LegacyMap odd{{0,a},{1,b},{2,a}};
    store.importLegacy(sample,std::move(odd));
    assert(store.usesLegacyKeys() && store.find(sample,2) && store.hasInteriorKeys(1,3));
    store.clear();
    std::string text;
    CharacterStyles::LegacyMap expected;
    std::mt19937 rng(0x4c617572u);
    for(int i=0;i<12000;++i) {
        std::vector<std::size_t> keys;
        for(std::size_t p=0;p<text.size();p=nextUTF8(text,p)) keys.push_back(p);
        keys.push_back(text.size());
        const auto index=rng()%keys.size();
        const auto p=keys[index];
        if(index+1==keys.size() || (keys.size()<120 && rng()%3==0)) {
            const std::string glyph=(rng()%2)?"ñ":"x";
            CharacterStyles::LegacyMap shifted;
            for(const auto& e:expected) shifted[e.first>=p?e.first+glyph.size():e.first]=e.second;
            expected.swap(shifted);
            store.insert(p,glyph.size()); text.insert(p,glyph);
            if(rng()%2) { const TextStyle st=rng()%2?a:b; store.set(text,p,st); expected[p]=st; }
        } else if(rng()%2) {
            const auto q=keys[index+1];
            CharacterStyles::LegacyMap shifted;
            for(const auto& e:expected) if(e.first<p || e.first>=q) shifted[e.first>=q?e.first-(q-p):e.first]=e.second;
            expected.swap(shifted); store.erase(p,q); text.erase(p,q-p);
        } else {
            const TextStyle st=rng()%2?a:b; store.set(text,p,st); expected[p]=st;
        }
        assert(!store.usesLegacyKeys() && store.spans().invariant());
        for(std::size_t p2=0;p2<=text.size();++p2) {
            auto it=expected.find(p2); const auto* st=store.find(text,p2);
            assert(bool(st)==(it!=expected.end()));
            if(st) assert(equalStyle(*st,it->second));
        }
    }
}
