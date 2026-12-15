#include "editor_geometry.hpp"
#include <cassert>
#include <string>
int main()
{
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
