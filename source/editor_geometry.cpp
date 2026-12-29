#include "editor_geometry.hpp"
#include <algorithm>

int hitToolbar(float x,float y)
{
    for(const auto& button:TOOLBAR)
    {
        const auto& r=button.rect;
        if(x>=r.x && x<r.x+r.width && y>=r.y && y<r.y+r.height) return button.action;
    }
    return -1;
}

KeyboardLayout keyboardLayout(bool thumb,bool leftHanded)
{
    if(thumb) return {0,60,32,30,0,48,40,30,{5,30,278,27},{287,29,30,30}};
    return {leftHanded?5.0f:39.0f,94,24,22,34,38,36,25,{5,33,310,46},
            {leftHanded?285.5f:4.5f,164,30,30}};
}

KeyRect KeyboardLayout::key(int id) const
{
    if(id>=0 && id<50) return {x+(id%10)*width,y+(id/10)*height,width,height};
    const float side=x+10*width,bottom=y+5*height;
    const float altX=sideWidth>0?side:side-altWidth;
    switch(id)
    {
        case 101: return {x+shiftWidth,bottom,altX-x-shiftWidth,bottomHeight};
        case 103: return sideWidth>0?KeyRect{side,y,sideWidth,height}:KeyRect{};
        case 104: return sideWidth>0?KeyRect{side,y+height,sideWidth,2*height}:KeyRect{};
        case 105: return {x,bottom,shiftWidth,bottomHeight};
        case 106: return {altX,bottom,altWidth,bottomHeight};
        case TOUCH_START: return start;
        default: return {};
    }
}

int KeyboardLayout::hit(float px,float py) const
{
    // Half-open edges give each divider to exactly one key.
    if(px>=x && px<x+10*width && py>=y && py<y+5*height)
        return static_cast<int>((py-y)/height)*10+static_cast<int>((px-x)/width);
    constexpr int special[]={101,103,104,105,106,TOUCH_START};
    for(int id:special)
    {
        const auto r=key(id);
        if(px>=r.x && px<r.x+r.width && py>=r.y && py<r.y+r.height) return id;
    }
    return -1;
}

const char* getKeyLabel(const KeyDefinition&k,bool shift,bool alt,bool caps)
{
    if(k.letter)
    {
        if(alt && k.altGr[0])
            return k.altGr;

        return (caps!=shift)?k.shift:k.base;
    }

    if(alt && k.altGr[0])
        return k.altGr;

    return shift?k.shift:k.base;
}

int sizeSelectorAction(float x,float y)
{
    constexpr int actions[]={201,208,202};
    for(int i=0;i<3;++i)
    {
        const auto& r=SIZE_BUTTONS[i];
        if(x>=r.x && x<r.x+r.width && y>=r.y && y<r.y+r.height) return actions[i];
    }
    return -1;
}

KeyRect startMenuButtonRect(int index)
{
    return {2.0f+(index%2)*159.0f,32.0f+(index/2)*44.0f,157.0f,42.0f};
}

int nativeNoticeTouchChoice(float x,float y,bool threeChoices)
{
    if(x<NEW_NOTICE_X || x>=NEW_NOTICE_X+NEW_NOTICE_W ||
       y<NEW_NOTICE_BUTTON_Y || y>=NEW_NOTICE_Y+NEW_NOTICE_H) return -1;
    return threeChoices?2-std::min(2,static_cast<int>(x-NEW_NOTICE_X)/EXIT_NOTICE_BUTTON_W):(x<160?1:0);
}

KeyRect settingsButtonRect(int index)
{
    if(index==4) return {1,161,318,45};
    return {1.0f+(index%2)*160.0f,31.0f+(index/2)*65.0f,158.0f,64.0f};
}

int hitSettingsButton(float x,float y)
{
    for(int i=0;i<5;++i)
    {
        const auto r=settingsButtonRect(i);
        if(x>=r.x && x<r.x+r.width && y>=r.y && y<r.y+r.height) return i;
    }
    return -1;
}

KeyRect preferencesButtonRect(int index)
{
    return {8.0f,61.0f+index*86.0f,304.0f,53.0f};
}

int normalizePageFocus(int page,int total,int focus)
{
    if(focus==2 || total<=1) return 2;
    if(page==0) return 1;
    if(page+1>=total) return 0;
    return focus==0?0:1;
}

KeyRect manualSectionRect(int index)
{
    return {1.0f+(index%2)*160.0f,31.0f+(index/2)*88.0f,158.0f,87.0f};
}

KeyRect saveFormatRect(int action)
{
    if(action==1) return {10,SAVE_FORMAT_Y,150,39};
    if(action==2) return {160,SAVE_FORMAT_Y,150,39};
    return {10,157,300,43};
}

NoticeLayout noticeLayout(float headingY,float footerY,int lines,int groups,float preferredStep)
{
    const float start=headingY+37.0f; // bottom of the warning triangle
    const float available=footerY-start;
    const int gaps=std::max(0,groups-1);
    const float usable=available-18.0f; // at least 9 pixels at each edge
    const float step=std::min(preferredStep,(usable-5.0f*gaps)/std::max(1,lines));
    const float gap=gaps?std::min(16.0f,(usable-step*lines)/gaps):0.0f;
    return {start+(available-step*lines-gap*gaps)*0.5f,step,gap};
}
