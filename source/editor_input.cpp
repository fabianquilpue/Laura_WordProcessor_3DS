#include "editor_input.hpp"
#include "editor_geometry.hpp"
#include "editor_document_config.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>

void moveSearchFocus(int& searchFocus,bool searchResultsOpen,u32 directions)
{
    const int c=searchFocus;
    if(!searchResultsOpen)
    {
        if(directions&KEY_UP) searchFocus=c==7?6:0;
        else if(directions&KEY_DOWN) searchFocus=c==0?6:c==6?7:c;
        else if(directions&KEY_LEFT) searchFocus=c==8?6:c;
        else if(directions&KEY_RIGHT) searchFocus=c==6||c==7?8:c;
    }
    else
    {
        if(directions&KEY_UP) searchFocus=c>=4?c-2:1;
        else if(directions&KEY_DOWN) searchFocus=c==1?2:c<4?c+2:c;
        else if(directions&KEY_LEFT) searchFocus=c==3||c==5?c-1:c;
        else if(directions&KEY_RIGHT) searchFocus=c==2||c==4?c+1:c;
    }
}

void moveSizeSelectorFocus(int& focus,u32 direction)
{
    if(direction&(KEY_LEFT|KEY_UP)) focus=focus==202?208:201;
    else if(direction&(KEY_RIGHT|KEY_DOWN)) focus=focus==201?208:202;
}

bool formatActionAvailable(int action,bool plainTextMode)
{ return !plainTextMode || (action!=207 && !(action>=210 && action<242) && !(action>=260 && action<260+PARAGRAPH_STYLE_COUNT)); }

std::array<FormatControl,29> formatControls()
{
    std::array<FormatControl,29> controls{};
    controls[0]={205,7,36,152,41};
    controls[1]={203,161,36,152,41};
    controls[2]={206,7,80,152,41};
    controls[3]={207,161,80,152,41};
    for(int i=0;i<12;++i)
    {
        controls[4+i]={210+i,18.0f+i*24.0f,146,20,18};
        controls[16+i]={230+i,18.0f+i*24.0f,184,20,18};
    }
    controls[28]={204,0,208,320,32};
    return controls;
}

void moveFormatFocus(int& formatFocus,bool plainTextMode,u32 direction)
{
    const auto controls=formatControls();
    const FormatControl* current=nullptr;
    for(const auto& c:controls) if(c.action==formatFocus) current=&c;
    if(!current) { formatFocus=205; return; }
    const float cx=current->x+current->w*0.5f,cy=current->y+current->h*0.5f;
    const bool horizontal=(direction&(KEY_LEFT|KEY_RIGHT))!=0;
    float best=1e9f;
    int next=formatFocus;
    for(const auto& c:controls)
    {
        if(!formatActionAvailable(c.action,plainTextMode)) continue;
        const float dx=c.x+c.w*0.5f-cx,dy=c.y+c.h*0.5f-cy;
        const float primary=horizontal?((direction&KEY_LEFT)?-dx:dx):((direction&KEY_UP)?-dy:dy);
        const float cross=horizontal?std::fabs(dy):std::fabs(dx);
        if(primary<=0.5f || (horizontal && cross>1.0f)) continue;
        const float score=primary*4.0f+cross;
        if(score<best) { best=score; next=c.action; }
    }
    formatFocus=next;
}

int pageNavigationInput(u32 pressed,int page,int total,int& focus)
{
    focus=normalizePageFocus(page,total,focus);
    if(pressed&KEY_UP) focus=2;
    else if(pressed&KEY_DOWN) { if(focus==2) focus=normalizePageFocus(page,total,1); }
    else if((pressed&KEY_LEFT) && page>0 && focus!=2) focus=0;
    else if((pressed&KEY_RIGHT) && page+1<total && focus!=2) focus=1;
    else if(pressed&KEY_A) return focus==2?0:(focus==0?(page>0?-1:0):(page+1<total?1:0));
    else if(pressed&KEY_TOUCH)
    {
        touchPosition t; hidTouchRead(&t);
        if(t.py>=MANUAL_NAV_Y && t.py<240)
        {
            if(t.px<MANUAL_NAV_W && page>0) { focus=0; return -1; }
            if(t.px>=320-MANUAL_NAV_W && page+1<total) { focus=1; return 1; }
        }
    }
    return 0;
}

u32 readAnalogDirections()
{
    circlePosition pad{};
    hidCircleRead(&pad);
    const auto direction=[](const circlePosition& p)->u32 {
        const int x=p.dx,y=p.dy;
        if(std::max(std::abs(x),std::abs(y))<=18) return 0;
        if(std::abs(x)>=std::abs(y)) return x<0?KEY_LEFT:KEY_RIGHT;
        return y<0?KEY_DOWN:KEY_UP;
    };
    return direction(pad);
}

u32 logicalShoulderKeys(u32 keys,bool leftHanded)
{
    if(!leftHanded) return keys;
    u32 mapped=keys&~static_cast<u32>(KEY_L|KEY_R|KEY_ZL|KEY_ZR);
    if(keys&KEY_L) mapped|=KEY_R;
    if(keys&KEY_R) mapped|=KEY_L;
    if(keys&KEY_ZL) mapped|=KEY_ZR;
    if(keys&KEY_ZR) mapped|=KEY_ZL;
    return mapped;
}
