#include "editor_ui.hpp"
#include <algorithm>
#include <cmath>
namespace {
constexpr u32 COLOR_BLANCO=C2D_Color32(255,255,255,255);
constexpr u32 COLOR_LAURA=C2D_Color32(83,107,54,255);
}

u32 blendRgb(u32 a,u32 b,float t)
{
    const auto channel=[&](int shift)->u8 {
        const float x=(a>>shift)&255,y=(b>>shift)&255;
        return static_cast<u8>(std::round(x+(y-x)*t));
    };
    return C2D_Color32(channel(0),channel(8),channel(16),255);
}

float menuFocusPulse()
{
    return 0.5f+0.5f*std::sin(static_cast<float>(osGetTime()%1200)*6.2831853f/1200.0f);
}

void drawCloseButton(float x,float y,float depth,float size,bool selected)
{
    const float center=x+size*0.5f;
    const float radius=size*0.5f,cy=y+radius;
    const float pulse=selected?menuFocusPulse():0.0f;
    const auto color=[&](u32 idle,u32 low,u32 high)
    { return selected?blendRgb(low,high,pulse):idle; };
    // All three concentric layers illuminate together, inside the original circle.
    // Never draw a focus ring outside the button or offset its center.
    C2D_DrawCircleSolid(center,cy,depth-0.02f,radius,
        color(C2D_Color32(112,35,35,255),C2D_Color32(140,44,40,255),C2D_Color32(218,86,75,255)));
    C2D_DrawCircleSolid(center,cy,depth-0.01f,radius-1.0f,
        color(C2D_Color32(205,76,72,255),C2D_Color32(209,68,64,255),C2D_Color32(250,121,110,255)));
    C2D_DrawCircleSolid(center,cy,depth,radius-2.0f,
        color(C2D_Color32(225,91,84,255),C2D_Color32(224,79,73,255),C2D_Color32(255,162,152,255)));
    const float iconDepth=std::min(0.998f,depth+0.01f);
    const float d=size*0.19f;
    C2D_DrawLine(center-d,cy-d,COLOR_BLANCO,center+d,cy+d,COLOR_BLANCO,size*0.12f,iconDepth);
    C2D_DrawLine(center+d,cy-d,COLOR_BLANCO,center-d,cy+d,COLOR_BLANCO,size*0.12f,iconDepth);
}

void drawInsetRoundedFace(float x,float y,float w,float h,float radius,float inset,
                          u32 outerTop,u32 outerBottom,u32 innerTop,u32 innerBottom,
                          float outerDepth,float innerDepth)
{
    drawStartRoundedFace(x,y,w,h,radius,outerTop,outerBottom,outerDepth);
    drawStartRoundedFace(x+inset,y+inset,w-2*inset,h-2*inset,radius-inset,
                         innerTop,innerBottom,innerDepth);
}

void drawLauraBannerFace(float x,float y,float w,float h,float radius,float inset,
                         float outerDepth,float innerDepth)
{
    drawInsetRoundedFace(x,y,w,h,radius,inset,
                         C2D_Color32(140,156,111,255),C2D_Color32(54,72,35,255),
                         COLOR_LAURA,COLOR_LAURA,outerDepth,innerDepth);
}

void drawStandardBannerFace()
{
    drawLauraBannerFace(3,0,314,29,6,1,0.24f,0.26f);
}

void drawSearchActionIcon(int index,float x,float y,u32 ink)
{
    const auto line=[&](float a,float b,float c,float d){ C2D_DrawLine(x+a,y+b,ink,x+c,y+d,ink,2.0f,0.92f); };
    if(index==8)
    {
        for(int n=0;n<24;++n)
        {
            const float a=n*0.2617994f,b=(n+1)*0.2617994f;
            line(10+8*std::cos(a),10+8*std::sin(a),10+8*std::cos(b),10+8*std::sin(b));
        }
        line(16,16,24,24);
    }
    else if(index==2 || index==3)
    {
        line(2,12,24,12);
        const float tip=index==2?2:24,tail=index==2?11:15;
        line(tip,12,tail,4); line(tip,12,tail,20);
    }
    else
    {
        line(2,7,23,7); line(23,7,18,2); line(23,7,18,12);
        line(23,17,2,17); line(2,17,7,12); line(2,17,7,22);
        if(index==5) { line(1,1,27,1); line(27,1,27,23); line(1,24,27,24); }
    }
}

void drawStartRoundedFace(float x,float y,float w,float h,float radius,
                          u32 top,u32 bottom,float z)
{
    const int rows=static_cast<int>(radius);
    const auto colorAt=[&](float yy){ return blendRgb(top,bottom,yy/h); };
    for(int row=0;row<rows;++row)
    {
        const float dy=radius-row-0.5f;
        const float inset=std::ceil(radius-std::sqrt(std::max(0.0f,radius*radius-dy*dy)));
        C2D_DrawRectSolid(x+inset,y+row,z,w-2*inset,1,colorAt(row+0.5f));
        C2D_DrawRectSolid(x+inset,y+h-row-1,z,w-2*inset,1,colorAt(h-row-0.5f));
    }
    const float middle=h-2*rows;
    if(middle>0)
    {
        const u32 a=colorAt(rows),b=colorAt(h-rows);
        C2D_DrawRectangle(x,y+rows,z,w,middle,a,a,b,b);
    }
}

void drawStartMenuIcon(int index,float x,float y,u32 ink,float scale)
{
    constexpr float z=0.92f;
    const auto line=[&](float ax,float ay,float bx,float by,float thick=1.7f)
    { C2D_DrawLine(x+ax*scale,y+ay*scale,ink,x+bx*scale,y+by*scale,ink,thick*scale,z); };
    const auto rect=[&](float ax,float ay,float w,float h)
    { C2D_DrawRectSolid(x+ax*scale,y+ay*scale,z,w*scale,h*scale,ink); };
    const auto circle=[&](float cx,float cy,float radius)
    {
        constexpr int sides=24;
        constexpr float tau=6.28318530718f;
        for(int i=0;i<sides;++i)
        {
            const float a=tau*i/sides,b=tau*(i+1)/sides;
            line(cx+radius*std::cos(a),cy+radius*std::sin(a),
                 cx+radius*std::cos(b),cy+radius*std::sin(b));
        }
    };
    if(index==0)
    {
        line(5,1,15,1); line(15,1,20,6); line(20,6,20,23); line(20,23,5,23); line(5,23,5,1);
        line(15,1,15,6); line(15,6,20,6);
        line(9,13,16,13,2); line(12.5f,9.5f,12.5f,16.5f,2);
    }
    else if(index==1)
    {
        // Page projecting above the folder's open front.
        line(7,1,16,1); line(16,1,20,5); line(20,5,20,11); line(7,1,7,10);
        line(16,1,16,5); line(16,5,20,5);
        line(10,6,13,6,1.2f); line(10,9,17,9,1.2f);
        line(1,9,5,9); line(5,9,7,12); line(1,9,1,22);
        line(1,22,5,12); line(5,12,23,12); line(23,12,19,22); line(19,22,1,22);
    }
    else if(index==2 || index==3)
    {
        if(index==2)
        {
            line(2,1,18,1); line(18,1,22,5); line(22,5,22,23); line(22,23,2,23); line(2,23,2,1);
            line(6,1,6,9); line(6,9,17,9); line(17,9,17,1); rect(13,3,2,4);
            line(6,23,6,14); line(6,14,18,14); line(18,14,18,23);
            line(9,18,15,18,1.2f); line(9,20,15,20,1.2f);
        }
        else
        {
            // Save As: smaller floppy disk with a diagonal pencil.
            line(1,1,15,1); line(15,1,19,5); line(19,5,19,10);
            line(1,1,1,21); line(1,21,8,21);
            line(5,1,5,8); line(5,8,14,8); line(14,8,14,1);
            line(5,21,5,12); line(5,12,13,12);
            line(10,23,11,18,1.8f); line(11,18,20,9,1.8f);
            line(20,9,23,12,1.8f); line(23,12,14,21,1.8f);
            line(14,21,10,23,1.8f); line(18,11,21,14,1.3f);
        }
    }
    else if(index==4)
    {
        line(1,3,6,2); line(6,2,12,4); line(12,4,18,2); line(18,2,23,3);
        line(1,3,1,21); line(23,3,23,21); line(1,21,6,20); line(6,20,12,22);
        line(12,22,18,20); line(18,20,23,21); line(12,4,12,22);
        for(int i=0;i<3;++i)
        {
            const float yy=7.0f+i*4.0f;
            line(4,yy,9,yy+1,1.25f); line(15,yy+1,20,yy,1.25f);
        }
    }
    else if(index==5)
    {
        constexpr float tau=6.28318530718f;
        for(int i=0;i<32;++i)
        {
            const float a=tau*i/32,b=tau*(i+1)/32;
            const float ra=(i%4==1 || i%4==2)?11.0f:8.0f;
            const int next=(i+1)%4;
            const float rb=(next==1 || next==2)?11.0f:8.0f;
            line(12+ra*std::cos(a),12+ra*std::sin(a),12+rb*std::cos(b),12+rb*std::sin(b),1.8f);
        }
        circle(12,12,3.6f);
    }
    else if(index==6)
    {
        circle(12,12,10.5f);
        C2D_DrawCircleSolid(x+12*scale,y+6.8f*scale,z,1.35f*scale,ink);
        rect(10.8f,10,2.4f,8); rect(9.5f,10,2,1.4f); rect(9.5f,17,5,1.5f);
    }
    else if(index==7)
    {
        line(14,2,2,2,2); line(2,2,2,22,2); line(2,22,14,22,2);
        line(14,2,14,7,2); line(14,17,14,22,2);
        line(9,12,23,12,2); line(17,6,23,12,2); line(23,12,17,18,2);
    }
}
