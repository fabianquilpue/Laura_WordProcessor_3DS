#include "editor_geometry.hpp"
#include <algorithm>

KeyRect getKeyRect(int r,int c)
{
    return {
        KEY_START_X+c*KEY_WIDTH,
        KEY_START_Y+r*KEY_ROW_STEP,
        KEY_WIDTH,
        KEY_HEIGHT
    };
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
    return {1.0f+(index%2)*160.0f,31.0f+(index/2)*88.0f,158.0f,87.0f};
}

int hitSettingsButton(float x,float y)
{
    for(int i=0;i<4;++i)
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

int hitKeyboard(float x,float y)
{
    if(y>=KEY_START_Y &&
       y<=KEY_START_Y+KEY_HEIGHT &&
       x>=KEY_SPECIAL_X &&
       x<=KEY_SPECIAL_X+KEY_SPECIAL_WIDTH)
    {
        return 103;
    }

    if(y>=KEY_START_Y+KEY_ROW_STEP && y<=KEY_START_Y+KEY_ROW_STEP+KEY_HEIGHT*2 &&
       x>=KEY_SPECIAL_X && x<=KEY_SPECIAL_X+KEY_SPECIAL_WIDTH) return 104;
    if(y>=KEY_BOTTOM_Y-1.5f && y<=KEY_BOTTOM_Y+KEY_HEIGHT+1.5f)
    {
        if(x>=KEY_START_X && x<KEY_SPACE_X) return 105;
        if(x>=KEY_SPACE_X && x<KEY_ALTGR_X) return 101;
        if(x>=KEY_ALTGR_X && x<=KEY_ALTGR_X+KEY_ALTGR_WIDTH) return 106;
    }

    for(int r=0;r<5;++r)
    {
        for(int c=0;c<10;++c)
        {
            const KeyRect q=getKeyRect(r,c);

            if(x>=q.x && x<=q.x+q.width &&
               y>=q.y && y<=q.y+q.height)
            {
                return r*10+c;
            }
        }
    }

    return -1;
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
