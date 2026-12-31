#pragma once
#include <citro2d.h>

namespace editor_resources {
void loadFlags();
// Call between frames, after synchronizing the GPU when changing theme.
void loadTheme(bool dark);
void release();

// Returned images borrow the sheet's storage until theme change or release.
bool flag(bool english,C2D_Image& image);
bool manualDiagram(bool english,C2D_Image& image);
bool manualControls(bool english,C2D_Image& image);
bool handedness(bool english,bool left,C2D_Image& image);
}
