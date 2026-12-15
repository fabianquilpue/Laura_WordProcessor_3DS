
#ifndef LAURA_EDITOR_HPP
#define LAURA_EDITOR_HPP

#include <3ds.h>
#include <citro3d.h>

bool Editor_Init(
    C3D_RenderTarget* topTarget,
    C3D_RenderTarget* bottomTarget
);

bool Editor_IsEnglish();
bool Editor_IsDarkMode();
u32 Editor_ThemeCanvas();
u32 Editor_ThemeInk();
u32 Editor_ThemeHint();
void Editor_RejectCapture();
void Editor_DrawCaptureFeedback();
void Editor_Run();
void Editor_Fini();

#endif
