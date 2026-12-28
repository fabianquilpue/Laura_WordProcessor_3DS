#include "editor_geometry.hpp"
#include <cassert>
#include <cmath>
#include <string>
int main()
{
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
    const auto key=getKeyRect(0,0);
    assert(key.x==19 && key.y==85 && key.width==25 && key.height==24);
    assert(hitKeyboard(20,86)==0 && hitKeyboard(270,90)==103);
    assert(hitKeyboard(20,210)==105 && hitKeyboard(90,210)==101 && hitKeyboard(275,210)==106);
    assert(hitKeyboard(0,0)==-1);
    const KeyDefinition letter{"a","A","@",true};
    assert(std::string(getKeyLabel(letter,false,false,false))=="a");
    assert(std::string(getKeyLabel(letter,true,false,false))=="A");
    assert(std::string(getKeyLabel(letter,true,false,true))=="a");
    assert(std::string(getKeyLabel(letter,false,true,true))=="@");
    assert(hitSettingsButton(2,32)==0 && hitSettingsButton(161,32)==1);
    assert(hitSettingsButton(0,0)==-1);
    assert(sizeSelectorAction(32,78)==201 && sizeSelectorAction(90,80)==208);
    assert(nativeNoticeTouchChoice(23,190)==1 && nativeNoticeTouchChoice(200,190)==0);
    assert(nativeNoticeTouchChoice(23,190,true)==2 && nativeNoticeTouchChoice(120,190,true)==1);
    assert(normalizePageFocus(0,3,0)==1 && normalizePageFocus(2,3,1)==0);
    assert(normalizePageFocus(0,3,2)==2 && normalizePageFocus(1,3,2)==2 && normalizePageFocus(2,3,2)==2);
    assert(normalizePageFocus(0,1,1)==2 && normalizePageFocus(0,1,0)==2);
    const auto save=saveFormatRect(2); assert(save.x==160 && save.y==105);
}
