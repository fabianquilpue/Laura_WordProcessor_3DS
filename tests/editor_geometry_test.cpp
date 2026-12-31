#include "editor_geometry.hpp"
#include "manual_content.hpp"
#include <cassert>
#include <cmath>
#include <string>
int main()
{
    for(bool english:{false,true})
    {
        const int letters=english?7:8;
        assert(indicatorPrefixLength(199,english,false)==0);
        for(int i=0;i<letters;++i)
            assert(indicatorPrefixLength(200+115*i,english,false)==i+1);
        const int dots=200+115*letters;
        for(int i=0;i<3;++i) assert(indicatorPrefixLength(dots+210*i,english,false)==letters+i+1);
        assert(indicatorPrefixLength(dots+1049,english,false)==letters+3);
        assert(indicatorPrefixLength(dots+1050,english,false)==1);
        const int searchLetters=english?9:8;
        const int threshold=searchLetters*115;
        assert(indicatorPrefixLength(threshold,english,true)==0);
        for(int i=0;i<searchLetters;++i)
            assert(indicatorPrefixLength(threshold+1+115*i,english,true)==i+1);
        assert(indicatorPrefixLength(2*threshold+1,english,true)==searchLetters+1);
        assert(indicatorPrefixLength(2*threshold+1051,english,true)==1);
        const auto& sections=manual::contents(english);
        for(std::size_t i=0;i<sections.size();++i)
        {
            const auto& reference=manual::contents(false)[i];
            assert(sections[i].size()==reference.size());
            for(std::size_t j=0;j<reference.size();++j)
            {
                const auto& sheet=sections[i][j];
                assert(!sheet.text.empty() && sheet.focus && sheet.focus==reference[j].focus);
                const auto& focus=*sheet.focus;
                assert(focus.count>=0 && focus.count<=2);
                for(int height:{418,419}) for(int k=0;k<focus.count;++k)
                {
                    const auto& r=focus.rects[k];
                    const float x=768*r.x-std::round(368*focus.panX);
                    const float y=height*r.y-std::round((height-240)*focus.panY);
                    assert(x>=0 && y>=0 && x+768*r.w<=400 && y+height*r.h<=240);
                }
            }
        }
        const auto& general=sections[0];
        std::string page;
        for(const auto& paragraph:general.back().text)
            for(const auto& run:paragraph) page+=run.text;
        assert(page.find("2 MiB")!=std::string::npos && page.find("8 MiB")!=std::string::npos);
    }
    constexpr int starts[]={4,48,92,139,183,227,274};
    constexpr int actions[]={110,111,112,113,114,116,115};
    for(int y=0;y<240;++y) for(int x=0;x<320;++x)
    {
        int expected=-1;
        if(y>=3 && y<26)
            for(int i=0;i<7;++i)
                if(x>=starts[i] && x<starts[i]+42) expected=actions[i];
        assert(hitToolbar(x,y)==expected);
    }
    for(int lines=1;lines<=5;++lines)
        for(int groups=1;groups<=lines;++groups)
        {
            const auto body=noticeLayout(NEW_NOTICE_Y,NEW_NOTICE_BUTTON_Y,lines,groups,23.4f);
            const float above=body.top-(NEW_NOTICE_Y+37);
            const float below=NEW_NOTICE_BUTTON_Y-(body.top+lines*body.step+(groups-1)*body.gap);
            assert(above>=8.99f && std::abs(above-below)<0.001f);
            assert(body.step>0 && (groups==1 || body.gap>=4.99f));
        }
    const auto name=noticeLayout(NEW_NOTICE_Y,NEW_NOTICE_BUTTON_Y,2,2,23.4f);
    assert(name.top>NEW_NOTICE_Y+65 && name.gap==16);
    for(bool thumb:{false,true}) for(bool left:{false,true})
    {
        const auto layout=keyboardLayout(thumb,left);
        const auto first=layout.key(0);
        assert(first.x==(thumb?0:(left?5:39)) && first.y==(thumb?60:94));
        assert(first.width==(thumb?32:24) && first.height==(thumb?30:22));
        assert(layout.preview.y+layout.preview.height<=first.y);
        assert(layout.start.y+15==(thumb?44:179));
        assert(layout.start.x+15==(thumb?302.0f:(left?300.5f:19.5f)));
        assert(layout.key(106).x+layout.key(106).width==(thumb?320:(left?281:315)));
        if(thumb)
        {
            assert(layout.preview.x+layout.preview.width<=layout.start.x);
            assert(layout.start.y+layout.start.height<=first.y);
            for(int row=0;row<5;++row)
                for(int x=0;x<320;++x)
                    assert(layout.hit(x,60+row*30)==row*10+x/32);
            assert(layout.hit(280,210)==106 && layout.hit(279,210)==101);
        }
        int expected[240][320]={};
        for(int id=0;id<=TOUCH_START;++id)
        {
            if(id>=50 && id!=101 && id<103) continue;
            const auto r=layout.key(id);
            if(thumb && (id==103 || id==104))
            {
                assert(r.width==0 && r.height==0);
                continue;
            }
            assert(r.width>0 && r.height>0 && r.x>=0 && r.y>=26);
            if(id!=TOUCH_START) assert(r.y>=first.y);
            assert(r.x+r.width<=320 && r.y+r.height<=240);
            for(int y=static_cast<int>(std::ceil(r.y));y<r.y+r.height;++y)
                for(int x=static_cast<int>(std::ceil(r.x));x<r.x+r.width;++x)
                {
                    assert(expected[y][x]==0);
                    expected[y][x]=id+1;
                }
        }
        for(int y=0;y<240;++y) for(int x=0;x<320;++x)
            assert(layout.hit(x,y)==expected[y][x]-1);
    }
    const KeyDefinition letter{"a","A","@",true};
    assert(std::string(getKeyLabel(letter,false,false,false))=="a");
    assert(std::string(getKeyLabel(letter,true,false,false))=="A");
    assert(std::string(getKeyLabel(letter,true,false,true))=="a");
    assert(std::string(getKeyLabel(letter,false,true,true))=="@");
    assert(hitSettingsButton(2,32)==0 && hitSettingsButton(161,32)==1);
    assert(hitSettingsButton(0,0)==-1);
    assert(hitSettingsButton(2,96)==2 && hitSettingsButton(318,159)==3);
    assert(hitSettingsButton(1,161)==4 && hitSettingsButton(318,205)==4);
    assert(hitSettingsButton(160,208)==-1);
    assert(sizeSelectorAction(32,78)==201 && sizeSelectorAction(90,80)==208);
    assert(nativeNoticeTouchChoice(23,190)==1 && nativeNoticeTouchChoice(200,190)==0);
    assert(nativeNoticeTouchChoice(23,190,true)==2 && nativeNoticeTouchChoice(120,190,true)==1);
    assert(normalizePageFocus(0,3,0)==1 && normalizePageFocus(2,3,1)==0);
    assert(normalizePageFocus(0,3,2)==2 && normalizePageFocus(1,3,2)==2 && normalizePageFocus(2,3,2)==2);
    assert(normalizePageFocus(0,1,1)==2 && normalizePageFocus(0,1,0)==2);
    const auto save=saveFormatRect(2); assert(save.x==160 && save.y==105);
}
