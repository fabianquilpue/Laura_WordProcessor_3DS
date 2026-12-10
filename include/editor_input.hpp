#pragma once
#include <3ds.h>
#include <array>
struct FormatControl { int action; float x,y,w,h; };
void moveSearchFocus(int& searchFocus,bool searchResultsOpen,u32 directions);
void moveSizeSelectorFocus(int& focus,u32 direction);
void moveFormatFocus(int& formatFocus,bool plainTextMode,u32 direction);
bool formatActionAvailable(int action,bool plainTextMode);
std::array<FormatControl,29> formatControls();
int pageNavigationInput(u32 pressed,int page,int total,int& focus);
u32 readAnalogDirections();
u32 logicalShoulderKeys(u32 keys,bool leftHanded);
