#pragma once
inline constexpr float KEY_WIDTH = 25.0f, KEY_HEIGHT = 24.0f;
inline constexpr float KEY_START_X = 19.0f;
inline constexpr float KEY_START_Y = 85.0f, KEY_ROW_STEP = 24.0f;
inline constexpr float KEY_SPECIAL_X = KEY_START_X + 10.0f * KEY_WIDTH;
inline constexpr float KEY_SPECIAL_WIDTH = 34.0f;
inline constexpr float KEY_BOTTOM_Y = KEY_START_Y + 4.0f * KEY_ROW_STEP + KEY_HEIGHT;
inline constexpr float KEY_SHIFT_WIDTH=38.0f, KEY_SPACE_X=KEY_START_X+KEY_SHIFT_WIDTH;
inline constexpr float KEY_ALTGR_X=KEY_SPECIAL_X, KEY_SPACE_WIDTH=KEY_ALTGR_X-KEY_SPACE_X;
inline constexpr float KEY_ALTGR_WIDTH=36.0f;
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
inline constexpr KeyRect SIZE_BUTTONS[]={{32,78,53,66},{89,78,142,66},{235,78,53,66}};
inline constexpr float START_BANNER_Y=0.0f,START_BANNER_H=29.0f;
inline constexpr float START_CLOSE_Y=208.0f,START_CLOSE_H=32.0f;
inline constexpr int NEW_NOTICE_X=22,NEW_NOTICE_Y=18,NEW_NOTICE_W=276,NEW_NOTICE_H=204;
inline constexpr int NEW_NOTICE_BUTTON_Y=NEW_NOTICE_Y+NEW_NOTICE_H-41;
inline constexpr int EXIT_NOTICE_BUTTON_W=NEW_NOTICE_W/3;
inline constexpr int MANUAL_NAV_Y=208,MANUAL_NAV_W=121;
inline constexpr float SAVE_FIELD_X=10,SAVE_FIELD_Y=58,SAVE_FIELD_W=300,SAVE_FIELD_H=34;
inline constexpr float SAVE_FORMAT_Y=105;
KeyRect getKeyRect(int r,int c);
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
int hitKeyboard(float x,float y);
