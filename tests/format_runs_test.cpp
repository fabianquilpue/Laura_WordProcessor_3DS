#include "format_runs.hpp"
#include "text_utils.hpp"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <optional>
#include <random>
#include <vector>
using laura::FormatRuns;
using laura::equalStyle;

int main() {
    const std::string utf8=u8"año áéíóú ü\n";
    assert(nextUTF8(utf8,1)==3 && previousUTF8(utf8,3)==1);
    assert(countCharacters(utf8,0,utf8.size())==12);
    assert(isSeparator('\f') && !isSeparator(' ') && isWhitespace("\t"));
    TextStyle a,b;
    b.bold=true; b.color=0xff445566u;
    FormatRuns uniform;
    uniform.assign(0,10000,a);
    assert(uniform.runs().size()==1);
    uniform.insert(5000,2);
    assert(!uniform.find(5000) && uniform.runs().size()==2);
    uniform.assign(5000,5002,a);
    assert(uniform.runs().size()==1);
    uniform.assign(4,8,b);
    uniform.erase(4,8);
    assert(uniform.runs().size()==1 && uniform.runs()[0].end==9998);
    // Fixed-seed differential test against an explicit byte-indexed reference.
    std::mt19937 rng(0x4c617572u);
    FormatRuns actual;
    std::vector<std::optional<TextStyle>> expected(80);
    for(int iteration=0;iteration<25000;++iteration) {
        if(expected.size()>200) {
            actual.erase(0,100);
            expected.erase(expected.begin(),expected.begin()+100);
        }
        const std::size_t p=rng()%(expected.size()+1);
        const std::size_t q=p+rng()%(expected.size()-p+1);
        TextStyle st;
        st.bold=rng()%2; st.italic=rng()%2; st.underline=rng()%2;
        st.family=rng()%FONT_COUNT; st.size=8+2*(rng()%21);
        st.color=0xff000000u+(rng()%8);
        st.background=0xffffffffu-(rng()%3);
        switch(rng()%4) {
            case 0:
                actual.assign(p,q,st);
                for(std::size_t i=p;i<q;++i) expected[i]=st;
                break;
            case 1:
                actual.clearRange(p,q);
                for(std::size_t i=p;i<q;++i) expected[i].reset();
                break;
            case 2: {
                const std::size_t n=1+rng()%9;
                actual.insert(p,n);
                expected.insert(expected.begin()+p,n,std::nullopt);
                break;
            }
            case 3:
                actual.erase(p,q);
                expected.erase(expected.begin()+p,expected.begin()+q);
                break;
        }
        assert(actual.invariant());
        for(std::size_t i=0;i<expected.size();++i) {
            const auto* found=actual.find(i);
            assert(bool(found)==bool(expected[i]));
            if(found) assert(equalStyle(*found,*expected[i]));
        }
        assert(!actual.find(expected.size()));
    }
    std::cout<<"25,000 deterministic differential operations passed\n";
}
