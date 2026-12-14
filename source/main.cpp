
#include <3ds.h>
#include <citro2d.h>

#include "editor.hpp"

#include <cmath>
#include <cstdint>

namespace
{
    constexpr float TOP_WIDTH = 400.0f;
    constexpr float BOTTOM_WIDTH = 320.0f;
    constexpr float SCREEN_HEIGHT = 240.0f;

    constexpr u32 COLOR_CREMA =
        C2D_Color32(247, 245, 238, 255);

    constexpr u32 COLOR_CARBON =
        C2D_Color32(30, 30, 30, 255);

    constexpr u64 FADE_DURATION = 900;
    constexpr u64 BREATH_DURATION = 3600;

    C3D_RenderTarget* topScreen = nullptr;
    C3D_RenderTarget* bottomScreen = nullptr;

    C2D_SpriteSheet splashSheet = nullptr;
    C2D_SpriteSheet welcomeSheet = nullptr;
    C2D_TextBuf textBuffer = nullptr;
    constexpr float WELCOME_TITLE_SCALE = 1.02f;
    float welcomeSubtitleScale = 0.49f;
    constexpr float WELCOME_INSTRUCTION_SCALE = 0.54f;

    C2D_Text titleText;
    C2D_Text subtitleText;
    C2D_Text instructionText;

    u32 interpolateColor(
        u8 r1, u8 g1, u8 b1,
        u8 r2, u8 g2, u8 b2,
        float amount)
    {
        if (amount < 0.0f) amount = 0.0f;
        if (amount > 1.0f) amount = 1.0f;

        const u8 r = static_cast<u8>(r1 + (r2 - r1) * amount);
        const u8 g = static_cast<u8>(g1 + (g2 - g1) * amount);
        const u8 b = static_cast<u8>(b1 + (b2 - b1) * amount);

        return C2D_Color32(r, g, b, 255);
    }

    void prepareText(C2D_Text* text, const char* content)
    {
        C2D_TextParse(text, textBuffer, content);
        C2D_TextOptimize(text);
    }

    void drawCenteredText(
        const C2D_Text* text,
        float screenWidth,
        float y,
        float scale,
        u32 color)
    {
        float width = 0.0f;

        C2D_TextGetDimensions(
            text, scale, scale, &width, nullptr
        );

        C2D_DrawText(
            text,
            C2D_WithColor,
            (screenWidth - width) / 2.0f,
            y,
            0.0f,
            scale,
            scale,
            color
        );
    }

    void drawFadeOverlay(float screenWidth, u8 alpha)
    {
        C2D_DrawRectSolid(
            0.0f, 0.0f, 1.0f,
            screenWidth, SCREEN_HEIGHT,
            C2D_Color32(0, 0, 0, alpha)
        );
    }

    void drawLogo()
    {
        if (splashSheet == nullptr || C2D_SpriteSheetCount(splashSheet)==0)
            return;

        const C2D_Image logo =
            C2D_SpriteSheetGetImage(splashSheet, 0);
        if (!logo.subtex)
            return;

        const float originalWidth =
            static_cast<float>(logo.subtex->width);

        const float originalHeight =
            static_cast<float>(logo.subtex->height);

        if (originalWidth <= 0.0f || originalHeight <= 0.0f)
            return;

        constexpr float MAX_LOGO_WIDTH = 260.0f;
        constexpr float MAX_LOGO_HEIGHT = 78.0f;

        float scale = MAX_LOGO_WIDTH / originalWidth;

        if (originalHeight * scale > MAX_LOGO_HEIGHT)
            scale = MAX_LOGO_HEIGHT / originalHeight;

        const float width = originalWidth * scale;

        C2D_DrawImageAt(
            logo,
            (TOP_WIDTH - width) / 2.0f,
            28.0f,
            0.0f,
            nullptr,
            scale,
            scale
        );
    }

    bool validWelcomeSheet(C2D_SpriteSheet sheet)
    {
        if (!sheet || C2D_SpriteSheetCount(sheet)==0)
            return false;
        const C2D_Image image=C2D_SpriteSheetGetImage(sheet,0);
        return image.tex && image.subtex &&
               image.subtex->width==400 && image.subtex->height==240;
    }

    void drawWelcomeImage()
    {
        const C2D_Image image=C2D_SpriteSheetGetImage(welcomeSheet,0);
        C2D_DrawImageAt(image,0.0f,0.0f,0.0f,nullptr,1.0f,1.0f);
    }

    u32 welcomeBreathingColor(u64 elapsed)
    {
        const float breathPhase =
            static_cast<float>(elapsed % BREATH_DURATION) /
            static_cast<float>(BREATH_DURATION);

        const float wave =
            (std::sin(breathPhase * 6.28318530718f) + 1.0f) / 2.0f;

        const float breathIntensity =
            0.025f + wave * 0.975f;

        return interpolateColor(
            Editor_ThemeCanvas()&255,(Editor_ThemeCanvas()>>8)&255,(Editor_ThemeCanvas()>>16)&255,
            Editor_ThemeHint()&255,(Editor_ThemeHint()>>8)&255,(Editor_ThemeHint()>>16)&255,
            breathIntensity
        );
    }

    void drawWelcomeFrame(u32 breathingColor,u8 blackAlpha)
    {
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);

        C2D_TargetClear(topScreen, Editor_ThemeCanvas());
        C2D_SceneBegin(topScreen);

        if (welcomeSheet)
        {
            // The bilingual artwork already includes the title and subtitles.
            drawWelcomeImage();
        }
        else
        {
            drawLogo();
            drawCenteredText(
                &titleText, TOP_WIDTH, 120.0f, WELCOME_TITLE_SCALE, Editor_ThemeInk()
            );
            drawCenteredText(
                &subtitleText, TOP_WIDTH, 171.0f, welcomeSubtitleScale, Editor_ThemeInk()
            );
        }

        drawFadeOverlay(TOP_WIDTH, blackAlpha);
        Editor_DrawCaptureFeedback();

        C2D_TargetClear(bottomScreen, Editor_ThemeCanvas());
        C2D_SceneBegin(bottomScreen);

        drawCenteredText(
            &instructionText, BOTTOM_WIDTH,
            (SCREEN_HEIGHT-30.0f*WELCOME_INSTRUCTION_SCALE)*0.5f,
            WELCOME_INSTRUCTION_SCALE, breathingColor
        );

        drawFadeOverlay(BOTTOM_WIDTH, blackAlpha);

        C3D_FrameEnd(0);
    }

    void drawWelcome(u64 elapsed,u8 blackAlpha)
    {
        drawWelcomeFrame(welcomeBreathingColor(elapsed),blackAlpha);
    }

    void drawTransition(u8 blackAlpha)
    {
        drawWelcomeFrame(welcomeBreathingColor(osGetTime()),blackAlpha);
    }

    void runWelcome()
    {
        const u64 fadeStart = osGetTime();

        // Primero se muestra la bienvenida desde negro.
        while (aptMainLoop())
        {
            hidScanInput();
            if((hidKeysDown()&KEY_START) && (hidKeysHeld()&KEY_L)) Editor_RejectCapture();

            const u64 elapsed = osGetTime() - fadeStart;

            float progress =
                static_cast<float>(elapsed) /
                static_cast<float>(FADE_DURATION);

            if (progress > 1.0f)
                progress = 1.0f;

            const u8 alpha =
                static_cast<u8>((1.0f - progress) * 255.0f);

            drawWelcome(elapsed, alpha);

            if (progress >= 1.0f)
                break;
        }

        // La bienvenida permanece visible hasta recibir entrada.
        bool leaving = false;
        u64 transitionStart = 0;

        while (aptMainLoop())
        {
            hidScanInput();

            const bool captureChord=(hidKeysDown()&KEY_START) && (hidKeysHeld()&KEY_L);
            if(captureChord) Editor_RejectCapture();
            if (!leaving && !captureChord && hidKeysDown() != 0)
            {
                leaving = true;
                transitionStart = osGetTime();
            }

            if (!leaving)
            {
                drawWelcome(osGetTime() - fadeStart, 0);
            }
            else
            {
                const u64 elapsed =
                    osGetTime() - transitionStart;

                float progress =
                    static_cast<float>(elapsed) /
                    static_cast<float>(FADE_DURATION);

                if (progress > 1.0f)
                    progress = 1.0f;

                drawTransition(
                    static_cast<u8>(progress * 255.0f)
                );

                if (progress >= 1.0f)
                    break;
            }
        }
    }

    // Startup errors must also be readable when the editor or splash cannot load.
    // Use the same 276x204 notice proportions without relying on editor resources.
    void drawStartupNoticeFace(float x,float y,float w,float h,float radius,u32 color,float depth)
    {
        C2D_DrawRectSolid(x+radius,y,depth,w-2*radius,h,color);
        C2D_DrawRectSolid(x,y+radius,depth,w,h-2*radius,color);
        const float xs[]={x+radius,x+w-radius},ys[]={y+radius,y+h-radius};
        for(float cx:xs)
            for(float cy:ys)
                C2D_DrawCircleSolid(cx,cy,depth,radius,color);
    }

    void showError(const char* message)
    {
        C2D_Text errorText,headingText,exitText,bText;
        prepareText(&errorText,message);
        prepareText(&headingText,"AVISO");
        prepareText(&exitText,"Salir");
        prepareText(&bText,"B");
        const u64 start=osGetTime();
        u64 closing=0;
        while (aptMainLoop())
        {
            hidScanInput();
            const u64 now=osGetTime();
            if(hidKeysDown()!=0 && !closing) closing=now;
            if(closing && now-closing>=200) break;
            float t=static_cast<float>(now-start)/240.0f;
            if(t>1.0f) t=1.0f;
            if(closing) { t=1.0f-static_cast<float>(now-closing)/200.0f; }
            t=t*t*(3.0f-2.0f*t);
            const float offset=320.0f*(t-1.0f);

            C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
            C2D_TargetClear(topScreen,COLOR_CREMA);
            C2D_SceneBegin(topScreen);
            drawCenteredText(&titleText,TOP_WIDTH,75.0f,0.75f,COLOR_CARBON);

            C2D_TargetClear(bottomScreen,COLOR_CREMA);
            C2D_SceneBegin(bottomScreen);
            C2D_DrawRectSolid(0,0,0.1f,320,240,C2D_Color32(0,0,0,static_cast<u8>(65*t)));
            C3D_Mtx saved; C2D_ViewSave(&saved); C2D_ViewTranslate(offset,0);
            drawStartupNoticeFace(22,20,276,204,15,C2D_Color32(35,35,35,90),0.2f);
            drawStartupNoticeFace(22,18,276,204,15,C2D_Color32(177,175,179,255),0.3f);
            drawStartupNoticeFace(23,19,274,202,14,C2D_Color32(250,248,250,255),0.4f);
            const u32 black=C2D_Color32(19,19,19,255),yellow=C2D_Color32(255,220,37,255);
            const float cx=121,ty=31;
            for(int row=0;row<24;++row)
            {
                const float half=0.7f+row*0.51f;
                C2D_DrawRectSolid(cx-half,ty+row,0.5f,2*half,1,black);
                if(row>=4 && row<21 && half>2.5f)
                    C2D_DrawRectSolid(cx-half+2.5f,ty+row,0.51f,2*half-5,1,yellow);
            }
            C2D_DrawRectSolid(cx-1.2f,ty+8,0.52f,2.4f,8,black);
            C2D_DrawCircleSolid(cx,ty+19,0.52f,1.4f,black);
            C2D_DrawText(&headingText,C2D_WithColor,140,31,0.6f,0.72f,0.72f,COLOR_CARBON);
            float width=0,scale=0.60f;
            C2D_TextGetDimensions(&errorText,scale,scale,&width,nullptr);
            if(width>250.0f) { scale*=250.0f/width; width=250.0f; }
            C2D_DrawText(&errorText,C2D_WithColor,(320-width)*0.5f,112,0.6f,scale,scale,COLOR_CARBON);
            C2D_DrawRectSolid(23,195,0.5f,274,1,C2D_Color32(177,175,179,255));
            C2D_DrawCircleSolid(135,208,0.6f,8,COLOR_CARBON);
            C2D_DrawCircleSolid(135,208,0.61f,7,C2D_Color32(250,248,250,255));
            C2D_DrawText(&bText,C2D_WithColor,131,201,0.62f,0.36f,0.36f,COLOR_CARBON);
            C2D_DrawText(&exitText,C2D_WithColor,148,198,0.62f,0.62f,0.62f,COLOR_CARBON);
            C2D_Flush(); C2D_ViewRestore(&saved);
            C3D_FrameEnd(0);
        }
    }
}

int main(int argc, char* argv[])
{
    (void)argc;
    (void)argv;

    romfsInit();
    gfxInitDefault();

    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();

    topScreen = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    bottomScreen = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);

    textBuffer = C2D_TextBufNew(512);

    if (textBuffer == nullptr)
    {
        C2D_Fini();
        C3D_Fini();
        gfxExit();
        romfsExit();
        return 1;
    }

    prepareText(&titleText, "Laura v1.0");

    welcomeSheet = C2D_SpriteSheetLoad("romfs:/bienvenida.t3x");
    if (!validWelcomeSheet(welcomeSheet))
    {
        if (welcomeSheet)
            C2D_SpriteSheetFree(welcomeSheet);
        welcomeSheet=nullptr;
        // Preserve the previous welcome while the new artwork is not supplied.
        splashSheet=C2D_SpriteSheetLoad("romfs:/splash.t3x");
    }

    if (!welcomeSheet && !splashSheet)
    {
        showError("ERROR: NO SE CARGO SPLASH.T3X");
    }
    else if (!Editor_Init(topScreen, bottomScreen))
    {
        showError("ERROR: EDITOR_INIT FALLO");
    }
    else
    {
        // Editor_Init already resolves first-install defaults and the persisted language.
        const bool english=Editor_IsEnglish();
        prepareText(&subtitleText,english?
            "Word processor for Nintendo 3DS":
            "Procesador de textos para Nintendo 3DS");
        prepareText(&instructionText,english?"Touch to continue":"Toca para continuar");
        float subtitleWidth=0.0f;
        C2D_TextGetDimensions(&subtitleText,welcomeSubtitleScale,welcomeSubtitleScale,&subtitleWidth,nullptr);
        if(subtitleWidth>376.0f) welcomeSubtitleScale*=376.0f/subtitleWidth;
        runWelcome();
        Editor_Run();
        Editor_Fini();
    }

    if (splashSheet != nullptr)
        C2D_SpriteSheetFree(splashSheet);
    if (welcomeSheet != nullptr)
        C2D_SpriteSheetFree(welcomeSheet);

    C2D_TextBufDelete(textBuffer);

    C2D_Fini();
    C3D_Fini();

    gfxExit();
    romfsExit();

    return 0;
}
