#pragma once
#include <citro2d.h>
u32 blendRgb(u32 a,u32 b,float t);
float menuFocusPulse();
void drawCloseButton(float x,float y,float depth=0.90f,float size=22.0f,bool selected=false);
void drawInsetRoundedFace(float x,float y,float w,float h,float radius,float inset,
                          u32 outerTop,u32 outerBottom,u32 innerTop,u32 innerBottom,
                          float outerDepth,float innerDepth);
void drawLauraBannerFace(float x,float y,float w,float h,float radius,float inset,
                         float outerDepth,float innerDepth);
void drawStandardBannerFace();
void drawSearchActionIcon(int index,float x,float y,u32 ink);
void drawStartRoundedFace(float x,float y,float w,float h,float radius,
                          u32 top,u32 bottom,float z);
void drawStartMenuIcon(int index,float x,float y,u32 ink,float scale=1.0f);
