#pragma once
#include <cstdint>

// The complete label stays centred while its prefix grows. No forced minimum wait.
inline constexpr int indicatorPrefixLength(std::uint64_t elapsed,bool english,bool searching)
{
    constexpr int letterMs=115;
    const int letters=english?(searching?9:7):8;
    const std::uint64_t delay=searching?letters*letterMs+1:200;
    if(elapsed<delay) return 0;
    const int phase=static_cast<int>((elapsed-delay)%(letters*letterMs+3*210+420));
    if(phase<letters*letterMs) return 1+phase/letterMs;
    const auto dot=(phase-letters*letterMs)/210;
    return letters+(dot<3?1+dot:3);
}

struct KeyDefinition
{
    const char* base;
    const char* shift;
    const char* altGr;
    bool letter;
};

struct KeyRect
{
    float x,y,width,height;
};
enum ToolbarAction
{
    ToolbarBold=110, ToolbarItalic, ToolbarUnderline, ToolbarAlignment,
    ToolbarSpacing, ToolbarFormat, ToolbarMarks
};
struct ToolbarButton { ToolbarAction action; KeyRect rect; };
inline constexpr float TOOLBAR_Y=3, TOOLBAR_HEIGHT=23, TOOLBAR_WIDTH=42;
constexpr ToolbarButton toolbarButton(ToolbarAction action,float x)
{
    return {action,{x,TOOLBAR_Y,TOOLBAR_WIDTH,TOOLBAR_HEIGHT}};
}
inline constexpr ToolbarButton TOOLBAR[]={
    toolbarButton(ToolbarBold,4), toolbarButton(ToolbarItalic,48), toolbarButton(ToolbarUnderline,92),
    toolbarButton(ToolbarAlignment,139), toolbarButton(ToolbarSpacing,183), toolbarButton(ToolbarMarks,227),
    toolbarButton(ToolbarFormat,274)
};
int hitToolbar(float x,float y);

inline constexpr KeyRect SIZE_BUTTONS[]={{32,78,53,66},{89,78,142,66},{235,78,53,66}};
inline constexpr float START_BANNER_Y=0.0f,START_BANNER_H=29.0f;
inline constexpr float START_CLOSE_Y=208.0f,START_CLOSE_H=32.0f;
inline constexpr int NEW_NOTICE_X=22,NEW_NOTICE_Y=18,NEW_NOTICE_W=276,NEW_NOTICE_H=204;
inline constexpr int NEW_NOTICE_BUTTON_Y=NEW_NOTICE_Y+NEW_NOTICE_H-41;
inline constexpr int EXIT_NOTICE_BUTTON_W=NEW_NOTICE_W/3;
inline constexpr int MANUAL_NAV_Y=208,MANUAL_NAV_W=121;
inline constexpr float SAVE_FIELD_X=10,SAVE_FIELD_Y=58,SAVE_FIELD_W=300,SAVE_FIELD_H=34;
inline constexpr float SAVE_FORMAT_Y=105;
inline constexpr int TOUCH_START=107;
struct KeyboardLayout
{
    float x,y,width,height,sideWidth,shiftWidth,altWidth,bottomHeight;
    KeyRect preview,start;
    KeyRect key(int id) const;
    int hit(float px,float py) const;
};
KeyboardLayout keyboardLayout(bool thumb,bool leftHanded);
const char* getKeyLabel(const KeyDefinition&k,bool shift,bool alt,bool caps);
int sizeSelectorAction(float x,float y);
KeyRect startMenuButtonRect(int index);
struct NoticeLayout { float top,step,gap; };
// headingY is the window origin. footerY is the first row reserved for buttons.
NoticeLayout noticeLayout(float headingY,float footerY,int lines,int groups,float preferredStep);
int nativeNoticeTouchChoice(float x,float y,bool threeChoices=false);
KeyRect settingsButtonRect(int index);
int hitSettingsButton(float x,float y);
KeyRect preferencesButtonRect(int index);
int normalizePageFocus(int page,int total,int focus);
KeyRect manualSectionRect(int index);
KeyRect saveFormatRect(int action);

