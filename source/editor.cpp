#include "editor.hpp"
#include "capture.hpp"

#include <3ds.h>
#include <citro2d.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cctype>
#include <cstdlib>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <cerrno>
#include <utime.h>
#include <ctime>
#include <map>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

namespace
{
    std::time_t readDocumentTimestamp(const std::string& path);

    constexpr float PAGE_X = 24.0f, PAGE_Y = 12.0f;
    constexpr float PAGE_WIDTH = 352.0f, PAGE_HEIGHT = 216.0f;
    constexpr float TEXT_X = 43.0f, TEXT_Y = 29.0f;
    constexpr float TEXT_SCALE = 0.48f, LINE_HEIGHT = 12.5f;
    constexpr float INDENT_WIDTH = 12.0f;
    constexpr float TEXT_WIDTH = 310.0f;
    constexpr float TEXT_BOTTOM = 213.0f;
    constexpr int MAX_INDENT_LEVEL = 8;
    constexpr float MIN_FONT_SIZE = 8.0f, MAX_FONT_SIZE = 48.0f;
    constexpr float FONT_SIZE_STEPS[] = {8,9,10,11,12,14,16,18,20,24,28,36,48};

    constexpr float KEY_WIDTH = 25.0f, KEY_HEIGHT = 24.0f;
    constexpr float KEY_START_X = 19.0f;
    constexpr float KEY_START_Y = 85.0f, KEY_ROW_STEP = 24.0f;
    constexpr float KEY_SPECIAL_X = KEY_START_X + 10.0f * KEY_WIDTH;
    constexpr float KEY_SPECIAL_WIDTH = 34.0f;
    constexpr float KEY_BOTTOM_Y = KEY_START_Y + 4.0f * KEY_ROW_STEP + KEY_HEIGHT;
    constexpr float KEY_SHIFT_WIDTH=38.0f, KEY_SPACE_X=KEY_START_X+KEY_SHIFT_WIDTH;
    constexpr float KEY_ALTGR_X=KEY_SPECIAL_X, KEY_SPACE_WIDTH=KEY_ALTGR_X-KEY_SPACE_X;
    constexpr float KEY_ALTGR_WIDTH=36.0f;

    constexpr u64 CURSOR_BLINK_INTERVAL = 500;
    constexpr u64 CAPS_DOUBLE_PRESS_MS = 350;
    constexpr u64 SELECT_DOUBLE_PRESS_MS = 350;
    constexpr u64 KEY_REPEAT_DELAY = 350, KEY_REPEAT_INTERVAL = 65;
    constexpr u64 PHYSICAL_REPEAT_DELAY = 350, PHYSICAL_REPEAT_INTERVAL = 65;
    constexpr std::size_t MAX_HISTORY = 100;
    constexpr std::size_t MAX_DOCUMENT_FILE_BYTES=8u*1024u*1024u;
    constexpr std::size_t MAX_DECODED_DOCUMENT_BYTES=512u*1024u;
    constexpr std::size_t HISTORY_BUDGET_BYTES=8u*1024u*1024u;

    constexpr u32 COLOR_CREMA = C2D_Color32(247,245,238,255);
    constexpr u32 COLOR_PAPEL = C2D_Color32(252,251,247,255);
    constexpr u32 COLOR_CARBON = C2D_Color32(30,30,30,255);
    constexpr u32 COLOR_LAURA = C2D_Color32(83,107,54,255);
    constexpr u32 COLOR_NARANJA = C2D_Color32(220,132,62,255);
    constexpr u32 COLOR_BORDE = C2D_Color32(220,218,208,255);
    constexpr u32 COLOR_TECLA_BORDE = C2D_Color32(105,105,100,255);
    constexpr u32 COLOR_TECLA = C2D_Color32(246,245,239,255);
    constexpr u32 COLOR_TECLA_SUPERIOR = C2D_Color32(255,255,253,255);
    constexpr u32 COLOR_TECLA_ACTIVA = COLOR_LAURA;
    constexpr u32 COLOR_MODIFIER_FACE = C2D_Color32(239,199,160,255);
    constexpr float NAVIGATION_HINT_SCALE=0.42f;
    // Citro2D normalizes glyph cells to 30 pixels at scale 1; lineFeed includes extra spacing.
    float centeredLabelY(float y,float height,float scale)
    {
        return y+(height-30.0f*scale)*0.5f;
    }
    constexpr u32 COLOR_TECLA_SOMBRA = C2D_Color32(185,184,176,255);
    constexpr u32 COLOR_TECLA_LATERAL = C2D_Color32(220,219,211,255);
    constexpr u32 COLOR_SECUNDARIO = C2D_Color32(130,130,120,255);

    constexpr u32 COLOR_SELECCION = C2D_Color32(65,190,185,255);

    constexpr u32 COLOR_BLANCO = C2D_Color32(255,255,255,255);
    constexpr u32 COLOR_INFO_BORDE = C2D_Color32(125,125,118,255);

    // Visual theme only. The constants above remain the canonical document/RTF colors.
    struct Theme
    {
        u32 canvas,paper,ink,secondary,hint,border,infoBorder,field;
        u32 key,keyEdge,keyLight,keyShade,keySide,modifier,focusBorder;
    };
    constexpr Theme LIGHT_THEME={
        COLOR_CREMA,COLOR_PAPEL,COLOR_CARBON,COLOR_SECUNDARIO,COLOR_LAURA,COLOR_BORDE,COLOR_INFO_BORDE,COLOR_BLANCO,
        COLOR_TECLA,COLOR_TECLA_BORDE,COLOR_TECLA_SUPERIOR,COLOR_TECLA_SOMBRA,COLOR_TECLA_LATERAL,COLOR_MODIFIER_FACE,C2D_Color32(49,71,30,255)
    };
    constexpr Theme DARK_THEME={
        C2D_Color32(32,32,30,255),C2D_Color32(43,43,40,255),C2D_Color32(232,230,223,255),
        C2D_Color32(166,166,157,255),C2D_Color32(175,193,143,255),C2D_Color32(80,80,75,255),
        C2D_Color32(103,103,96,255),C2D_Color32(49,49,46,255),C2D_Color32(65,65,61,255),
        C2D_Color32(103,103,96,255),C2D_Color32(104,104,97,255),C2D_Color32(38,40,36,255),
        C2D_Color32(50,50,47,255),C2D_Color32(133,92,59,255),C2D_Color32(175,193,143,255)
    };
    constexpr const char* THEME_PATH="sdmc:/3ds/Laura/theme.cfg";
    bool darkMode=false;
    bool lightRenderOverride=false;
    bool darkVisual() { return darkMode && !lightRenderOverride; }
    const Theme& theme() { return darkVisual()?DARK_THEME:LIGHT_THEME; }
    u32 themed(u32 light,u32 dark) { return darkVisual()?dark:light; }
    u32 withAlpha(u32 color,u8 alpha) { return (color&0x00ffffffu)|(static_cast<u32>(alpha)<<24); }
    struct ScopedLightRendering
    {
        bool previous=lightRenderOverride;
        ScopedLightRendering() { lightRenderOverride=true; }
        ~ScopedLightRendering() { lightRenderOverride=previous; }
    };
    // sRGB contrast calculation uses a small, once-initialized lookup table.
    float relativeLuminance(u32 color)
    {
        static const auto linear=[]()
        {
            std::array<float,256> values{};
            for(int i=0;i<256;++i)
            {
                const float v=i/255.0f;
                values[i]=v<=0.04045f?v/12.92f:std::pow((v+0.055f)/1.055f,2.4f);
            }
            return values;
        }();
        return 0.2126f*linear[color&255]+0.7152f*linear[(color>>8)&255]+0.0722f*linear[(color>>16)&255];
    }
    float contrastRatio(u32 a,u32 b)
    {
        const float x=relativeLuminance(a),y=relativeLuminance(b);
        return (std::max(x,y)+0.05f)/(std::min(x,y)+0.05f);
    }
    u32 blendRgb(u32 a,u32 b,float t)
    {
        const auto channel=[&](int shift)->u8 {
            const float x=(a>>shift)&255,y=(b>>shift)&255;
            return static_cast<u8>(std::round(x+(y-x)*t));
        };
        return C2D_Color32(channel(0),channel(8),channel(16),255);
    }
    u32 visibleDocumentInk(u32 ink,u32 background)
    {
        if(!darkVisual()) return ink;
        if(background==theme().paper && ink==COLOR_CARBON) return theme().ink;
        if(contrastRatio(ink,background)>=4.5f) return ink;
        const u32 black=C2D_Color32(0,0,0,255);
        const u32 target=contrastRatio(COLOR_BLANCO,background)>=contrastRatio(black,background)?COLOR_BLANCO:black;
        float lo=0,hi=1;
        for(int i=0;i<7;++i)
        {
            const float mid=(lo+hi)*0.5f;
            if(contrastRatio(blendRgb(ink,target,mid),background)>=4.5f) hi=mid;
            else lo=mid;
        }
        return blendRgb(ink,target,hi);
    }

    C3D_RenderTarget* topScreen = nullptr;
    C3D_RenderTarget* bottomScreen = nullptr;
    C2D_TextBuf textBuffer = nullptr;
    C2D_TextBuf fontMeasureBuffer = nullptr;
    bool ptmuAvailable = false;
    C2D_SpriteSheet aboutLogoSheet = nullptr;
    C2D_SpriteSheet manualDiagramES = nullptr;
    C2D_SpriteSheet manualDiagramEN = nullptr;
    C2D_SpriteSheet manualControlsES = nullptr;
    C2D_SpriteSheet manualControlsEN = nullptr;
    C2D_SpriteSheet languageFlagES = nullptr;
    C2D_SpriteSheet languageFlagEN = nullptr;
    C2D_SpriteSheet handednessES[2]={nullptr,nullptr}, handednessEN[2]={nullptr,nullptr}; // 0 diestro, 1 zurdo

    // Nunca solicitar ni dibujar una imagen si la hoja está vacía o su subtextura
    // no existe. Los recursos del Manual pueden faltar sin impedir abrirlo.
    bool getValidFirstSpriteImage(C2D_SpriteSheet sheet, C2D_Image& image)
    {
        if(!sheet || C2D_SpriteSheetCount(sheet)<=0) return false;
        image=C2D_SpriteSheetGetImage(sheet,0);
        return image.subtex && image.subtex->width>0 && image.subtex->height>0;
    }

    std::string document;
    bool plainTextMode=false;
    float plainViewSize=12.0f;
    int plainViewFamily=1,plainListStyle=0,plainRejectedButton=-1;
    u64 plainRejectedAt=0;
    std::size_t cursorPosition = 0, firstVisibleLine = 0;
    bool viewportDetached=false;
    int cstickScrollDirection=0;
    u64 nextCstickScroll=0;
    std::vector<std::pair<std::size_t,std::size_t>> visualLines;

    int preferredVerticalColumn = -1;

    std::map<std::size_t,int> paragraphIndents;
    std::map<std::size_t,int> paragraphAlignments;
    std::map<std::size_t,float> paragraphLineSpacing;
    std::map<std::size_t,int> paragraphListIds;
    std::map<std::size_t,int> paragraphTextStyles;
    std::map<std::size_t,int> numberedListOrdinalCache;
    std::map<int,float> listMarkerWidths;

    enum FontFamily { FONT_NATIVE,FONT_LIBERATION,FONT_MONO,FONT_LORA,FONT_SPECIAL,FONT_COUNT };
    struct TextStyle
    {
        bool bold = false;
        bool italic = false;
        bool underline = false;
        float size = 12.0f;
        u32 color = COLOR_CARBON;
        u32 background = COLOR_BLANCO;
        int family=FONT_LIBERATION;
    };
    constexpr const char* FONT_NAMES[]={"Nintendo 3DS","Liberation Sans","Liberation Mono","Lora","Special Elite"};
    constexpr const char* FONT_RTF_NAMES[]={"Arial","Liberation Sans","Liberation Mono","Lora","Special Elite"};
    constexpr const char* FONT_FILES[]={"","LauraSans","LauraMono","LauraSerif","LauraTypewriter"};
    constexpr const char* FONT_FACES[]={"Regular","Bold","Italic","BoldItalic"};
    C2D_Font loadedFonts[FONT_COUNT][4]={};
    bool attemptedFonts[FONT_COUNT][4]={};
    int validFamily(int f) { return f>=0 && f<FONT_COUNT?f:FONT_LIBERATION; }
    int fontFace(const TextStyle& st) { return st.family==FONT_SPECIAL?0:(st.bold?1:0)+(st.italic?2:0); }
    C2D_Font getDocumentFont(const TextStyle& st)
    {
        const int family=validFamily(st.family),face=fontFace(st);
        if(family==FONT_NATIVE) return nullptr;
        if(!attemptedFonts[family][face])
        {
            attemptedFonts[family][face]=true;
            const std::string path=std::string("romfs:/fonts/")+FONT_FILES[family]+"-"+FONT_FACES[face]+".bcfnt";
            loadedFonts[family][face]=C2D_FontLoad(path.c_str());
            if(loadedFonts[family][face]) C2D_FontSetFilter(loadedFonts[family][face],GPU_LINEAR,GPU_LINEAR);
        }
        return loadedFonts[family][face];
    }
    u32 glyphCodepoint(const std::string& glyph)
    {
        if(glyph.empty()) return 0;
        const unsigned char c=static_cast<unsigned char>(glyph[0]);
        if(c<0x80) return c;
        u32 cp=c&((c&0xf8)==0xf0?7:(c&0xf0)==0xe0?15:31);
        for(std::size_t i=1;i<glyph.size();++i) cp=(cp<<6)|(static_cast<unsigned char>(glyph[i])&63);
        return cp;
    }
    C2D_Font fontForGlyph(const TextStyle& style,const std::string& glyph)
    {
        C2D_Font f=getDocumentFont(style);
        if(f)
        {
            const auto* info=C2D_FontGetInfo(f);
            if(!info || C2D_FontGlyphIndexFromCodePoint(f,glyphCodepoint(glyph))==info->alterCharIndex) return nullptr;
        }
        return f;
    }
    void releaseDocumentFonts()
    {
        for(int f=1;f<FONT_COUNT;++f)
            for(int v=0;v<4;++v)
            {
                if(loadedFonts[f][v]) C2D_FontFree(loadedFonts[f][v]);
                loadedFonts[f][v]=nullptr; attemptedFonts[f][v]=false;
            }
    }

    std::map<std::size_t,TextStyle> characterStyles;

    // Los nombres ingleses son estables en RTF, con independencia del idioma de la interfaz.
    struct ParagraphStylePreset
    {
        const char* label;
        const char* rtfName;
        float size;
        bool bold,italic;
        int alignment,indent,next,outline;
    };
    constexpr ParagraphStylePreset PARAGRAPH_STYLES[]={
        {"Normal","Normal",12,false,false,0,0,0,-1},
        {"Título","Title",30,true,false,2,0,0,-1},
        {"Subtítulo","Subtitle",22,false,true,2,0,0,-1},
        {"Encabezado 1","Heading 1",26,true,false,0,0,0,0},
        {"Encabezado 2","Heading 2",18,true,false,0,0,0,1},
        {"Encabezado 3","Heading 3",15,true,false,0,0,0,2},
        {"Cita","Quote",11,false,true,0,1,6,-1},
        {"Nota","Note",9,false,false,0,0,7,-1}
    };
    constexpr int PARAGRAPH_STYLE_COUNT=sizeof(PARAGRAPH_STYLES)/sizeof(PARAGRAPH_STYLES[0]);
    const ParagraphStylePreset& paragraphStylePreset(int id)
    {
        return PARAGRAPH_STYLES[id>=0 && id<PARAGRAPH_STYLE_COUNT?id:0];
    }
    struct CopiedParagraphStyle { int id,alignment,indent; float spacing; };

    struct ClipboardData
    {
        std::string text;
        std::map<std::size_t,TextStyle> styles;
        std::map<std::size_t,int> listIds;
        std::map<std::size_t,CopiedParagraphStyle> paragraphStyles;
    };

    // Session clipboard: independent of the currently opened document and undo history.
    ClipboardData clipboard;
    enum class ClipboardFeedback { None, Copy, Cut, Paste, Camera, CameraDenied, CameraSaved, DocumentSaved, PlainText, Locked };
    ClipboardFeedback clipboardFeedback=ClipboardFeedback::None;
    u64 clipboardFeedbackStart=0;
    bool clipboardFeedbackFirstFrame=false;
    enum class CaptureStage { None, Preview, Confirm, Collision, Invalid, Error, AlbumError };
    CaptureStage captureStage=CaptureStage::None;
    std::vector<u8> capturePixels;
    std::string captureName;
    u64 capturePreviewStart=0;
    constexpr u64 CAPTURE_ICON_HOLD=1500,CAPTURE_ICON_FADE=500;
    int captureSelection=1;
    // The notification MCU plays this one-shot pattern independently of the editor.
    void pulseNotificationLed(bool error=false)
    {
        Handle service=0;
        if(R_FAILED(srvGetServiceHandle(&service,"ptm:sysm"))) return;

        // PTM SetInfoLEDPattern: duration in sixteenths of a second,
        // smoothing, loop delay (0xFF = once), blink speed, then 32 RGB samples.
        // Start and finish at zero intensity so the last retained sample is off.
        std::array<u8,100> pattern{};
        pattern[0]=24; // 1.5 seconds
        pattern[2]=0xFF;
        for(std::size_t i=1;i<31;++i)
        {
            constexpr float pi=3.14159265358979323846f;
            const float intensity=std::sin(pi*static_cast<float>(i)/31.0f);
            pattern[(error?4:36)+i]=static_cast<u8>(std::lround(255.0f*intensity*intensity));
        }

        u32* command=getThreadCommandBuffer();
        command[0]=IPC_MakeHeader(0x0801,25,0);
        std::memcpy(command+1,pattern.data(),pattern.size());
        // LED feedback is optional: an unavailable service must not fail a save.
        svcSendSyncRequest(service);
        svcCloseHandle(service);
    }

    void showClipboardFeedback(ClipboardFeedback operation)
    {
        clipboardFeedback=operation;
        clipboardFeedbackFirstFrame=true;
        if(operation==ClipboardFeedback::DocumentSaved || operation==ClipboardFeedback::CameraSaved)
            pulseNotificationLed();
    }

    bool capsLock = false;
    bool virtualShift = false, virtualAltGr = false;
    u64 lastTouchShiftPress=0;
    u32 previousAnalogDirections=0;
    std::string pendingDeadKey;
    bool hasSelection = false, selectionMode = false;
    std::size_t selectionAnchor = 0;

    bool boldEnabled = false, italicEnabled = false, underlineEnabled = false;
    bool showParagraphMarks = false, hudVisible = true;
    bool hudFadeActive = false;
    bool hudFadeOut = false;
    u64 hudFadeStart = 0;
    bool formatMenuOpen = false;
    bool mainMenuOpen = false;
    bool saveNameExists=false,saveNameConfirmed=false,saveOverwriteConfirmed=false;
    bool savePanelOpen=false,saveAsTitle=false,saveAsText=false,saveTextWarning=false;
    int savePanelFocus=0;
    std::string saveStem;
    bool mainMenuEnglish = false;
    int mainMenuSelection = 0;
    int confirmationAction = 0; // 1: nuevo, 3: salir, 4: recuperar
    int confirmationSelection = 1; // No seleccionado por defecto

    bool manualOpen = false;
    bool aboutOpen = false;
    int aboutPage = 0;
    int manualPage = 0;
    int aboutTotalPages = 1;
    int manualTotalPages = 1;
    int manualPageActionSelection = 1; // 0: anterior, 1: siguiente
    int aboutPageActionSelection = 1; // 0: anterior, 1: siguiente
    float manualPanX = 0.0f, manualPanY = 0.0f;
    // Manual index is section -1; page numbers are local to each section.
    int manualSection=-1,manualSectionFocus=0,manualPreviousSection=-1;
    int manualPreviousPage=0,manualPreviousFocus=1;
    int aboutPreviousPage=0,aboutPreviousFocus=1;
    struct PageSlide
    {
        int direction=1;
        u64 start=0;
        bool active=false;
        u64 duration=240;
        void begin(int dir,u64 now) { direction=dir; start=now; active=true; }
        float progress(u64 now) const
        {
            const float t=std::min(1.0f,static_cast<float>(now>=start?now-start:0)/duration);
            return t*t*(3.0f-2.0f*t);
        }
        bool moving(u64 now) const { return active && now-start<duration; }
    };
    PageSlide manualPageSlide,aboutPageSlide;
    constexpr u32 ABOUT_AUDIO_RATE=44100,ABOUT_AUDIO_SAMPLES=130095;
    constexpr u64 ABOUT_VISUAL_DELAY_MS=26,ABOUT_RETURN_MS=2265;
    constexpr u64 ABOUT_REVEAL_MS=400;
    constexpr u64 ABOUT_KEY_MS[]={533,845,975,1204,1417};
    u64 aboutIntroStart=0,aboutIntroElapsed=0;
    bool aboutAudioReady=false,aboutAudioAttempted=false,aboutAudioPlaying=false;
    s16* aboutAudioPCM=nullptr;
    ndspWaveBuf aboutAudioWave{};
    C3D_Tex aboutTurnTexture{};
    C3D_RenderTarget* aboutTurnTarget=nullptr;
    bool aboutTurnCaptured=false;
    bool manualNavigationHintVisible=true;
    int manualDiagramTarget=-1,manualDiagramPrevious=-1;
    float manualPreviousHighlightOpacity=0;
    float manualPanStartX=0,manualPanStartY=0,manualPanTargetX=0,manualPanTargetY=0;
    u64 manualPanStart=0,manualPanDuration=0;
    bool saveNameConfirmationOpen = false;
    bool noticeOpen=false,saveSuccessNotice=false;
    constexpr u64 SAVE_SUCCESS_HOLD_MS=1800,SAVE_SUCCESS_DURATION_MS=2240;
    std::string noticeMessage;
    u64 noticeStart=0;
    constexpr u64 NOTICE_DURATION_MS=3000,NOTICE_SLIDE_IN_MS=240,NOTICE_SLIDE_OUT_MS=200;
    constexpr u64 SD_PROBE_MS=1000,SD_LED_INTERVAL_MS=60000;
    bool sdMissing=false,automaticSaveInProgress=false;
    u64 lastSdProbe=0,lastSdPulse=0;
    bool saveNameJustOpened = false;
    std::string pendingSaveName;
    int saveNameSelection = 1;
    bool editorExitRequested = false;
    aptHookCookie editorAptHookCookie{};
    bool editorAptHookInstalled=false,systemCheckpointTaken=false;
    int formatDropdown = 0; // 1: listas, 2: fuente, 3: estilo, 4: tamaño
    // Time-based reversible transitions; logical state is independent of drawing.
    struct MenuSlide
    {
        float from=0.0f,to=0.0f;
        u64 start=0,duration=1;
        float value(u64 now) const
        {
            const float t=now<=start?0.0f:std::min(1.0f,static_cast<float>(now-start)/static_cast<float>(duration));
            const float eased=t*t*(3.0f-2.0f*t);
            return from+(to-from)*eased;
        }
        bool moving(u64 now) const { return from!=to && (now<start || now-start<duration); }
        void set(bool open,u64 now,u64 ms)
        {
            from=value(now); to=open?1.0f:0.0f; start=now;
            duration=std::max<u64>(1,static_cast<u64>(ms*std::fabs(to-from)));
        }
        void snap(bool open) { from=to=open?1.0f:0.0f; start=0; duration=1; }
    };
    MenuSlide startSlide,formatSlide,formatModalSlide,searchSlide,searchResultSlide,confirmSlide,browserSlide,savePanelSlide;
    MenuSlide settingsSlide,handednessSlide,handednessSwitch,manualEntrySlide,aboutEntrySlide;
    MenuSlide preferencesSlide,preferencesFontSlide;
    bool preferencesOpen=false,preferencesFontOpen=false,preferencesSizeOpen=false;
    int preferencesSizeFocus=208;
    bool preferencesSizeVisible=false;
    int preferencesFocus=0,preferencesControlFocus=0,preferencesFontFocus=FONT_LIBERATION;
    bool settingsOpen=false,handednessOpen=false,leftHanded=false,previousHandedness=false;
    int settingsFocus=0,handednessFocus=1;
    constexpr const char* HANDEDNESS_PATH="sdmc:/3ds/Laura/handedness.cfg";
    constexpr const char* PREFERENCES_PATH="sdmc:/3ds/Laura/editor.cfg";
    float defaultFontSize=12.0f;
    int defaultFontFamily=FONT_LIBERATION;
    bool exitAfterSave=false;
    int pendingConfirmationChoice=-2; // -2: none, -1: cancel, 0: yes, 1: no
    void beginConfirmationClose(int choice)
    {
        pendingConfirmationChoice=choice;
        confirmSlide.set(false,osGetTime(),200);
    }
    int fontMenuSelection=FONT_LIBERATION;
    int listMenuSelection=0,styleMenuSelection=0;
    int formatFocus=205;
    bool menuTouchLatch=false;
    int formatModalKind=0;
    bool dropdownSliding(u64 now) { return formatModalSlide.moving(now); }
    void setDropdown(int next)
    {
        const u64 now=osGetTime();
        if(next) { formatModalKind=formatDropdown=next; formatModalSlide.set(true,now,240); }
        else if(formatDropdown)
        {
            const int previous=formatDropdown;
            formatDropdown=0;
            formatFocus=previous==1?203:previous==2?206:previous==3?207:205;
            formatModalSlide.set(false,now,200);
        }
        menuTouchLatch=(hidKeysHeld()&KEY_TOUCH)!=0;
    }
    void setStartMenu(bool open)
    {
        mainMenuOpen=open;
        menuTouchLatch=(hidKeysHeld()&KEY_TOUCH)!=0;
        startSlide.set(open,osGetTime(),open?240:200);
    }
    void setFormatMenu(bool open)
    {
        const u64 now=osGetTime();
        if(!open)
        {
            if(formatDropdown) setDropdown(0);
        }
        else if(formatSlide.value(now)<=0.0f)
        {
            formatDropdown=formatModalKind=0; formatModalSlide.snap(false);
            formatFocus=205;
        }
        formatMenuOpen=open;
        menuTouchLatch=(hidKeysHeld()&KEY_TOUCH)!=0;
        formatSlide.set(open,now,open?190:170);
    }
    void syncMenuTransitions(u64 now)
    {
        // Existing modal/manual paths keep their own established transitions.
        if(startSlide.to!=(mainMenuOpen?1.0f:0.0f)) startSlide.snap(mainMenuOpen);
        if(!formatMenuOpen && !formatSlide.moving(now))
        { formatDropdown=formatModalKind=0; formatModalSlide.snap(false); }
    }
    bool searchReplaceOpen=false,searchResultsOpen=false;
    int searchFocus=0;
    bool searchCaseSensitive=false,searchWholeWord=false;
    int searchReplacementCount=-1;
    std::vector<std::size_t> searchMatches;
    void refreshSearchMatches();
    int searchActionForFocus()
    {
        constexpr int actions[]={320,321,322,323,324,326,327,328,329};
        return actions[searchFocus];
    }
    void moveSearchFocus(u32 directions)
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
    void setSearchResults(bool open)
    {
        searchResultsOpen=open;
        searchFocus=open?2:8;
        searchResultSlide.set(open,osGetTime(),open?240:200);
        menuTouchLatch=(hidKeysHeld()&KEY_TOUCH)!=0;
    }
    void setSearchMenu(bool open)
    {
        searchReplaceOpen=open;
        if(open) { searchResultsOpen=false; searchResultSlide.snap(false); searchFocus=0; searchReplacementCount=-1; refreshSearchMatches(); }
        searchSlide.set(open,osGetTime(),open?240:200);
        menuTouchLatch=(hidKeysHeld()&KEY_TOUCH)!=0;
    }
    std::string searchText,replaceText;
    std::size_t searchCursor=0,searchMatchStart=std::string::npos;
    float typingFontSize = 12.0f;
    int typingFamily=FONT_LIBERATION;
    u32 typingTextColor = COLOR_CARBON;
    u32 typingBackgroundColor = COLOR_BLANCO;

    std::time_t lastModified = 0;

    constexpr const char* DOCUMENT_DIRECTORY = "sdmc:/3ds/Laura";
    std::string currentFilePath;
    bool documentModified = false;
    bool fileBrowserOpen = false;
    std::vector<std::string> fileBrowserEntries;
    int fileBrowserSelection = 0;
    int fileBrowserFirstVisible = 0;
    bool fileOpenConfirmationOpen = false;
    int fileOpenConfirmationSelection = 1;



    int fileBrowserAction=-1; // -1 list, 0 open, 1 duplicate, 2 rename, 3 delete
    int fileOperation=0; // 0 open, 1 duplicate, 2 delete, 3 final delete, 4 rename
    constexpr int BROWSER_VISIBLE_ROWS=5;
    constexpr float BROWSER_LIST_X=6.0f, BROWSER_LIST_Y=4.0f, BROWSER_LIST_W=308.0f;
    constexpr float BROWSER_ROW_H=25.0f, BROWSER_LIST_H=2.0f+BROWSER_VISIBLE_ROWS*BROWSER_ROW_H;
    constexpr float BROWSER_SCROLL_X=301.0f, BROWSER_SCROLL_Y=BROWSER_LIST_Y+1.0f;
    constexpr float BROWSER_ACTION_X=6.0f,BROWSER_ACTION_Y=135.0f,BROWSER_ACTION_W=153.0f,BROWSER_ACTION_H=34.0f;
    constexpr float BROWSER_ACTION_STEP_X=155.0f,BROWSER_ACTION_STEP_Y=36.0f;
    constexpr float BROWSER_CLOSE_Y=208.0f;
    constexpr float BROWSER_SCROLL_H=BROWSER_LIST_H-2.0f;
    bool browserScrollDragging=false;
    float browserScrollGrab=0.0f;
    std::string pendingBrowserName, pendingRenameName;
    bool browserReturnToEditor=false;
    std::string fileBrowserMessage;
    std::string browserPreviewPath;
    std::vector<std::string> browserPreviewLines,browserNameLines;
    std::time_t browserPreviewTimestamp=0;
    bool browserPreviewValid=false;

    // Traducciones de la interfaz; el idioma no modifica el texto del documento.
    constexpr const char* LANGUAGE_PATH = "sdmc:/3ds/Laura/language.cfg";
    const char* uiText(const char* spanish)
    {
        if(!mainMenuEnglish || spanish==nullptr) return spanish;
        struct Translation { const char* es; const char* en; };
        static const Translation translations[]={
            {"FORMATO","FORMAT"},{"Varios","Mixed"},
            {"• Puntos","• Bullets"},{"- Guiones","- Hyphens"},{"Ninguna","None"},
            {"Título","Title"},{"Subtítulo","Subtitle"},{"Encabezado 1","Heading 1"},{"Encabezado 2","Heading 2"},{"Encabezado 3","Heading 3"},{"Cita","Quote"},{"Nota","Note"},
            {"COLOR DE TEXTO","TEXT COLOR"},{"FONDO DE TEXTO","TEXT BACKGROUND"},{"Sin título","Untitled"},
            {"No se pudo acceder a la SD","Could not access the SD card"},{"No se pudo abrir la carpeta","Could not open the folder"},
            {"No hay documentos","No documents found"},{"Selecciona un documento","Select a document"},
            {"Error: tarjeta SD no disponible","Error: SD card unavailable"},{"No se pudo crear el archivo","Could not create the file"},
            {"Error al escribir el documento","Error writing the document"},{"No se pudo preparar el reemplazo del archivo","Could not prepare file replacement"},
            {"Error al reemplazar el documento","Error replacing the document"},{"Documento guardado","Document saved"},
            {"No se pudo abrir el archivo","Could not open the file"},{"Archivo demasiado grande","File is too large"},
            {"Lectura incompleta","Incomplete read"},{"El archivo no parece ser RTF válido","The file does not appear to be a valid RTF document"},
            {"Documento recuperado","Document recovered"},{"No se pudo acceder a la carpeta Laura","Could not access the Laura folder"},
            {"Nombre del archivo","File name"},
            {"No se pudo recuperar el documento","Could not recover the document"},
            {"¿Quieres proceder?","Do you want to continue?"},
            {"Accion no disponible","Action unavailable"},
            {"No se pudo cargar el diagrama del manual.","Could not load the manual diagram."},{"MAY","CAPS"},
            {"BUSCAR","SEARCH"},
            {"Anterior","Previous"},{"Siguiente","Next"},{"Reemplazar","Replace"},
            {"Texto que deseas buscar","Text to find"},{"Texto de reemplazo","Replacement text"},
            {"LICENSE.RTF es un documento protegido","LICENSE.RTF is a protected document"},
            {"Documento duplicado","Document duplicated"},{"Documento eliminado","Document deleted"},
            {"Documento renombrado","Document renamed"},{"No se pudo renombrar el documento","Could not rename the document"},
            {"Nombre de archivo no válido","Invalid file name"},{"Ya existe un archivo con ese nombre","A file with that name already exists"},
            {"No se pudo duplicar el documento","Could not duplicate the document"},{"No se pudo eliminar el documento","Could not delete the document"},
            {"AVISO","NOTICE"},{"Documento protegido","Protected document"},
            {"No puedes introducir un nombre vacío.","You cannot enter an empty file name."},
            {"Documento no disponible","Document unavailable"},{"El archivo TXT no es texto UTF-8 válido","The TXT file is not valid UTF-8 text"}
        };
        for(const Translation& item:translations)
            if(std::strcmp(spanish,item.es)==0) return item.en;
        return spanish;
    }

    constexpr const char* RECOVERY_PATH = "sdmc:/3ds/Laura/recovery.rtf";
    constexpr const char* RECOVERY_META_PATH = "sdmc:/3ds/Laura/recovery.meta";
    constexpr const char* SESSION_STATE_PATH = "sdmc:/3ds/Laura/session.state";
    u64 lastAutoSaveTime = 0;

    // Inclusive endpoints of a sequence of explicitly styled UTF-8 characters.
    // Missing style entries and noncanonical byte keys remain distinct.
    struct HistoryStyleRun
    {
        std::size_t first,last;
        TextStyle style;
    };

    struct EditorSnapshot
    {
        std::string document;
        std::size_t cursor, anchor;
        bool selection, selectionMode;
        std::map<std::size_t,int> paragraphIndents;
        std::map<std::size_t,int> paragraphAlignments;
        std::map<std::size_t,float> paragraphLineSpacing;
        std::map<std::size_t,int> paragraphListIds,paragraphTextStyles;
        std::vector<HistoryStyleRun> characterStyles;
        bool bold, italic, underline;
        float typingSize;
        u32 typingColor,typingBackground;
        int typingFamily;
        bool differential=false;
        std::size_t editPosition=0,replaceLength=0;
    };

    std::vector<EditorSnapshot> undoHistory, redoHistory;

    u64 lastLPress = 0, nextRepeatTime = 0;

    float sliderLastPosition = -1.0f;
    float sliderLastAppliedSize = 12.0f;
    bool sliderCalibrated = false;
    bool sliderMovementActive = false;
    bool sliderUndoPushed = false;
    u64 sliderLastMovementTime = 0;
    bool sizeIndicatorVisible = false;
    u64 sizeIndicatorUntil = 0,sizeIndicatorStart=0;
    constexpr u64 SIZE_INDICATOR_SLIDE_MS=180;
    u64 nextPhysicalRepeat = 0, nextUndoRepeat = 0;

    u64 nextNavigationRepeat = 0;
    u32 navigationKey = 0;
    u64 cursorLastMoved = 0;
    bool cursorVisibleThisFrame=true;
    u64 nextMenuNavigationRepeat = 0;
    u64 nextEnterRepeat = 0;

    int activeTouchKey = -1;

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

    const std::array<std::array<KeyDefinition,10>,5> keyboard = {{
        {{{"1","*","|",false},{"2","@","+",false},{"3","·","#",false},
          {"4","$","ª",false},{"5","%","",false},{"6","&","¬",false},
          {"7","/","\\",false},{"8","<","",false},{"9",">","^",false},
          {"0","=","º",false}}},
        {{{"q","Q","",true},{"w","W","",true},{"e","E","€",true},{"r","R","",true},
          {"t","T","",true},{"y","Y","",true},{"u","U","",true},{"i","I","",true},
          {"o","O","",true},{"p","P","",true}}},
        {{{"a","A","",true},{"s","S","",true},{"d","D","",true},{"f","F","",true},
          {"g","G","",true},{"h","H","",true},{"j","J","",true},{"k","K","",true},
          {"l","L","",true},{"ñ","Ñ","~",true}}},
        {{{"z","Z","",true},{"x","X","",true},{"c","C","ç",true},{"v","V","",true},
          {"b","B","",true},{"n","N","",true},{"m","M","",true},
          {",",";",",",false},{".",":","…",false},{"´","¨","`",false}}},
        {{{"«","«","«",false},{"¿","¿","¿",false},{"¡","¡","¡",false},
          {"(","[","{",false},{"-","–","–",false},{"‘","“","“",false},
          {")","]","}",false},{"?","?","?",false},{"!","!","!",false},{"»","»","»",false}}}
    }};

    std::size_t nextUTF8(const std::string& s,std::size_t p)
    {
        if(p>=s.size()) return s.size();

        ++p;

        while(p<s.size() && (static_cast<unsigned char>(s[p])&0xC0)==0x80)
            ++p;

        return p;
    }

    std::size_t previousUTF8(const std::string& s,std::size_t p)
    {
        if(!p) return 0;

        --p;

        while(p>0 && (static_cast<unsigned char>(s[p])&0xC0)==0x80)
            --p;

        return p;
    }

    std::size_t countCharacters(const std::string& s,std::size_t a,std::size_t b)
    {
        std::size_t n=0;

        while(a<b)
        {
            a=nextUTF8(s,a);
            ++n;
        }

        return n;
    }

    bool isSeparator(char c)
    {
        return c=='\n' || c=='\v' || c=='\f';
    }

    bool isWhitespace(const std::string& c)
    {
        return c==" " || c=="\t" || c=="\n" || c=="\v" || c=="\f";
    }

    std::size_t getParagraphStart(std::size_t p)
    {
        p=std::min(p,document.size());

        if(!p) return 0;

        const std::size_t n=document.find_last_of("\n\f",p-1);

        return n==std::string::npos ? 0 : n+1;
    }

    std::size_t getParagraphEnd(std::size_t p)
    {
        p=std::min(p,document.size());

        const std::size_t n=document.find_first_of("\n\f",p);

        return n==std::string::npos ? document.size() : n;
    }

    std::size_t getLogicalLineStart(std::size_t p)
    {
        p=std::min(p,document.size());

        while(p>0 && !isSeparator(document[p-1]))
            p=previousUTF8(document,p);

        return p;
    }

    int getParagraphIndent(std::size_t p)
    {
        auto it=paragraphIndents.upper_bound(getParagraphStart(p));

        if(it==paragraphIndents.begin()) return 0;

        return (--it)->second;
    }

    int getParagraphAlignment(std::size_t p)
    {
        auto it=paragraphAlignments.upper_bound(getParagraphStart(p));

        if(it==paragraphAlignments.begin()) return 0;

        return (--it)->second;
    }

    float getParagraphSpacing(std::size_t p)
    {
        auto it=paragraphLineSpacing.upper_bound(getParagraphStart(p));
        if(it==paragraphLineSpacing.begin()) return 1.0f;
        return (--it)->second;
    }

    int getParagraphTextStyle(std::size_t p)
    {
        const auto it=paragraphTextStyles.find(getParagraphStart(p));
        return it==paragraphTextStyles.end()?0:it->second;
    }

    void setTypingParagraphStyle(int id)
    {
        const auto& preset=paragraphStylePreset(id);
        typingFontSize=preset.size;
        boldEnabled=preset.bold;
        italicEnabled=preset.italic && typingFamily!=FONT_SPECIAL;
        underlineEnabled=false;
    }

    void setParagraphPreset(std::size_t p,int id)
    {
        const auto& preset=paragraphStylePreset(id);
        paragraphTextStyles[p]=id;
        paragraphAlignments[p]=preset.alignment;
        paragraphIndents[p]=preset.indent;
        paragraphLineSpacing[p]=1.0f;
    }

    int getParagraphListId(std::size_t p)
    {
        const auto it=paragraphListIds.find(getParagraphStart(p));
        return it==paragraphListIds.end()?0:it->second;
    }

    // La parte baja del identificador codifica el estilo; el resto identifica la lista.
    constexpr int LIST_ID_BASE=16;
    constexpr int LIST_STYLE_COUNT=10;
    int listStyleOf(int id) { return id>0?id%LIST_ID_BASE:0; }
    int allocateListId(int style)
    {
        int highest=0;
        for(const auto& entry:paragraphListIds) highest=std::max(highest,entry.second/LIST_ID_BASE);
        return (highest+1)*LIST_ID_BASE+style;
    }
    std::string listMarker(int style,int ordinal)
    {
        if(style==1) return "-";
        if(style==2) return "•";
        if(ordinal<=0) return {};
        if(style==3 || style==4) return std::to_string(ordinal)+(style==4?")":".");
        if(style>=5 && style<=7)
        {
            std::string label;
            const char base=style==5?'A':'a';
            for(int n=ordinal;n>0;n=(n-1)/26)
                label.insert(label.begin(),static_cast<char>(base+(n-1)%26));
            return label+(style==7?")":".");
        }
        if(style==8 || style==9)
        {
            static const int values[]={1000,900,500,400,100,90,50,40,10,9,5,4,1};
            static const char* symbols[]={"M","CM","D","CD","C","XC","L","XL","X","IX","V","IV","I"};
            std::string label;
            // Evitar marcadores desmesurados en documentos extraordinariamente largos.
            if(ordinal>3999) return std::to_string(ordinal)+".";
            for(int i=0;i<13;++i)
                while(ordinal>=values[i]) { label+=symbols[i]; ordinal-=values[i]; }
            if(style==9)
                for(char& c:label) c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            return label+".";
        }
        return {};
    }

    float measureTextWidthAtScale(const std::string& s,float scale);
    void rebuildNumberedListOrdinalCache()
    {
        numberedListOrdinalCache.clear();
        listMarkerWidths.clear();
        int previousListId=0,ordinal=0;
        for(std::size_t paragraph=0;paragraph<=document.size();)
        {
            const int listId=getParagraphListId(paragraph);
            if(listId>0)
            {
                ordinal=(listId==previousListId)?ordinal+1:1;
                numberedListOrdinalCache[paragraph]=ordinal;
                const float width=measureTextWidthAtScale(listMarker(listStyleOf(listId),ordinal),0.48f)+6.0f;
                auto& reserved=listMarkerWidths[listId];
                reserved=std::max(reserved,std::max(24.0f,width));
            }
            else ordinal=0;
            previousListId=listId;
            const std::size_t end=getParagraphEnd(paragraph);
            if(end>=document.size()) break;
            paragraph=end+1;
        }
    }

    int getNumberedListOrdinal(std::size_t p)
    {
        const auto it=numberedListOrdinalCache.find(getParagraphStart(p));
        return it==numberedListOrdinalCache.end()?0:it->second;
    }

    std::string getNumberedListMarker(std::size_t p)
    {
        return listMarker(listStyleOf(getParagraphListId(p)),getNumberedListOrdinal(p));
    }

    float getNumberedListMarkerWidth(std::size_t p)
    {
        const int id=getParagraphListId(p);
        const auto it=listMarkerWidths.find(id);
        return it==listMarkerWidths.end()?0.0f:it->second;
    }

    void adjustParagraphStyleMetadataAfterDeletion(std::size_t a,std::size_t b,int mergedStyle)
    {
        if(b<=a) return;
        const std::size_t removed=b-a;
        std::map<std::size_t,int> adjusted;
        for(const auto& e:paragraphTextStyles)
        {
            if(e.first<a) adjusted[e.first]=e.second;
            else if(e.first>=b) adjusted[e.first-removed]=e.second;
        }
        paragraphTextStyles.swap(adjusted);
        for(auto it=paragraphTextStyles.begin();it!=paragraphTextStyles.end();)
        {
            if(it->first>document.size() || getParagraphStart(it->first)!=it->first)
                it=paragraphTextStyles.erase(it);
            else ++it;
        }
        const std::size_t paragraph=getParagraphStart(a);
        if(mergedStyle>=0) paragraphTextStyles[paragraph]=mergedStyle;
        else paragraphTextStyles.erase(paragraph);
    }

    int explicitParagraphStyle(std::size_t p)
    {
        const auto it=paragraphTextStyles.find(getParagraphStart(p));
        return it==paragraphTextStyles.end()?-1:it->second;
    }

    void adjustListMetadataAfterDeletion(std::size_t a,std::size_t b,int mergedListId)
    {
        if(b<=a) return;
        const std::size_t removed=b-a;
        std::map<std::size_t,int> adjusted;
        for(const auto& e:paragraphListIds)
        {
            if(e.first<a) adjusted[e.first]=e.second;
            else if(e.first>=b) adjusted[e.first-removed]=e.second;
        }
        paragraphListIds.swap(adjusted);
        // Una unión de párrafos puede desplazar un marcador al interior del texto.
        for(auto it=paragraphListIds.begin();it!=paragraphListIds.end();)
        {
            if(it->first>document.size() || getParagraphStart(it->first)!=it->first)
                it=paragraphListIds.erase(it);
            else ++it;
        }
        const std::size_t paragraph=getParagraphStart(a);
        if(mergedListId>0) paragraphListIds[paragraph]=mergedListId;
        else paragraphListIds.erase(paragraph);
    }

    void markModified()
    {
        lastModified=std::time(nullptr);
        documentModified=true;
    }

    bool sameHistoryStyle(const TextStyle& a,const TextStyle& b)
    {
        return a.bold==b.bold && a.italic==b.italic && a.underline==b.underline &&
            a.size==b.size && a.color==b.color && a.background==b.background && a.family==b.family;
    }

    std::vector<HistoryStyleRun> captureHistoryStyles(std::size_t begin=0,
            std::size_t end=std::string::npos)
    {
        std::vector<HistoryStyleRun> runs;
        for(auto it=characterStyles.lower_bound(begin);it!=characterStyles.end() && it->first<end;++it)
        {
            const auto& entry=*it;
            if(!runs.empty() && runs.back().last<document.size() &&
               entry.first<document.size() &&
               nextUTF8(document,runs.back().last)==entry.first &&
               sameHistoryStyle(runs.back().style,entry.second))
                runs.back().last=entry.first;
            else
                runs.push_back({entry.first,entry.first,entry.second});
        }
        return runs;
    }

    void restoreHistoryStyles(const std::vector<HistoryStyleRun>& runs,bool clear=true)
    {
        if(clear) characterStyles.clear();
        for(const auto& run:runs)
        {
            const auto hint=characterStyles.lower_bound(run.first);
            for(std::size_t p=run.first;;)
            {
                characterStyles.emplace_hint(hint,p,run.style);
                if(p==run.last) break;
                p=nextUTF8(document,p);
            }
        }
    }

    EditorSnapshot makeHistoryState()
    {
        return {
            {},cursorPosition,selectionAnchor,hasSelection,selectionMode,
            paragraphIndents,paragraphAlignments,paragraphLineSpacing,
            paragraphListIds,paragraphTextStyles,{},
            boldEnabled,italicEnabled,underlineEnabled,
            typingFontSize,typingTextColor,typingBackgroundColor,typingFamily
        };
    }

    EditorSnapshot makeSnapshot()
    {
        auto state=makeHistoryState();
        state.document=document;
        state.characterStyles=captureHistoryStyles();
        return state;
    }

    // The saved substring replaces the indicated bytes in the successor state.
    // Absolute style keys and paragraph metadata reproduce the original state.
    EditorSnapshot makeDifferentialSnapshot(std::size_t position,std::size_t length,
                                            std::size_t successorLength)
    {
        auto state=makeHistoryState();
        state.differential=true;
        state.editPosition=position;
        state.replaceLength=successorLength;
        state.document=document.substr(position,length);
        state.characterStyles=captureHistoryStyles(position,position+length);
        return state;
    }

    bool historyTargetValid(const EditorSnapshot& state)
    {
        return !state.differential || (state.editPosition<=document.size() &&
            state.replaceLength<=document.size()-state.editPosition);
    }

    EditorSnapshot inverseHistoryState(const EditorSnapshot& target)
    {
        return target.differential?
            makeDifferentialSnapshot(target.editPosition,target.replaceLength,target.document.size()):
            makeSnapshot();
    }

    std::size_t historySnapshotBytes(const EditorSnapshot& s)
    {
        // Account for allocated contiguous storage and conservatively estimate
        // remaining paragraph-map nodes, not the old per-character tree.
        const std::size_t paragraphNodes=s.paragraphIndents.size()+s.paragraphAlignments.size()+
            s.paragraphLineSpacing.size()+s.paragraphListIds.size()+s.paragraphTextStyles.size();
        return sizeof(EditorSnapshot)+s.document.capacity()+1+
            s.characterStyles.capacity()*sizeof(HistoryStyleRun)+paragraphNodes*64u;
    }

    void storeHistorySnapshot(std::vector<EditorSnapshot>& destination,
                              std::vector<EditorSnapshot>& other,EditorSnapshot&& snapshot)
    {
        const std::size_t bytes=historySnapshotBytes(snapshot);
        if(bytes>HISTORY_BUDGET_BYTES)
        {
            // Never leave a gap through which an undo/redo could skip an edit.
            destination.clear();
            return;
        }
        std::size_t total=bytes;
        for(const auto& entry:destination) total+=historySnapshotBytes(entry);
        for(const auto& entry:other) total+=historySnapshotBytes(entry);
        while(total>HISTORY_BUDGET_BYTES || destination.size()+other.size()>=MAX_HISTORY)
        {
            // The front is the farthest state from the current document.
            auto& discard=!destination.empty()?destination:other;
            if(discard.empty()) break;
            total-=historySnapshotBytes(discard.front());
            discard.erase(discard.begin());
        }
        destination.push_back(std::move(snapshot));
    }

    void pushUndo()
    {
        redoHistory.clear();
        storeHistorySnapshot(undoHistory,redoHistory,makeSnapshot());
    }

    void pushDifferentialUndo(std::size_t position,std::size_t length,std::size_t successorLength)
    {
        redoHistory.clear();
        storeHistorySnapshot(undoHistory,redoHistory,
            makeDifferentialSnapshot(position,length,successorLength));
    }

    float getCharacterWidthAt(std::size_t position);
    float measureStyledRangeWidth(std::size_t start,std::size_t end);

    struct LayoutTypingStyle
    {
        float size;
        int family;
        bool bold,italic;
        bool operator==(const LayoutTypingStyle& other) const
        {
            return size==other.size && family==other.family && bold==other.bold && italic==other.italic;
        }
    };
    LayoutTypingStyle layoutTypingStyle()
    {
        return {typingFontSize,typingFamily,boldEnabled,italicEnabled};
    }
    LayoutTypingStyle builtTypingStyle{};
    bool layoutUsesTypingStyle=false;
    void resetLineGeometryCache();
    void replaceLocalLineGeometry(std::size_t first,std::size_t last,std::size_t count);

    void appendVisualLines(std::size_t begin,std::size_t end,
                           std::vector<std::pair<std::size_t,std::size_t>>& lines,
                           bool& usesTypingStyle)
    {
        std::size_t start=begin,p=begin,lastBreak=std::string::npos;
        float lineWidth=0.0f;
        float availableWidth=0.0f;
        bool paragraphWidthDirty=true;
        auto style=characterStyles.lower_bound(begin);

        while(p<end)
        {
            if(isSeparator(document[p]))
            {
                lines.push_back({start,p});
                if(document[p]!='\v') paragraphWidthDirty=true;
                ++p;
                start=p;
                lineWidth=0.0f;
                lastBreak=std::string::npos;
                continue;
            }

            if(paragraphWidthDirty)
            {
                const std::size_t paragraphStart=getParagraphStart(start);
                availableWidth=std::max(40.0f,
                    TEXT_WIDTH-getParagraphIndent(start)*INDENT_WIDTH-
                    getNumberedListMarkerWidth(paragraphStart));
                paragraphWidthDirty=false;
            }
            if(!usesTypingStyle)
            {
                while(style!=characterStyles.cend() && style->first<p) ++style;
                usesTypingStyle=style==characterStyles.cend() || style->first!=p;
            }
            const float charWidth=getCharacterWidthAt(p);

            if(p>start && lineWidth+charWidth>availableWidth)
            {
                if(lastBreak!=std::string::npos && lastBreak>start)
                {
                    lines.push_back({start,lastBreak});
                    start=lastBreak;
                    lineWidth=measureStyledRangeWidth(start,p);
                }
                else
                {
                    lines.push_back({start,p});
                    start=p;
                    lineWidth=0.0f;
                }
                lastBreak=std::string::npos;
            }

            lineWidth+=charWidth;
            const std::size_t next=nextUTF8(document,p);
            if(next-p==1 && (document[p]==' ' || document[p]=='\t')) lastBreak=next;
            p=next;
        }

        lines.push_back({start,end});
    }

    void buildVisualLines()
    {
        rebuildNumberedListOrdinalCache();
        builtTypingStyle=layoutTypingStyle();
        // TXT geometry always depends on the reading font and size, not stored styles.
        layoutUsesTypingStyle=plainTextMode;
        visualLines.clear();
        appendVisualLines(0,document.size(),visualLines,layoutUsesTypingStyle);
        resetLineGeometryCache();
    }

    // Ordinary edits within a paragraph cannot change the wrapping of other
    // paragraphs if there are no numbered lists or implicit RTF typing styles.
    struct LocalReflow
    {
        bool valid=false;
        std::size_t start=0,end=0,first=0,last=0,oldSize=0;
    };

    LocalReflow captureLocalReflow(std::size_t a,std::size_t b)
    {
        LocalReflow result;
        if(a>b || b>document.size() || visualLines.empty() ||
           !paragraphListIds.empty() || (!plainTextMode && layoutUsesTypingStyle) ||
           (layoutUsesTypingStyle && !(builtTypingStyle==layoutTypingStyle())))
            return result;
        const std::size_t start=getParagraphStart(a),end=getParagraphEnd(a);
        if(b>end || (b<document.size() && (static_cast<unsigned char>(document[b])&0xC0)==0x80))
            return result;
        const auto first=std::lower_bound(visualLines.begin(),visualLines.end(),start,
            [](const auto& line,std::size_t pos){return line.first<pos;});
        const auto last=end==document.size()?visualLines.end():
            std::lower_bound(first,visualLines.end(),end+1,
                [](const auto& line,std::size_t pos){return line.first<pos;});
        if(first==visualLines.end() || first==last || first->first!=start ||
           std::prev(last)->second!=end) return result;
        return {true,start,end,static_cast<std::size_t>(first-visualLines.begin()),
            static_cast<std::size_t>(last-visualLines.begin()),document.size()};
    }

    void rebuildAfterLocalEdit(const LocalReflow& old)
    {
        if(!old.valid || old.end>old.oldSize || old.first>=old.last ||
           old.last>visualLines.size() || !paragraphListIds.empty() ||
           document.size()<old.oldSize-old.end)
        {
            buildVisualLines(); return;
        }
        const std::size_t end=document.size()-(old.oldSize-old.end);
        if(end<old.start || getParagraphEnd(old.start)!=end)
        {
            buildVisualLines(); return;
        }
        std::vector<std::pair<std::size_t,std::size_t>> replacement;
        bool usesTypingStyle=plainTextMode;
        appendVisualLines(old.start,end,replacement,usesTypingStyle);
        if(!plainTextMode && usesTypingStyle)
        {
            buildVisualLines(); return;
        }
        // Shift the unaffected suffix by the byte delta without signed overflow.
        for(std::size_t i=old.last;i<visualLines.size();++i)
        {
            auto& line=visualLines[i];
            line.first=end+(line.first-old.end);
            line.second=end+(line.second-old.end);
        }
        visualLines.erase(visualLines.begin()+old.first,visualLines.begin()+old.last);
        visualLines.insert(visualLines.begin()+old.first,replacement.begin(),replacement.end());
        builtTypingStyle=layoutTypingStyle();
        layoutUsesTypingStyle=plainTextMode;
        replaceLocalLineGeometry(old.first,old.last,replacement.size());
    }

    void ensureVisualLines()
    {
        if(visualLines.empty() || (layoutUsesTypingStyle && !(builtTypingStyle==layoutTypingStyle())))
            buildVisualLines();
    }

    std::size_t findCursorLine()
    {
        if(visualLines.empty()) return 0;
        const auto it=std::upper_bound(visualLines.begin(),visualLines.end(),cursorPosition,
            [](std::size_t position,const auto& line){ return position<line.first; });
        return it==visualLines.begin()?0:static_cast<std::size_t>((it-visualLines.begin())-1);
    }

    float measureTextHeightAtScale(const std::string& s,float scale);
    struct GlyphMetrics { float ascent,descent; };
    struct LineGeometry
    {
        GlyphMetrics metrics{0,0};
        float width=-1.0f;
        bool measured=false;
    };
    std::vector<LineGeometry> lineGeometry;
    bool documentCountsDirty=true,documentPagesDirty=true;
    u64 pageTypingStart=0,pageTypingLast=0;

    void resetLineGeometryCache()
    {
        lineGeometry.assign(visualLines.size(),LineGeometry{});
        documentCountsDirty=documentPagesDirty=true;
        pageTypingStart=pageTypingLast=0;
    }

    void replaceLocalLineGeometry(std::size_t first,std::size_t last,std::size_t count)
    {
        if(first>last || last>lineGeometry.size() ||
           lineGeometry.size()-(last-first)+count!=visualLines.size())
        {
            resetLineGeometryCache();
            return;
        }
        lineGeometry.erase(lineGeometry.begin()+first,lineGeometry.begin()+last);
        lineGeometry.insert(lineGeometry.begin()+first,count,LineGeometry{});
        documentCountsDirty=documentPagesDirty=true;
        pageTypingStart=pageTypingLast=0;
    }

    // The A4 estimate may lag typing briefly, but never indefinitely. All other
    // layout changes retain immediate page calculation.
    u64 typingPageRefreshStart()
    {
        if(pageTypingStart) return pageTypingStart;
        return documentPagesDirty?0:osGetTime();
    }
    void deferTypingPageRefresh(u64 start)
    {
        if(start)
        {
            pageTypingStart=start;
            pageTypingLast=osGetTime();
        }
    }

    float cachedLineWidth(std::size_t line)
    {
        auto& geometry=lineGeometry[line];
        if(geometry.width<0.0f)
            geometry.width=measureStyledRangeWidth(visualLines[line].first,visualLines[line].second);
        return geometry.width;
    }

    GlyphMetrics documentGlyphMetrics(const TextStyle& style,const std::string& glyph,float scale);
    GlyphMetrics characterGlyphMetrics(std::size_t position);
    float documentGlyphHeight(const TextStyle& style,const std::string& glyph,float scale);

    TextStyle getCursorStyle();
    void syncTypingStyleToCursor();

    GlyphMetrics rangeGlyphMetrics(std::size_t start,std::size_t end)
    {
        GlyphMetrics m{0,0};
        for(std::size_t p=start;p<end;p=nextUTF8(document,p))
        {
            if(isSeparator(document[p])) continue;
            const auto g=characterGlyphMetrics(p);
            m.ascent=std::max(m.ascent,g.ascent);
            m.descent=std::max(m.descent,g.descent);
        }
        return m;
    }

    GlyphMetrics rawVisualLineGlyphMetrics(std::size_t line)
    {
        if(line>=visualLines.size()) return {0,0};
        const auto range=visualLines[line];
        if(range.first==range.second)
        {
            const bool current=getParagraphStart(cursorPosition)==getParagraphStart(range.first);
            if(current || explicitParagraphStyle(range.first)>=0)
            {
                const auto& preset=paragraphStylePreset(getParagraphTextStyle(range.first));
                TextStyle st; st.size=preset.size;
                if(current) st={boldEnabled,italicEnabled,underlineEnabled,typingFontSize,typingTextColor,typingBackgroundColor,typingFamily};
                return documentGlyphMetrics(st,"M",TEXT_SCALE*(st.size/12.0f));
            }
        }
        auto& geometry=lineGeometry[line];
        if(!geometry.measured)
        {
            geometry.metrics=rangeGlyphMetrics(range.first,range.second);
            geometry.measured=true;
        }
        return geometry.metrics;
    }

    GlyphMetrics visualLineGlyphMetrics(std::size_t line)
    {
        auto metrics=rawVisualLineGlyphMetrics(line);
        // A fixed-size marker must also fit empty or smaller-than-12pt items.
        if(line<visualLines.size())
        {
            const auto start=visualLines[line].first;
            if(start==getParagraphStart(start) && getParagraphListId(start)>0)
            {
                TextStyle markerStyle; markerStyle.family=FONT_NATIVE;
                const auto marker=documentGlyphMetrics(markerStyle,"M",0.48f);
                metrics.ascent=std::max(metrics.ascent,marker.ascent);
                metrics.descent=std::max(metrics.descent,marker.descent);
            }
        }
        if(showParagraphMarks && line<visualLines.size())
        {
            const auto end=visualLines[line].second;
            if(end<document.size() && document[end]=='\n')
            {
                TextStyle mark; mark.family=FONT_NATIVE;
                const auto m=documentGlyphMetrics(mark,"¶",0.56f);
                metrics.ascent=std::max(metrics.ascent,m.ascent);
                metrics.descent=std::max(metrics.descent,m.descent);
            }
        }
        return metrics;
    }

    float getVisualLineHeight(std::size_t line,GlyphMetrics* measuredMetrics=nullptr)
    {
        if(line>=visualLines.size())
        {
            if(measuredMetrics) *measuredMetrics=GlyphMetrics{0,0};
            return LINE_HEIGHT;
        }
        const auto metrics=visualLineGlyphMetrics(line);
        if(measuredMetrics) *measuredMetrics=metrics;
        float height=std::max(LINE_HEIGHT,metrics.ascent+metrics.descent+3.0f)*
                     getParagraphSpacing(visualLines[line].first);
        const auto end=visualLines[line].second;
        if(showParagraphMarks && end<document.size() && document[end]=='\n')
            height=std::max(height,metrics.ascent+metrics.descent+2.0f);
        return height;
    }

    float getLineY(std::size_t line)
    {
        float y=TEXT_Y;
        for(std::size_t i=firstVisibleLine;i<line && i<visualLines.size();++i)
            y+=getVisualLineHeight(i);
        return y;
    }

    void updateScroll()
    {
        viewportDetached=false;
        ensureVisualLines();
        if(visualLines.empty()) { firstVisibleLine=0; return; }

        const std::size_t line=findCursorLine();
        if(line<firstVisibleLine) firstVisibleLine=line;
        firstVisibleLine=std::min(firstVisibleLine,line);

        while(firstVisibleLine<line &&
              getLineY(line)+getVisualLineHeight(line)>TEXT_BOTTOM)
            ++firstVisibleLine;

        if(firstVisibleLine>=visualLines.size())
            firstVisibleLine=visualLines.size()-1;
    }

    void clearSelection()
    {
        hasSelection=false;
        selectionMode=false;
        selectionAnchor=cursorPosition;
    }

    std::size_t selectionStart()
    {
        return std::min(cursorPosition,selectionAnchor);
    }

    std::size_t selectionEnd()
    {
        return std::max(cursorPosition,selectionAnchor);
    }

    void deleteSelection()
    {
        if(!hasSelection) return;

        const auto a=selectionStart(),b=selectionEnd();
        const std::size_t removed=b-a;

        const int indent=getParagraphIndent(a);
        const int alignment=getParagraphAlignment(a);
        const float spacing=getParagraphSpacing(a);
        const int listId=getParagraphListId(a);

        std::map<std::size_t,TextStyle> styles;

        for(const auto& e:characterStyles)
        {
            if(e.first<a)
                styles[e.first]=e.second;
            else if(e.first>=b)
                styles[e.first-removed]=e.second;
        }

        std::map<std::size_t,int> indents;

        for(const auto& e:paragraphIndents)
        {
            if(e.first<a)
                indents[e.first]=e.second;
            else if(e.first>=b)
                indents[e.first-removed]=e.second;
        }

        std::map<std::size_t,int> alignments;

        for(const auto& e:paragraphAlignments)
        {
            if(e.first<a)
                alignments[e.first]=e.second;
            else if(e.first>=b)
                alignments[e.first-removed]=e.second;
        }

        std::map<std::size_t,float> spacings;

        for(const auto& e:paragraphLineSpacing)
        {
            if(e.first<a)
                spacings[e.first]=e.second;
            else if(e.first>=b)
                spacings[e.first-removed]=e.second;
        }

        const int mergedTextStyle=explicitParagraphStyle(a);
        document.erase(a,removed);
        adjustParagraphStyleMetadataAfterDeletion(a,b,mergedTextStyle);
        adjustListMetadataAfterDeletion(a,b,listId);

        characterStyles.swap(styles);
        paragraphIndents.swap(indents);
        paragraphAlignments.swap(alignments);
        paragraphLineSpacing.swap(spacings);

        const std::size_t paragraph=getParagraphStart(a);

        paragraphIndents[paragraph]=indent;
        paragraphAlignments[paragraph]=alignment;
        paragraphLineSpacing[paragraph]=spacing;

        cursorPosition=a;
        clearSelection();
        preferredVerticalColumn=-1;
    }

    void shiftCharacterStylesForInsertion(std::size_t p,std::size_t length);
    void eraseCharacterStyleRange(std::size_t a,std::size_t b);

    void restoreSnapshot(EditorSnapshot&& s)
    {
        const auto local=s.differential?
            captureLocalReflow(s.editPosition,s.editPosition+s.replaceLength):LocalReflow{};
        const u64 pageRefresh=s.differential?typingPageRefreshStart():0;
        if(s.differential)
        {
            const auto p=s.editPosition;
            document.replace(p,s.replaceLength,s.document);
            eraseCharacterStyleRange(p,p+s.replaceLength);
            shiftCharacterStylesForInsertion(p,s.document.size());
        }
        else document=std::move(s.document);
        cursorPosition=std::min(s.cursor,document.size());
        selectionAnchor=std::min(s.anchor,document.size());

        hasSelection=s.selection;
        selectionMode=s.selectionMode;

        paragraphIndents=std::move(s.paragraphIndents);
        paragraphAlignments=std::move(s.paragraphAlignments);
        paragraphLineSpacing=std::move(s.paragraphLineSpacing);
        paragraphListIds=std::move(s.paragraphListIds);
        paragraphTextStyles=std::move(s.paragraphTextStyles);
        restoreHistoryStyles(s.characterStyles,!s.differential);

        boldEnabled=s.bold;
        italicEnabled=s.italic;
        underlineEnabled=s.underline;
        typingFontSize=s.typingSize;
        typingTextColor=s.typingColor;
        typingBackgroundColor=s.typingBackground;
        typingFamily=s.typingFamily;
        if(plainTextMode) syncTypingStyleToCursor();

        pendingDeadKey.clear();
        preferredVerticalColumn=-1;

        rebuildAfterLocalEdit(local);
        updateScroll();
        deferTypingPageRefresh(pageRefresh);
        markModified();
    }

    void undoAction(int amount=1)
    {
        while(amount-->0 && !undoHistory.empty())
        {
            if(!historyTargetValid(undoHistory.back()))
            {
                undoHistory.clear(); redoHistory.clear(); return;
            }
            EditorSnapshot current=inverseHistoryState(undoHistory.back());
            EditorSnapshot s=std::move(undoHistory.back());
            undoHistory.pop_back();
            storeHistorySnapshot(redoHistory,undoHistory,std::move(current));

            restoreSnapshot(std::move(s));
        }
    }

    void redoAction()
    {
        if(redoHistory.empty()) return;

        if(!historyTargetValid(redoHistory.back()))
        {
            undoHistory.clear(); redoHistory.clear(); return;
        }
        EditorSnapshot current=inverseHistoryState(redoHistory.back());
        EditorSnapshot s=std::move(redoHistory.back());
        redoHistory.pop_back();
        storeHistorySnapshot(undoHistory,redoHistory,std::move(current));

        restoreSnapshot(std::move(s));
    }

    // Move existing map nodes instead of allocating a second per-character tree.
    void shiftCharacterStylesForInsertion(std::size_t p,std::size_t length)
    {
        if(!length) return;
        auto hint=characterStyles.end();
        while(hint!=characterStyles.begin())
        {
            auto previous=std::prev(hint);
            if(previous->first<p) break;
            auto node=characterStyles.extract(previous);
            node.key()+=length;
            hint=characterStyles.insert(hint,std::move(node));
        }
    }

    void eraseCharacterStyleRange(std::size_t a,std::size_t b)
    {
        if(b<=a) return;
        auto it=characterStyles.lower_bound(b);
        characterStyles.erase(characterStyles.lower_bound(a),it);
        while(it!=characterStyles.end())
        {
            auto current=it++;
            auto node=characterStyles.extract(current);
            node.key()-=b-a;
            characterStyles.insert(it,std::move(node));
        }
    }

    void insertDocumentText(std::size_t p,const std::string& value)
    {
        if(value.empty()) return;

        p=std::min(p,document.size());
        if(plainTextMode)
        {
            std::string text=value;
            for(char& c:text) if(c=='\v' || c=='\f' || c=='\r') c='\n';
            document.insert(p,text);
            return;
        }

        const int inheritedIndent=getParagraphIndent(p);
        const int inheritedAlignment=getParagraphAlignment(p);
        const float inheritedSpacing=getParagraphSpacing(p);
        const int inheritedListId=getParagraphListId(p);
        const int inheritedTextStyle=explicitParagraphStyle(p);

        std::map<std::size_t,int> indents;

        for(const auto& e:paragraphIndents)
            indents[e.first>p?e.first+value.size():e.first]=e.second;

        std::map<std::size_t,int> alignments;

        for(const auto& e:paragraphAlignments)
            alignments[e.first>p?e.first+value.size():e.first]=e.second;

        std::map<std::size_t,float> spacings;

        for(const auto& e:paragraphLineSpacing)
            spacings[e.first>p?e.first+value.size():e.first]=e.second;

        std::map<std::size_t,int> listIds;
        for(const auto& e:paragraphListIds)
            listIds[e.first>p?e.first+value.size():e.first]=e.second;

        std::map<std::size_t,int> textStyles;
        for(const auto& e:paragraphTextStyles)
            textStyles[e.first>p?e.first+value.size():e.first]=e.second;

        document.insert(p,value);
        shiftCharacterStylesForInsertion(p,value.size());

        for(std::size_t i=0;i<value.size();)
        {
            if(value[i]=='\n' || value[i]=='\f')
            {
                indents[p+i+1]=inheritedIndent;
                alignments[p+i+1]=inheritedAlignment;
                spacings[p+i+1]=inheritedSpacing;
                if(inheritedListId>0) listIds[p+i+1]=inheritedListId;
                else listIds.erase(p+i+1);
                if(inheritedTextStyle>=0) textStyles[p+i+1]=inheritedTextStyle;
                else textStyles.erase(p+i+1);
            }

            if(isSeparator(value[i]))
            {
                ++i;
                continue;
            }

            const std::size_t next=nextUTF8(value,i);

            characterStyles[p+i]={boldEnabled,italicEnabled,underlineEnabled,
                                  typingFontSize,typingTextColor,typingBackgroundColor,typingFamily};

            i=next;
        }

        paragraphIndents.swap(indents);
        paragraphAlignments.swap(alignments);
        paragraphLineSpacing.swap(spacings);
        paragraphListIds.swap(listIds);
        paragraphTextStyles.swap(textStyles);

        if(paragraphIndents.find(0)==paragraphIndents.end())
            paragraphIndents[0]=0;

        if(paragraphAlignments.find(0)==paragraphAlignments.end())
            paragraphAlignments[0]=0;

        if(paragraphLineSpacing.find(0)==paragraphLineSpacing.end())
            paragraphLineSpacing[0]=1.0f;
    }

    void insertRaw(const std::string& value)
    {
        if(value.empty()) return;

        // Complex edits (selection replacement, paragraph/page breaks) use the full layout.
        const bool simple=!hasSelection && value.find_first_of("\n\v\f\r")==std::string::npos &&
            (static_cast<unsigned char>(value.front())&0xC0)!=0x80;
        const auto local=simple?captureLocalReflow(cursorPosition,cursorPosition):LocalReflow{};
        const u64 pageRefresh=simple?typingPageRefreshStart():0;
        if(local.valid && (!plainTextMode || characterStyles.empty()))
            pushDifferentialUndo(cursorPosition,0,value.size());
        else pushUndo();

        if(hasSelection)
            deleteSelection();

        insertDocumentText(cursorPosition,value);

        cursorPosition+=value.size();

        clearSelection();
        preferredVerticalColumn=-1;

        rebuildAfterLocalEdit(local);
        updateScroll();
        deferTypingPageRefresh(pageRefresh);
        markModified();
    }

    bool copySelection()
    {
        if(!hasSelection) return false;

        const std::size_t a=selectionStart();
        const std::size_t b=selectionEnd();

        if(a>=b || b>document.size()) return false;
        clipboard.text=document.substr(a,b-a);
        clipboard.styles.clear();
        clipboard.listIds.clear();
        clipboard.paragraphStyles.clear();
        const std::size_t firstParagraph=getParagraphStart(a);
        for(std::size_t paragraph=firstParagraph;paragraph<b;)
        {
            const std::size_t offset=paragraph<=a?0:paragraph-a;
            clipboard.listIds[offset]=getParagraphListId(paragraph);
            clipboard.paragraphStyles[offset]={explicitParagraphStyle(paragraph),getParagraphAlignment(paragraph),
                                               getParagraphIndent(paragraph),getParagraphSpacing(paragraph)};
            const std::size_t end=getParagraphEnd(paragraph);
            if(end>=b || end>=document.size()) break;
            paragraph=end+1;
        }

        for(auto it=characterStyles.lower_bound(a);it!=characterStyles.end() && it->first<b;++it)
            clipboard.styles.emplace(it->first-a,it->second);
        return true;
    }

    void pasteClipboard(bool plain)
    {
        plain=plain || plainTextMode;
        if(clipboard.text.empty()) return;

        pushUndo();

        if(hasSelection)
            deleteSelection();

        const std::size_t start=cursorPosition;

        insertDocumentText(cursorPosition,clipboard.text);

        if(!plain)
        {
            for(const auto& e:clipboard.styles)
                characterStyles[start+e.first]=e.second;
            std::map<int,int> remappedIds;
            int nextListId=0;
            for(const auto& e:paragraphListIds) nextListId=std::max(nextListId,e.second/LIST_ID_BASE);
            for(const auto& e:clipboard.listIds)
            {
                int destinationId=0;
                if(e.second>0)
                {
                    auto mapped=remappedIds.find(e.second);
                    if(mapped==remappedIds.end())
                        mapped=remappedIds.emplace(e.second,(++nextListId)*LIST_ID_BASE+listStyleOf(e.second)).first;
                    destinationId=mapped->second;
                }
                const std::size_t destination=getParagraphStart(start+e.first);
                if(destinationId>0) paragraphListIds[destination]=destinationId;
                else paragraphListIds.erase(destination);
            }
            for(const auto& e:clipboard.paragraphStyles)
            {
                const std::size_t destination=getParagraphStart(start+e.first);
                if(e.second.id>=0)
                {
                    paragraphTextStyles[destination]=e.second.id;
                    paragraphAlignments[destination]=e.second.alignment;
                    paragraphIndents[destination]=e.second.indent;
                    paragraphLineSpacing[destination]=e.second.spacing;
                }
                else paragraphTextStyles.erase(destination);
            }
        }

        cursorPosition+=clipboard.text.size();
        if(!plain && !clipboard.paragraphStyles.empty()) syncTypingStyleToCursor();

        clearSelection();
        preferredVerticalColumn=-1;

        buildVisualLines();
        updateScroll();
        markModified();
        showClipboardFeedback(ClipboardFeedback::Paste);
    }

    void insertCharacter(const std::string& value)
    {
        if(value.empty()) return;

        if(pendingDeadKey.empty())
        {
            insertRaw(value);
            return;
        }

        const std::string dead=pendingDeadKey;
        pendingDeadKey.clear();

        struct C
        {
            const char*d;
            const char*l;
            const char*r;
        };

        static const C combos[]={
            {"´","a","á"},{"´","e","é"},{"´","i","í"},{"´","o","ó"},{"´","u","ú"},
            {"´","A","Á"},{"´","E","É"},{"´","I","Í"},{"´","O","Ó"},{"´","U","Ú"},
            {"¨","u","ü"},{"¨","U","Ü"},
            {"`","a","à"},{"`","e","è"},{"`","i","ì"},{"`","o","ò"},{"`","u","ù"},
            {"^","a","â"},{"^","e","ê"},{"^","i","î"},{"^","o","ô"},{"^","u","û"}
        };

        std::string result=dead+value;

        for(const C& c:combos)
        {
            if(dead==c.d && value==c.l)
            {
                result=c.r;
                break;
            }
        }

        insertRaw(result);
    }

    void activateDeadKey(const std::string& a)
    {
        if(!pendingDeadKey.empty())
            insertRaw(pendingDeadKey);

        pendingDeadKey=a;
    }

    template<class T>
    void shiftParagraphMapAfterBackspace(std::map<std::size_t,T>& entries,
                                         std::size_t a,std::size_t b)
    {
        if(b<=a) return;
        auto it=entries.upper_bound(b);
        entries.erase(entries.upper_bound(a),it);
        while(it!=entries.end())
        {
            auto current=it++;
            auto node=entries.extract(current);
            node.key()-=b-a;
            entries.insert(it,std::move(node));
        }
    }

    void backspace()
    {
        if(!pendingDeadKey.empty())
        {
            pendingDeadKey.clear();
            return;
        }

        if(hasSelection)
        {
            pushUndo();
            deleteSelection();

            buildVisualLines();
            updateScroll();
            markModified();

            return;
        }

        if(cursorPosition==getParagraphStart(cursorPosition) && getParagraphListId(cursorPosition)>0)
        {
            pushUndo();
            paragraphListIds.erase(cursorPosition);
            buildVisualLines(); updateScroll(); markModified();
            return;
        }
        if(!cursorPosition) return;

        const std::size_t p=previousUTF8(document,cursorPosition);
        const int listId=getParagraphListId(p);
        const bool simple=!isSeparator(document[p]);
        const auto local=simple?captureLocalReflow(p,cursorPosition):LocalReflow{};
        const u64 pageRefresh=simple?typingPageRefreshStart():0;
        const std::size_t len=cursorPosition-p;
        // Retain the original path for any unexpected interior-byte style keys.
        const auto interior=characterStyles.upper_bound(p);
        const bool unusualKeys=interior!=characterStyles.end() && interior->first<cursorPosition;
        if(local.valid && !unusualKeys && (!plainTextMode || characterStyles.empty()))
            pushDifferentialUndo(p,len,0);
        else pushUndo();
        std::map<std::size_t,TextStyle> styles;
        if(unusualKeys)
            for(const auto& e:characterStyles)
            {
                if(e.first<p) styles[e.first]=e.second;
                else if(e.first>p) styles[e.first-len]=e.second;
            }

        const int mergedTextStyle=explicitParagraphStyle(p);
        document.erase(p,len);
        adjustParagraphStyleMetadataAfterDeletion(p,cursorPosition,mergedTextStyle);
        adjustListMetadataAfterDeletion(p,cursorPosition,listId);

        if(unusualKeys) characterStyles.swap(styles);
        else eraseCharacterStyleRange(p,cursorPosition);
        shiftParagraphMapAfterBackspace(paragraphIndents,p,cursorPosition);
        shiftParagraphMapAfterBackspace(paragraphAlignments,p,cursorPosition);
        shiftParagraphMapAfterBackspace(paragraphLineSpacing,p,cursorPosition);

        cursorPosition=p;

        clearSelection();
        preferredVerticalColumn=-1;

        rebuildAfterLocalEdit(unusualKeys?LocalReflow{}:local);
        updateScroll();
        deferTypingPageRefresh(pageRefresh);
        markModified();
    }

    void insertTab()
    {
        insertCharacter("\t");
    }

    void increaseIndent()
    {
        const std::size_t p=getParagraphStart(cursorPosition);

        pushUndo();

        int& n=paragraphIndents[p];

        if(n<MAX_INDENT_LEVEL)
            ++n;

        buildVisualLines();
        updateScroll();
        markModified();
    }

    void resetIndent()
    {
        const std::size_t p=getParagraphStart(cursorPosition);

        pushUndo();

        if(hasSelection)
        {
            const std::size_t a=getParagraphStart(selectionStart());
            const std::size_t b=getParagraphEnd(selectionEnd());

            for(auto& e:paragraphIndents)
            {
                if(e.first>=a && e.first<=b)
                    e.second=0;
            }
        }
        else
        {
            paragraphIndents[p]=0;
        }

        buildVisualLines();
        updateScroll();
        markModified();
    }

    void deleteWord()
    {
        if(hasSelection)
        {
            pushUndo();
            deleteSelection();
        }
        else
        {
            if(!cursorPosition) return;

            std::size_t p=cursorPosition;

            while(p>0)
            {
                std::size_t q=previousUTF8(document,p);

                if(!isWhitespace(document.substr(q,p-q)))
                    break;

                p=q;
            }

            while(p>0)
            {
                std::size_t q=previousUTF8(document,p);

                if(isWhitespace(document.substr(q,p-q)))
                    break;

                p=q;
            }

            if(p==cursorPosition) return;

            pushUndo();

            const std::size_t len=cursorPosition-p;
            const int listId=getParagraphListId(p);

            std::map<std::size_t,TextStyle> styles;

            for(const auto&e:characterStyles)
            {
                if(e.first<p)
                    styles[e.first]=e.second;
                else if(e.first>=cursorPosition)
                    styles[e.first-len]=e.second;
            }

            characterStyles.swap(styles);

            std::map<std::size_t,int> indents;
            std::map<std::size_t,int> alignments;
            std::map<std::size_t,float> spacings;

            for(const auto&e:paragraphIndents)
            {
                if(e.first>p && e.first<=cursorPosition) continue;

                indents[e.first>cursorPosition?e.first-len:e.first]=e.second;
            }

            for(const auto&e:paragraphAlignments)
            {
                if(e.first>p && e.first<=cursorPosition) continue;

                alignments[e.first>cursorPosition?e.first-len:e.first]=e.second;
            }

            for(const auto&e:paragraphLineSpacing)
            {
                if(e.first>p && e.first<=cursorPosition) continue;

                spacings[e.first>cursorPosition?e.first-len:e.first]=e.second;
            }

            const int mergedTextStyle=explicitParagraphStyle(p);
            document.erase(p,len);
            adjustParagraphStyleMetadataAfterDeletion(p,cursorPosition,mergedTextStyle);
            adjustListMetadataAfterDeletion(p,cursorPosition,listId);

            paragraphIndents.swap(indents);
            paragraphAlignments.swap(alignments);
            paragraphLineSpacing.swap(spacings);

            cursorPosition=p;
            clearSelection();
        }

        preferredVerticalColumn=-1;

        buildVisualLines();
        updateScroll();
        markModified();
    }

    void deleteLine()
    {
        if(hasSelection)
        {
            pushUndo();
            deleteSelection();
        }
        else
        {
            if(!cursorPosition) return;

            const std::size_t start=getLogicalLineStart(cursorPosition);

            std::size_t a=start,b=cursorPosition;

            if(a==b)
            {
                a=previousUTF8(document,cursorPosition);

                if(!isSeparator(document[a]))
                    return;

                b=cursorPosition;
            }

            if(a==b) return;

            pushUndo();

            const std::size_t len=b-a;
            const int listId=getParagraphListId(a);

            std::map<std::size_t,TextStyle> styles;

            for(const auto&e:characterStyles)
            {
                if(e.first<a)
                    styles[e.first]=e.second;
                else if(e.first>=b)
                    styles[e.first-len]=e.second;
            }

            characterStyles.swap(styles);

            std::map<std::size_t,int> indents;
            std::map<std::size_t,int> alignments;
            std::map<std::size_t,float> spacings;

            for(const auto&e:paragraphIndents)
            {
                if(e.first>a && e.first<=b) continue;

                indents[e.first>b?e.first-len:e.first]=e.second;
            }

            for(const auto&e:paragraphAlignments)
            {
                if(e.first>a && e.first<=b) continue;

                alignments[e.first>b?e.first-len:e.first]=e.second;
            }

            for(const auto&e:paragraphLineSpacing)
            {
                if(e.first>a && e.first<=b) continue;

                spacings[e.first>b?e.first-len:e.first]=e.second;
            }

            const int mergedTextStyle=explicitParagraphStyle(a);
            document.erase(a,len);
            adjustParagraphStyleMetadataAfterDeletion(a,b,mergedTextStyle);
            adjustListMetadataAfterDeletion(a,b,listId);

            paragraphIndents.swap(indents);
            paragraphAlignments.swap(alignments);
            paragraphLineSpacing.swap(spacings);

            cursorPosition=a;
            clearSelection();
        }

        preferredVerticalColumn=-1;

        buildVisualLines();
        updateScroll();
        markModified();
    }

    // TXT list prefixes are characters; no RTF list metadata is used.
    int plainMarkerOrdinal(const std::string& prefix,int style)
    {
        if(style==1 || style==2) return prefix==listMarker(style,1)?1:0;
        if(style==3 || style==4)
        {
            if(prefix.size()<2 || prefix.back()!=(style==3?'.':')')) return 0;
            int n=0;
            for(std::size_t i=0;i+1<prefix.size();++i)
            {
                if(prefix[i]<'0'||prefix[i]>'9'||n>1000000) return 0;
                n=n*10+prefix[i]-'0';
            }
            return n>0 && listMarker(style,n)==prefix?n:0;
        }
        if(style>=5 && style<=7)
        {
            if(prefix.size()<2 || prefix.back()!=(style==7?')':'.')) return 0;
            int n=0; const char base=style==5?'A':'a';
            for(std::size_t i=0;i+1<prefix.size();++i)
            {
                if(prefix[i]<base||prefix[i]>base+25||n>1000000) return 0;
                n=n*26+prefix[i]-base+1;
            }
            return n>0 && listMarker(style,n)==prefix?n:0;
        }
        if(style==8 || style==9)
        {
            if(prefix.size()<2 || prefix.size()>16 || prefix.back()!='.') return 0;
            int n=0,previous=0;
            for(std::size_t i=prefix.size()-1;i>0;--i)
            {
                const char c=prefix[i-1];
                const char upper=static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
                const int value=upper=='I'?1:upper=='V'?5:upper=='X'?10:upper=='L'?50:upper=='C'?100:upper=='D'?500:upper=='M'?1000:0;
                if(!value) return 0;
                n+=value<previous?-value:value; previous=value;
            }
            return n>0 && listMarker(style,n)==prefix?n:0;
        }
        return 0;
    }
    int detectPlainMarker(std::size_t p,int& ordinal,std::size_t& length)
    {
        p=getParagraphStart(p); ordinal=0; length=0;
        const std::size_t space=document.find(' ',p);
        if(space==std::string::npos || space>=getParagraphEnd(p) || space-p>20) return 0;
        const std::string prefix=document.substr(p,space-p);
        const int order[]={plainListStyle,1,2,3,4,8,9,5,6,7};
        for(int style:order) if(style>0 && (ordinal=plainMarkerOrdinal(prefix,style))>0)
        { length=space-p+1; return style; }
        return 0;
    }
    int displayedPlainListStyle()
    {
        int ordinal=0; std::size_t length=0;
        return detectPlainMarker(cursorPosition,ordinal,length);
    }

    void insertParagraphBreak(bool continueList=true)
    {
        if(plainTextMode)
        {
            pushUndo();
            if(hasSelection) deleteSelection();
            const std::size_t start=getParagraphStart(cursorPosition);
            int ordinal=0; std::size_t markerLength=0;
            const int style=continueList?detectPlainMarker(start,ordinal,markerLength):0;
            const bool atEnd=cursorPosition==getParagraphEnd(start);
            if(style && atEnd && cursorPosition==start+markerLength)
            {
                document.erase(start,markerLength); cursorPosition=start;
                plainListStyle=0;
            }
            else
            {
                std::string value="\n";
                if(style && atEnd) value+=listMarker(style,ordinal+1)+" ";
                insertDocumentText(cursorPosition,value); cursorPosition+=value.size();
            }
            clearSelection(); preferredVerticalColumn=-1;
            buildVisualLines(); updateScroll(); markModified(); return;
        }
        pushUndo();
        if(hasSelection) deleteSelection();
        const std::size_t start=getParagraphStart(cursorPosition);
        const int id=getParagraphListId(start);
        const int textStyle=getParagraphTextStyle(start);
        const bool atEnd=cursorPosition==getParagraphEnd(start);
        if(continueList && id>0 && getParagraphEnd(start)==start)
            paragraphListIds.erase(start);
        else
        {
            insertDocumentText(cursorPosition,"\n");
            ++cursorPosition;
            if(!continueList) paragraphListIds.erase(getParagraphStart(cursorPosition));
            const int next=paragraphStylePreset(textStyle).next;
            if(atEnd && next!=textStyle)
            {
                setParagraphPreset(getParagraphStart(cursorPosition),next);
                setTypingParagraphStyle(next);
            }
        }
        clearSelection();
        preferredVerticalColumn=-1;
        buildVisualLines();
        updateScroll();
        markModified();
    }

    void insertLineBreak()
    {
        if(plainTextMode) { insertParagraphBreak(); return; }
        const std::size_t position=hasSelection?selectionStart():cursorPosition;
        const int style=getParagraphTextStyle(position);
        if(getParagraphListId(position)>0 || (style>=1 && style<=5)) insertParagraphBreak();
        else insertCharacter("\v");
    }

    void insertPageBreak()
    {
        if(plainTextMode) { insertParagraphBreak(false); return; }
        // El salto de página es un separador propio: termina el párrafo actual
        // y comienza uno nuevo en la página siguiente.
        insertCharacter("\f");
    }

    void prepareCursorMovement(bool selecting)
    {
        if(selecting)
        {
            if(!selectionMode)
            {
                selectionMode=true;
                selectionAnchor=cursorPosition;
            }
        }
        else if(selectionMode)
        {
            selectionMode=false;
            hasSelection=(cursorPosition!=selectionAnchor);
        }
        else if(hasSelection)
        {
            clearSelection();
        }
    }

    void finishCursorMovement()
    {
        syncTypingStyleToCursor();
        if(selectionMode)
            hasSelection=(cursorPosition!=selectionAnchor);

        cursorLastMoved=osGetTime();
        updateScroll();
    }

    void moveCursorHorizontal(int dir,bool selecting)
    {
        prepareCursorMovement(selecting);

        if(dir<0)
            cursorPosition=previousUTF8(document,cursorPosition);
        else if(dir>0)
            cursorPosition=nextUTF8(document,cursorPosition);

        preferredVerticalColumn=-1;

        finishCursorMovement();
    }

    int getCursorColumn(std::size_t line)
    {
        if(line>=visualLines.size()) return 0;

        const std::size_t start=visualLines[line].first;
        const std::size_t end=std::min(cursorPosition,visualLines[line].second);

        return static_cast<int>(countCharacters(document,start,end));
    }

    std::size_t getPositionAtColumn(std::size_t line,int column)
    {
        if(line>=visualLines.size())
            return document.size();

        std::size_t p=visualLines[line].first;
        const std::size_t end=visualLines[line].second;

        while(column>0 && p<end)
        {
            p=nextUTF8(document,p);
            --column;
        }

        return p;
    }

    void moveCursorVertical(int direction,bool selecting)
    {
        ensureVisualLines();

        if(visualLines.empty()) return;

        const std::size_t currentLine=findCursorLine();

        if(preferredVerticalColumn<0)
            preferredVerticalColumn=getCursorColumn(currentLine);

        prepareCursorMovement(selecting);

        if((direction<0 && currentLine==0) ||
           (direction>0 && currentLine+1==visualLines.size()))
        {
            cursorPosition=direction<0?0:document.size();
            preferredVerticalColumn=-1;
        }
        else
        {
            const std::size_t targetLine=direction<0?currentLine-1:currentLine+1;
            cursorPosition=getPositionAtColumn(targetLine,preferredVerticalColumn);
        }

        finishCursorMovement();
    }

    void moveCursorToLineBoundary(bool toEnd,bool selecting)
    {
        ensureVisualLines();
        if(visualLines.empty()) return;
        const std::size_t line=std::min(findCursorLine(),visualLines.size()-1);
        const std::size_t start=visualLines[line].first;
        const std::size_t end=visualLines[line].second;
        prepareCursorMovement(selecting);
        cursorPosition=std::min(toEnd?end:start,document.size());
        preferredVerticalColumn=-1;
        finishCursorMovement();
        updateScroll();
        cursorLastMoved=osGetTime();
    }

    void moveCursorToParagraphBoundary(bool toEnd,bool selecting)
    {
        prepareCursorMovement(selecting);
        const std::size_t start=getParagraphStart(cursorPosition),end=getParagraphEnd(cursorPosition);
        if(toEnd) cursorPosition=(cursorPosition>=end && end<document.size())?getParagraphEnd(end+1):end;
        else cursorPosition=(cursorPosition<=start && start>0)?getParagraphStart(start-1):start;
        preferredVerticalColumn=-1; finishCursorMovement();
    }

    void moveCursorToPageBoundary(bool forward,bool selecting)
    {
        ensureVisualLines(); if(visualLines.empty()) return;
        const std::size_t current=findCursorLine();
        const float pageHeight=std::max(1.0f,TEXT_BOTTOM-TEXT_Y);
        std::vector<std::size_t> pageStarts(1,0); float accumulated=0.0f;
        for(std::size_t i=0;i<visualLines.size();++i)
        {
            if(i>0 && accumulated+0.001f>=pageHeight*pageStarts.size()) pageStarts.push_back(i);
            accumulated+=getVisualLineHeight(i);
        }
        std::size_t page=0;
        for(std::size_t i=0;i<pageStarts.size();++i) if(pageStarts[i]<=current) page=i;
        std::size_t target=forward?std::min(page+1,pageStarts.size()-1):page;
        if(!forward && current==pageStarts[page] && page>0) --target;
        prepareCursorMovement(selecting); cursorPosition=visualLines[pageStarts[target]].first;
        preferredVerticalColumn=-1; finishCursorMovement();
    }

    void moveCursorWord(int dir,bool selecting)
    {
        prepareCursorMovement(selecting);

        if(dir<0)
        {
            while(cursorPosition>0)
            {
                const std::size_t p=previousUTF8(document,cursorPosition);

                if(!isWhitespace(document.substr(p,cursorPosition-p)))
                    break;

                cursorPosition=p;
            }

            while(cursorPosition>0)
            {
                const std::size_t p=previousUTF8(document,cursorPosition);

                if(isWhitespace(document.substr(p,cursorPosition-p)))
                    break;

                cursorPosition=p;
            }
        }
        else
        {
            while(cursorPosition<document.size())
            {
                const std::size_t p=nextUTF8(document,cursorPosition);

                if(!isWhitespace(document.substr(cursorPosition,p-cursorPosition)))
                    break;

                cursorPosition=p;
            }

            while(cursorPosition<document.size())
            {
                const std::size_t p=nextUTF8(document,cursorPosition);

                if(isWhitespace(document.substr(cursorPosition,p-cursorPosition)))
                    break;

                cursorPosition=p;
            }
        }

        preferredVerticalColumn=-1;

        finishCursorMovement();
    }

    std::string getCurrentWord(std::size_t& wordStart)
    {
        std::size_t a=cursorPosition,b=cursorPosition;

        while(a>0)
        {
            auto p=previousUTF8(document,a);

            if(isWhitespace(document.substr(p,a-p)))
                break;

            a=p;
        }

        while(b<document.size())
        {
            auto n=nextUTF8(document,b);

            if(isWhitespace(document.substr(b,n-b)))
                break;

            b=n;
        }

        wordStart=a;
        std::string w=document.substr(a,b-a);

        if(!pendingDeadKey.empty())
            w+=pendingDeadKey;

        return w;
    }

    void changeAlignment()
    {
        const int next=(getParagraphAlignment(cursorPosition)+1)%4;

        pushUndo();

        if(!hasSelection)
        {
            paragraphAlignments[getParagraphStart(cursorPosition)]=next;
        }
        else
        {
            const std::size_t a=getParagraphStart(selectionStart());
            const std::size_t b=getParagraphStart(selectionEnd());

            for(std::size_t p=a;p<=b;)
            {
                if(p==b && b>a && selectionEnd()==b)
                    break;

                paragraphAlignments[p]=next;

                const std::size_t end=getParagraphEnd(p);

                if(end>=document.size())
                    break;

                p=end+1;
            }
        }

        markModified();
    }

    void changeLineSpacing()
    {
        static const float values[]={1.0f,1.2f,1.5f,2.0f};

        const float current=getParagraphSpacing(cursorPosition);

        int index=0;

        for(int i=0;i<4;++i)
        {
            if(std::abs(values[i]-current)<0.001f)
                index=i;
        }

        const float next=values[(index+1)%4];

        pushUndo();

        if(!hasSelection)
        {
            paragraphLineSpacing[getParagraphStart(cursorPosition)]=next;
        }
        else
        {
            const std::size_t a=getParagraphStart(selectionStart());
            const std::size_t b=getParagraphStart(selectionEnd());

            for(std::size_t p=a;p<=b;)
            {
                if(p==b && b>a && selectionEnd()==b)
                    break;

                paragraphLineSpacing[p]=next;

                const std::size_t end=getParagraphEnd(p);

                if(end>=document.size())
                    break;

                p=end+1;
            }
        }

        buildVisualLines();
        updateScroll();
        markModified();
    }

    TextStyle getCharacterStyleAt(std::size_t position);
    void toggleStyle(bool TextStyle::*member,bool& enabled)
    {
        const bool italic=member==&TextStyle::italic;
        if(!hasSelection) { if(italic && typingFamily==FONT_SPECIAL) enabled=false; else enabled=!enabled; return; }
        const auto a=selectionStart(),b=selectionEnd();
        bool all=true,any=false;
        for(std::size_t p=a;p<b;p=nextUTF8(document,p))
        {
            if(isSeparator(document[p])) continue;
            const TextStyle st=getCharacterStyleAt(p);
            if(italic && st.family==FONT_SPECIAL) continue;
            any=true; if(!(st.*member)) all=false;
        }
        if(!any) return;
        pushUndo();
        for(std::size_t p=a;p<b;p=nextUTF8(document,p))
        {
            if(isSeparator(document[p])) continue;
            TextStyle st=getCharacterStyleAt(p);
            st.*member=!(italic && st.family==FONT_SPECIAL) && !all;
            characterStyles[p]=st;
        }
        enabled=!all && (!italic || typingFamily!=FONT_SPECIAL);
        buildVisualLines(); updateScroll(); markModified();
    }

    TextStyle getCharacterStyleAt(std::size_t position)
    {
        if(plainTextMode) return {false,false,false,plainViewSize,COLOR_CARBON,COLOR_BLANCO,plainViewFamily};
        auto it=characterStyles.find(position);
        if(it!=characterStyles.end())
            return it->second;

        return {boldEnabled,italicEnabled,underlineEnabled,
                typingFontSize,typingTextColor,typingBackgroundColor,typingFamily};
    }

    TextStyle getCursorStyle()
    {
        if(document.empty() && currentFilePath.empty() && !plainTextMode)
            return {boldEnabled,italicEnabled,underlineEnabled,typingFontSize,typingTextColor,typingBackgroundColor,typingFamily};
        if(plainTextMode) return {false,false,false,plainViewSize,COLOR_CARBON,COLOR_BLANCO,plainViewFamily};
        const std::size_t paragraph=getParagraphStart(cursorPosition);
        if(explicitParagraphStyle(paragraph)>=0 && getParagraphEnd(paragraph)==paragraph)
        {
            return {boldEnabled,italicEnabled,underlineEnabled,typingFontSize,typingTextColor,typingBackgroundColor,typingFamily};
        }
        auto it=characterStyles.find(cursorPosition);
        if(cursorPosition<document.size())
        {
            const std::size_t next=nextUTF8(document,cursorPosition);
            if(isWhitespace(document.substr(cursorPosition,next-cursorPosition)) && cursorPosition>0)
            {
                const std::size_t previous=previousUTF8(document,cursorPosition);
                it=characterStyles.find(previous);
                if(it!=characterStyles.end()) return it->second;
            }
        }
        if(it!=characterStyles.end()) return it->second;
        if(cursorPosition>0)
        {
            const std::size_t previous=previousUTF8(document,cursorPosition);
            it=characterStyles.find(previous);
            if(it!=characterStyles.end()) return it->second;
        }
        return getCharacterStyleAt(cursorPosition);
    }

    void syncTypingStyleToCursor()
    {
        if(plainTextMode)
        {
            boldEnabled=italicEnabled=underlineEnabled=false;
            typingFontSize=plainViewSize; typingFamily=plainViewFamily;
            typingTextColor=COLOR_CARBON; typingBackgroundColor=COLOR_BLANCO;
            return;
        }
        const std::size_t paragraph=getParagraphStart(cursorPosition);
        if(explicitParagraphStyle(paragraph)>=0 && getParagraphEnd(paragraph)==paragraph)
        {
            setTypingParagraphStyle(getParagraphTextStyle(paragraph));
            return;
        }
        const TextStyle style=getCursorStyle();
        boldEnabled=style.bold; italicEnabled=style.italic; underlineEnabled=style.underline;
        typingFontSize=style.size; typingTextColor=style.color; typingBackgroundColor=style.background;
        typingFamily=validFamily(style.family);
        if(typingFamily==FONT_SPECIAL) italicEnabled=false;
    }

    bool selectionHasMixedFontSizes(float& commonSize)
    {
        if(!hasSelection)
            return false;

        const std::size_t a=selectionStart();
        const std::size_t b=selectionEnd();
        bool foundSize=false;

        for(std::size_t p=a;p<b;p=nextUTF8(document,p))
        {
            if(isSeparator(document[p]))
                continue;

            const float size=getCharacterStyleAt(p).size;
            if(!foundSize)
            {
                commonSize=size;
                foundSize=true;
            }
            else if(std::fabs(size-commonSize)>0.01f)
                return true;
        }

        if(!foundSize)
            commonSize=getCursorStyle().size;

        return false;
    }

    void drawText(const char* s,float x,float y,float scale,u32 color,
                  float depth=0.80f)
    {
        C2D_Text t;

        C2D_TextParse(&t,textBuffer,s);
        C2D_TextOptimize(&t);

        C2D_DrawText(
            &t,C2D_WithColor,x,y,depth,scale,scale,color
        );
    }

    void drawCenteredText(const char* s,float centerX,float y,float scale,
                          u32 color,float depth=0.80f)
    {
        C2D_Text t;
        C2D_TextParse(&t,textBuffer,s);
        C2D_TextOptimize(&t);
        float width=0.0f;
        C2D_TextGetDimensions(&t,scale,scale,&width,nullptr);
        C2D_DrawText(&t,C2D_WithColor,centerX-width/2.0f,y,depth,
                     scale,scale,color);
    }

    void drawCenteredTextInRect(const char* s,float x,float y,float width,
                                float height,float scale,u32 color,
                                float depth=0.80f)
    {
        C2D_Text t;
        C2D_TextParse(&t,textBuffer,s);
        C2D_TextOptimize(&t);
        float textWidth=0.0f;
        C2D_TextGetDimensions(&t,scale,scale,&textWidth,nullptr);
        C2D_DrawText(&t,C2D_WithColor,
                     x+(width-textWidth)*0.5f,
                     centeredLabelY(y,height,scale),
                     depth,scale,scale,color);
    }

    void drawLeftCenteredTextInRect(const char* s,float x,float y,float,
                                    float height,float scale,u32 color,
                                    float leftInset=7.0f,float depth=0.80f)
    {
        C2D_Text t;
        C2D_TextParse(&t,textBuffer,s);
        C2D_TextOptimize(&t);
        float textHeight=0.0f;
        C2D_TextGetDimensions(&t,scale,scale,nullptr,&textHeight);
        C2D_DrawText(&t,C2D_WithColor,x+leftInset,
                     y+(height-textHeight)*0.5f,depth,
                     scale,scale,color);
    }

    void drawBoldText(const char* s,float x,float y,float scale,u32 color,
                      float depth=0.80f)
    {
        drawText(s,x,y,scale,color,depth);
        drawText(s,x+0.55f,y,scale,color,depth+0.001f);
    }

    void drawItalicText(const char* s,float x,float y,float scale,u32 color,
                        float depth=0.80f)
    {
        C2D_Text t;

        C2D_TextParse(&t,textBuffer,s);
        C2D_TextOptimize(&t);

        C3D_Mtx previousMatrix;

        C2D_ViewSave(&previousMatrix);

        C2D_ViewTranslate(x,y);
        C2D_ViewShear(-0.22f,0.0f);
        C2D_ViewTranslate(-x,-y);

        C2D_DrawText(
            &t,C2D_WithColor,x,y,depth,scale,scale,color
        );

        C2D_Flush();
        C2D_ViewRestore(&previousMatrix);
    }

    float measureTextWidthAtScale(const std::string& s,float scale)
    {
        if(s.empty()) return 0.0f;

        C2D_Text t;

        C2D_TextParse(&t,textBuffer,s.c_str());
        C2D_TextOptimize(&t);

        float w=0.0f;

        C2D_TextGetDimensions(&t,scale,scale,&w,nullptr);

        return w;
    }

    float measureTextHeightAtScale(const std::string& s,float scale)
    {
        if(s.empty()) return 0.0f;

        C2D_Text sample;
        C2D_TextParse(&sample,textBuffer,s.c_str());
        C2D_TextOptimize(&sample);
        float height=0.0f;
        C2D_TextGetDimensions(&sample,scale,scale,nullptr,&height);
        return height;
    }

    void measureDocumentGlyph(const TextStyle& st,const std::string& glyph,float scale,float* width,float* height)
    {
        const std::string ch=glyph=="\t"?" ":glyph;
        C2D_TextBufClear(fontMeasureBuffer);
        C2D_Text text;
        C2D_TextFontParse(&text,fontForGlyph(st,ch),fontMeasureBuffer,ch.c_str());
        C2D_TextGetDimensions(&text,scale,scale,width,height);
        if(width && glyph=="\t") *width*=4.0f;
    }

    float documentGlyphHeight(const TextStyle& st,const std::string& glyph,float scale)
    {
        const bool custom=fontForGlyph(st,glyph)!=nullptr;
        const int key=static_cast<int>(std::round(scale*1000.0f))*32+(custom?validFamily(st.family)*4+fontFace(st):0);
        static std::map<int,float> cache;
        const auto it=cache.find(key); if(it!=cache.end()) return it->second;
        float h=0.0f; TextStyle sample=st; if(!custom) sample.family=FONT_NATIVE;
        measureDocumentGlyph(sample,"M",scale,nullptr,&h);
        if(cache.size()>512) cache.clear();
        cache[key]=h; return h;
    }

    GlyphMetrics documentGlyphMetrics(const TextStyle& st,const std::string& glyph,float scale)
    {
        const float h=documentGlyphHeight(st,glyph,scale);
        C2D_Font font=fontForGlyph(st,glyph);
        const auto* info=C2D_FontGetInfo(font);
        if(info && info->tglp && info->tglp->cellHeight)
        {
            const float factor=30.0f*scale/info->tglp->cellHeight;
            const float ascent=factor*info->tglp->baselinePos;
            return {ascent,std::max(0.0f,std::max(h,factor*info->tglp->cellHeight)-ascent)};
        }
        return {h*0.80f,h*0.20f};
    }

    void drawDocumentGlyph(const TextStyle& st,const std::string& glyph,float x,float baseline,float scale,float depth=0.80f)
    {
        C2D_Font font=fontForGlyph(st,glyph);
        if(font)
        {
            C2D_Text text;
            C2D_TextFontParse(&text,font,textBuffer,glyph.c_str());
            C2D_TextOptimize(&text);
            C2D_DrawText(&text,C2D_WithColor|C2D_AtBaseline,x,baseline,depth,scale,scale,st.color);
            if(st.family==FONT_SPECIAL && st.bold)
                C2D_DrawText(&text,C2D_WithColor|C2D_AtBaseline,x+0.45f,baseline,depth+0.001f,scale,scale,st.color);
        }
        else
        {
            const float y=baseline-documentGlyphMetrics(st,glyph,scale).ascent;
            const bool italic=st.italic && st.family!=FONT_SPECIAL;
            if(italic) drawItalicText(glyph.c_str(),x,y,scale,st.color,depth);
            else drawText(glyph.c_str(),x,y,scale,st.color,depth);
            if(st.bold)
            {
                if(italic) drawItalicText(glyph.c_str(),x+0.45f,y,scale,st.color,depth+0.001f);
                else drawText(glyph.c_str(),x+0.45f,y,scale,st.color,depth+0.001f);
            }
        }
    }

    GlyphMetrics characterGlyphMetrics(std::size_t position)
    {
        if(position>=document.size() || isSeparator(document[position])) return {0,0};
        const TextStyle st=getCharacterStyleAt(position);
        return documentGlyphMetrics(st,document.substr(position,nextUTF8(document,position)-position),
                    TEXT_SCALE*(std::max(MIN_FONT_SIZE,std::min(MAX_FONT_SIZE,st.size))/12.0f));
    }

    // Share the existing width cache with callers that already resolved a glyph.
    float cachedGlyphWidth(const TextStyle& st,const std::string& ch)
    {
        const float size=std::max(MIN_FONT_SIZE,std::min(MAX_FONT_SIZE,st.size));
        const int k=static_cast<int>(std::round(size*10.0f))*32+validFamily(st.family)*4+fontFace(st);
        static std::map<std::pair<std::string,int>,float> cache;
        const auto key=std::make_pair(ch,k); const auto it=cache.find(key);
        if(it!=cache.end()) return it->second;
        float w=0.0f; measureDocumentGlyph(st,ch,TEXT_SCALE*(size/12.0f),&w,nullptr);
        if(cache.size()>8192) cache.clear();
        cache[key]=w; return w;
    }

    float getCharacterWidthAt(std::size_t position)
    {
        if(position>=document.size()) return 0.0f;
        const auto ch=document.substr(position,nextUTF8(document,position)-position);
        const TextStyle st=getCharacterStyleAt(position);
        return cachedGlyphWidth(st,ch);
    }

    float measureStyledRangeWidth(std::size_t start,std::size_t end)
    {
        float width=0.0f;
        end=std::min(end,document.size());
        for(std::size_t p=start;p<end;)
        {
            const std::size_t next=nextUTF8(document,p);
            if(!isSeparator(document[p])) width+=getCharacterWidthAt(p);
            p=next;
        }
        return width;
    }

    void drawPage()
    {
        C2D_DrawRectSolid(
            PAGE_X,PAGE_Y,0.5f,PAGE_WIDTH,PAGE_HEIGHT,theme().paper
        );

        C2D_DrawRectSolid(
            PAGE_X,PAGE_Y,0.6f,PAGE_WIDTH,1,theme().border
        );

        C2D_DrawRectSolid(
            PAGE_X,PAGE_Y+PAGE_HEIGHT-1,0.6f,PAGE_WIDTH,1,theme().border
        );

        C2D_DrawRectSolid(
            PAGE_X,PAGE_Y,0.6f,1,PAGE_HEIGHT,theme().border
        );

        C2D_DrawRectSolid(
            PAGE_X+PAGE_WIDTH-1,PAGE_Y,0.6f,1,PAGE_HEIGHT,theme().border
        );
    }

    void drawTabMark(float x,float y,float width)
    {
        const float cy=y+6.0f;
        const float end=x+std::min(width-2.0f,14.0f);

        if(end<=x+2.0f) return;

        C2D_DrawRectSolid(
            x,cy,0.30f,end-x,1.1f,theme().hint
        );

        C2D_DrawRectSolid(
            end-3.0f,cy-2.0f,0.30f,1.1f,5.0f,theme().hint
        );

        C2D_DrawRectSolid(
            end-3.0f,cy-2.0f,0.30f,3.0f,1.1f,theme().hint
        );

        C2D_DrawRectSolid(
            end-3.0f,cy+2.0f,0.30f,3.0f,1.1f,theme().hint
        );
    }

    void drawHighlightSpan(float left,float right,float y,float height,u32 color,float depth)
    {
        const float x0=std::round(left),x1=std::round(right);
        const float y0=std::round(y),y1=std::round(y+height);
        if(x1>x0 && y1>y0) C2D_DrawRectSolid(x0,y0,depth,x1-x0,y1-y0,color);
    }

    // Resolve the actual painted background, without changing document colors.
    u32 displayedGlyphBackground(std::size_t p,const TextStyle& style,bool clean=false)
    {
        if(!clean && hasSelection && p>=selectionStart() && p<selectionEnd())
        {
            if(searchReplaceOpen && searchMatchStart!=std::string::npos) return C2D_Color32(255,232,65,255);
            const u32 c=style.color;
            const unsigned luminance=(299u*(c&255)+587u*((c>>8)&255)+114u*((c>>16)&255))/1000u;
            return luminance>150u?C2D_Color32(22,82,112,255):COLOR_SELECCION;
        }
        return style.background==COLOR_BLANCO && darkVisual()?theme().paper:style.background;
    }
    u32 cursorInkForBackground(u32 background)
    {
        // Keep Laura's original green when it remains distinguishable (non-text contrast).
        if(contrastRatio(theme().hint,background)>=3.0f) return theme().hint;
        return contrastRatio(COLOR_BLANCO,background)>=contrastRatio(COLOR_CARBON,background)?COLOR_BLANCO:COLOR_CARBON;
    }
    void drawInsertionCursor(float x,float y,float height,u32 background)
    {
        if(cursorVisibleThisFrame && height>0)
            C2D_DrawRectSolid(std::round(x),y,0.97f,1.5f,height,cursorInkForBackground(background));
    }

    void drawStyledLine(std::size_t start,std::size_t end,float x,float y,
                        float extraSpace,float lineHeight,const GlyphMetrics& metrics,bool clean=false)
    {
        const float baselineY=y+metrics.ascent;
        const float underlineY=std::round(baselineY+1.0f);
        const float thickness=std::max(1.0f,std::round(metrics.ascent*0.055f));
        // Resolve visible colors once per glyph, reusing the contrast result
        // for adjacent glyphs with the same stored ink and visible background.
        // Never write these display-only colors back to characterStyles.
        struct GlyphRun { std::size_t p; float left,right; TextStyle style; u32 background; };
        std::vector<GlyphRun> glyphs;
        const bool dark=darkVisual();
        float left=x;
        u32 previousInk=0,previousBackground=0,previousVisibleInk=0;
        bool cached=false;
        for(std::size_t p=start;p<end;p=nextUTF8(document,p))
        {
            const auto ch=document.substr(p,nextUTF8(document,p)-p);
            TextStyle visual=getCharacterStyleAt(p);
            const float right=left+cachedGlyphWidth(visual,ch)+(ch==" "?extraSpace:0.0f);
            const u32 background=displayedGlyphBackground(p,visual,clean);
            if(dark)
            {
                if(!cached || previousInk!=visual.color || previousBackground!=background)
                {
                    previousInk=visual.color;
                    previousBackground=background;
                    previousVisibleInk=visibleDocumentInk(visual.color,background);
                    cached=true;
                }
                visual.color=previousVisibleInk;
            }
            glyphs.push_back({p,left,right,visual,background});
            left=right;
        }
        // Adjacent equal colors share integer pixel edges, including justified spaces.
        for(std::size_t i=0;i<glyphs.size();)
        {
            const u32 color=glyphs[i].background;
            std::size_t j=i+1;
            while(j<glyphs.size() && glyphs[j].background==color) ++j;
            if(color!=(dark?theme().paper:COLOR_BLANCO))
                drawHighlightSpan(glyphs[i].left,glyphs[j-1].right,y,lineHeight,color,0.72f);
            i=j;
        }
        for(const auto& g:glyphs)
        {
            const auto ch=document.substr(g.p,nextUTF8(document,g.p)-g.p);
            if(ch=="\t")
            {
                if(!clean && showParagraphMarks) drawTabMark(g.left,y,g.right-g.left);
                continue;
            }
            const float scale=TEXT_SCALE*(std::max(MIN_FONT_SIZE,std::min(MAX_FONT_SIZE,g.style.size))/12.0f);
            drawDocumentGlyph(g.style,ch,g.left,baselineY,scale);
        }
        // Continuous underlines have a single position and thickness per visual line.
        for(std::size_t i=0;i<glyphs.size();)
        {
            if(!glyphs[i].style.underline) { ++i; continue; }
            const u32 color=glyphs[i].style.color;
            std::size_t j=i+1;
            while(j<glyphs.size() && glyphs[j].style.underline && glyphs[j].style.color==color) ++j;
            drawHighlightSpan(glyphs[i].left,glyphs[j-1].right,underlineY,thickness,color,0.85f);
            i=j;
        }
    }

    void drawParagraphMark(char separator,float x,float y,float lineHeight,float baseline)
    {
        if(separator=='\n')
        {
            constexpr float scale=0.56f;
            C2D_Text mark;
            C2D_TextParse(&mark,textBuffer,"¶");
            C2D_TextOptimize(&mark);
            C2D_DrawText(&mark,C2D_WithColor|C2D_AtBaseline,x,baseline,0.88f,scale,scale,theme().hint);
        }
        else if(separator=='\v')
        {
            const u32 color=theme().hint;
            const float top=y+std::max(0.0f,(lineHeight-9.0f)*0.5f);
            C2D_DrawLine(x+8.0f,top+1.0f,color,x+8.0f,top+6.0f,color,1.2f,0.88f);
            C2D_DrawLine(x+8.0f,top+6.0f,color,x+1.5f,top+6.0f,color,1.2f,0.88f);
            C2D_DrawLine(x+1.5f,top+6.0f,color,x+4.5f,top+3.0f,color,1.2f,0.88f);
            C2D_DrawLine(x+1.5f,top+6.0f,color,x+4.5f,top+9.0f,color,1.2f,0.88f);
        }
        else if(separator=='\f')
        {
            C2D_DrawRectSolid(x,y+1.0f,0.88f,27.0f,13.0f,theme().hint);
            drawCenteredText("PAGE",x+13.5f,y+1.0f,0.30f,COLOR_BLANCO,0.89f);
        }
    }

    float getAlignedLineX(std::size_t a,float lineWidth)
    {
        const float baseX=TEXT_X+getParagraphIndent(a)*INDENT_WIDTH;
        const float markerWidth=getNumberedListMarkerWidth(a);
        const float contentX=baseX+markerWidth;
        const float contentWidth=std::max(40.0f,TEXT_WIDTH-markerWidth);
        const int alignment=getParagraphAlignment(a);
        if(alignment==1) return contentX+std::max(0.0f,contentWidth-lineWidth);
        if(alignment==2) return contentX+std::max(0.0f,(contentWidth-lineWidth)*0.5f);
        return contentX;
    }

    float getJustificationExtra(std::size_t a,std::size_t b,float lineWidth)
    {
        if(getParagraphAlignment(a)!=3)
            return 0.0f;

        const bool isLastLine=(b>=document.size() || isSeparator(document[b]));

        if(isLastLine)
            return 0.0f;

        std::size_t spaces=0;

        for(std::size_t p=a;p<b;)
        {
            const std::size_t q=nextUTF8(document,p);

            if(document.substr(p,q-p)==" ")
                ++spaces;

            p=q;
        }

        const float availableWidth=std::max(40.0f,TEXT_WIDTH-getNumberedListMarkerWidth(a));
        if(!spaces || lineWidth>=availableWidth) return 0.0f;
        return (availableWidth-lineWidth)/spaces;
    }

    float getCursorX(std::size_t line)
    {
        const std::size_t a=visualLines[line].first;
        const std::size_t b=visualLines[line].second;

        const float width=cachedLineWidth(line);
        float x=getAlignedLineX(a,width);
        x+=measureStyledRangeWidth(a,std::min(cursorPosition,b));

        if(getParagraphAlignment(a)==3)
        {
            const float extra=getJustificationExtra(a,b,width);

            if(extra>0.0f)
            {
                std::size_t spaces=0;

                for(std::size_t p=a;p<cursorPosition;)
                {
                    const std::size_t q=nextUTF8(document,p);

                    if(document.substr(p,q-p)==" ")
                        ++spaces;

                    p=q;
                }

                x+=spaces*extra;
            }
        }

        return x;
    }

    void drawDocument(bool clean=false)
    {
        float y=TEXT_Y;
        const std::size_t cursorLine=clean?visualLines.size():findCursorLine();
        bool cursorLineVisible=false;
        float cursorLineY=TEXT_Y;
        GlyphMetrics cursorLineMetrics{0,0};
        for(std::size_t li=firstVisibleLine;li<visualLines.size();++li)
        {
            const std::size_t a=visualLines[li].first;
            const std::size_t b=visualLines[li].second;
            GlyphMetrics lineMetrics{0,0};
            const float lineHeight=getVisualLineHeight(li,&lineMetrics);
            if(y>=TEXT_BOTTOM || (li>firstVisibleLine && y+lineHeight>TEXT_BOTTOM))
                break;

            // Keep only this frame's cursor-line geometry; no persistent cache.
            if(li==cursorLine)
            {
                cursorLineVisible=true;
                cursorLineY=y;
                cursorLineMetrics=lineMetrics;
            }

            const float lineWidth=cachedLineWidth(li);
            const float x=getAlignedLineX(a,lineWidth);
            const float extraSpace=getJustificationExtra(a,b,lineWidth);

            const std::size_t paragraphStart=getParagraphStart(a);
            if(a==paragraphStart && getParagraphListId(paragraphStart)>0)
            {
                const std::string marker=getNumberedListMarker(paragraphStart);
                const float markerX=TEXT_X+getParagraphIndent(paragraphStart)*INDENT_WIDTH;
                constexpr float scale=0.48f;
                C2D_Text text;
                C2D_TextParse(&text,textBuffer,marker.c_str());
                C2D_TextOptimize(&text);
                float markerWidth=0;
                C2D_TextGetDimensions(&text,scale,scale,&markerWidth,nullptr);
                C2D_DrawText(&text,C2D_WithColor|C2D_AtBaseline,
                    markerX+getNumberedListMarkerWidth(a)-6.0f-markerWidth,
                    y+lineMetrics.ascent,0.80f,scale,scale,theme().ink);
            }
            drawStyledLine(a,b,x,y,extraSpace,lineHeight,lineMetrics,clean);

            if(!clean && showParagraphMarks && b<document.size() &&
               (document[b]=='\n' || document[b]=='\v' || document[b]=='\f'))
                drawParagraphMark(document[b],x+lineWidth+2.0f,y,lineHeight,y+lineMetrics.ascent);
            y+=lineHeight;
        }

        if(cursorLineVisible)
        {
            const std::size_t line=cursorLine;
            const float x=getCursorX(line);

            const TextStyle cursorStyle=getCursorStyle();
            const float cursorSize=std::max(MIN_FONT_SIZE,
                std::min(MAX_FONT_SIZE,cursorStyle.size));
            const float cursorScale=TEXT_SCALE*(cursorSize/12.0f);
            const auto cursorMetrics=documentGlyphMetrics(cursorStyle,"M",cursorScale);
            const float cursorHeight=std::max(10.0f,cursorMetrics.ascent+cursorMetrics.descent);
            const float baselineY=cursorLineY+std::max(cursorLineMetrics.ascent,cursorMetrics.ascent);
            const float cursorY=baselineY-cursorMetrics.ascent;
            u32 background=cursorPosition<visualLines[line].second
                ?displayedGlyphBackground(cursorPosition,getCharacterStyleAt(cursorPosition)):theme().paper;
            if(background==COLOR_BLANCO) background=theme().paper;
            if(cursorY>=TEXT_Y && cursorY<TEXT_BOTTOM)
                drawInsertionCursor(x,cursorY,std::min(cursorHeight,TEXT_BOTTOM-cursorY),background);
        }
    }

    KeyRect getKeyRect(int r,int c)
    {
        return {
            KEY_START_X+c*KEY_WIDTH,
            KEY_START_Y+r*KEY_ROW_STEP,
            KEY_WIDTH,
            KEY_HEIGHT
        };
    }

    void drawKey(const KeyRect&r,const char*label,bool active=false,
                 float scale=0.48f,u32 faceColor=COLOR_TECLA,
                 u32 labelColor=COLOR_CARBON,bool monochrome=false)
    {
        C2D_DrawRectSolid(
            r.x,r.y,0.5f,r.width,r.height,monochrome?themed(C2D_Color32(105,105,105,255),theme().keyEdge):theme().keyEdge
        );

        C2D_DrawRectSolid(
            r.x+1.0f,r.y+1.0f,0.6f,
            r.width-2.0f,r.height-2.0f,
            monochrome?(active?themed(C2D_Color32(145,145,145,255),C2D_Color32(100,100,100,255)):themed(C2D_Color32(246,246,246,255),theme().key)):(active?COLOR_TECLA_ACTIVA:faceColor==COLOR_MODIFIER_FACE?theme().modifier:faceColor==COLOR_TECLA?theme().key:faceColor)
        );

        C2D_DrawRectSolid(
            r.x+1.0f,r.y+1.0f,0.7f,
            r.width-2.0f,1.0f,(monochrome?themed(COLOR_BLANCO,theme().keyLight):theme().keyLight)
        );

        C2D_DrawRectSolid(
            r.x+1.0f,r.y+1.0f,0.7f,
            1.0f,r.height-2.0f,(monochrome?themed(COLOR_BLANCO,theme().keyLight):theme().keyLight)
        );

        C2D_DrawRectSolid(
            r.x+1.0f,r.y+r.height-2.0f,0.75f,
            r.width-2.0f,1.0f,(monochrome?themed(C2D_Color32(185,185,185,255),theme().keyShade):theme().keyShade)
        );

        C2D_DrawRectSolid(
            r.x+r.width-2.0f,r.y+1.0f,0.75f,
            1.0f,r.height-2.0f,(monochrome?themed(C2D_Color32(220,220,220,255),theme().keySide):theme().keySide)
        );

        if(label && label[0])
        {
            C2D_Text t;

            C2D_TextParse(&t,textBuffer,label);
            C2D_TextOptimize(&t);

            float w=0,h=0;

            C2D_TextGetDimensions(&t,scale,scale,&w,&h);

            // Mantener las etiquetas delante de las caras y bordes.
            C2D_DrawText(
                &t,C2D_WithColor,
                r.x+(r.width-w)/2,r.y+(r.height-h)/2,
                0.80f,scale,scale,active && !monochrome?COLOR_BLANCO:labelColor==COLOR_CARBON?theme().ink:labelColor
            );
        }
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

    void drawAlignmentIcon(float x,float y)
    {
        const float widths[4][3]={
            {21,16,20},
            {13,20,16},
            {17,21,15},
            {21,21,21}
        };

        const int alignment=getParagraphAlignment(cursorPosition);

        for(int i=0;i<3;++i)
        {
            const float w=widths[alignment][i];

            const float px=alignment==0?x:
                           alignment==1?x+21-w:
                           alignment==2?x+(21-w)*0.5f:x;

            C2D_DrawRectSolid(
                px,y+i*4.0f,0.8f,w,1.5f,theme().ink
            );
        }
    }


    const u32 FORMAT_COLORS[]={
        C2D_Color32(255,255,255,255), C2D_Color32(205,235,245,255),
        C2D_Color32(105,190,220,255), C2D_Color32(65,145,205,255),
        C2D_Color32(80,165,125,255), C2D_Color32(155,195,85,255),
        C2D_Color32(235,215,75,255), C2D_Color32(235,155,65,255),
        C2D_Color32(210,90,75,255), C2D_Color32(170,75,125,255),
        C2D_Color32(105,85,125,255), C2D_Color32(30,30,30,255)
    };

    void drawFullScreenPanel()
    {
        C2D_DrawRectSolid(0.0f,0.0f,0.20f,320.0f,240.0f,theme().paper);
    }

    void drawCloseButton(float x,float y,float depth=0.90f,float size=22.0f)
    {
        const float center=x+size*0.5f;
        const float radius=size*0.5f;
        C2D_DrawCircleSolid(center,y+radius,depth-0.02f,radius,C2D_Color32(112,35,35,255));
        C2D_DrawCircleSolid(center,y+radius,depth-0.01f,radius-1.0f,C2D_Color32(205,76,72,255));
        C2D_DrawCircleSolid(center,y+radius-0.5f,depth,radius-2.0f,C2D_Color32(225,91,84,255));
        const float iconDepth=std::min(0.998f,depth+0.01f);
        const float cy=y+radius-0.5f,d=size*0.19f;
        C2D_DrawLine(center-d,cy-d,COLOR_BLANCO,center+d,cy+d,COLOR_BLANCO,size*0.12f,iconDepth);
        C2D_DrawLine(center+d,cy-d,COLOR_BLANCO,center-d,cy+d,COLOR_BLANCO,size*0.12f,iconDepth);
    }

    void drawInterfaceBold(const char* label,float x,float y,float w,float h,float scale,u32 color,float depth,bool centered,const char* second=nullptr)
    {
        if(!label || !label[0]) return;
        TextStyle style; style.family=FONT_LIBERATION; style.bold=true;
        C2D_Font font=getDocumentFont(style);
        const char* lines[]={label,second};
        C2D_Text texts[2]{};
        float widths[2]={},widest=0;
        const int count=second && second[0]?2:1;
        for(int i=0;i<count;++i)
        {
            C2D_TextFontParse(&texts[i],font,textBuffer,lines[i]);
            C2D_TextOptimize(&texts[i]);
            C2D_TextGetDimensions(&texts[i],scale,scale,&widths[i],nullptr);
            widest=std::max(widest,widths[i]);
        }
        const float fit=std::min({1.0f,w/std::max(1.0f,widest),h/(30.0f*scale*count)});
        scale*=fit;
        const float lineHeight=30.0f*scale;
        const float top=y+(h-lineHeight*count)*0.5f;
        for(int i=0;i<count;++i)
        {
            const float tx=centered?x+(w-widths[i]*fit)*0.5f:x;
            const float ty=top+i*lineHeight;
            C2D_DrawText(&texts[i],C2D_WithColor,tx,ty,depth,scale,scale,color);
            if(!font) C2D_DrawText(&texts[i],C2D_WithColor,tx+0.45f,ty,std::min(0.99999f,depth+0.00001f),scale,scale,color);
        }
    }
    void drawRaisedButton(float x,float y,float width,float height,u32 faceColor,float depth)
    {
        const u32 edge=themed(C2D_Color32(58,68,58,255),C2D_Color32(23,25,22,255));
        const u32 lower=themed(C2D_Color32(75,83,72,255),C2D_Color32(38,40,36,255));
        // Integrated bevel.
        const float layer=depth>0.99f?0.00003f:0.01f;
        C2D_DrawRectSolid(x,y,depth-2.0f*layer,width,height,edge);
        C2D_DrawRectSolid(x+1.0f,y+1.0f,depth-layer,width-2.0f,height-2.0f,faceColor);
        C2D_DrawRectSolid(x+2.0f,y+2.0f,depth,width-4.0f,1.5f,
                          C2D_Color32(255,255,255,darkVisual()?45:125));
        C2D_DrawRectSolid(x+1.0f,y+3.0f,depth,width-2.0f,1.0f,
                          C2D_Color32(255,255,255,darkVisual()?20:65));
        C2D_DrawRectSolid(x+1.0f,y+height-2.0f,depth,width-2.0f,1.0f,lower);
        C2D_DrawRectSolid(x+width-2.0f,y+2.0f,depth,1.0f,height-4.0f,lower);
    }

    u32 actionFocusFace()
    {
        const float pulse=0.5f+0.5f*std::sin(static_cast<float>(osGetTime()%1200)*6.2831853f/1200.0f);
        if(darkVisual()) return blendRgb(C2D_Color32(49,65,32,255),C2D_Color32(73,91,46,255),pulse);
        return blendRgb(C2D_Color32(182,202,147,255),C2D_Color32(218,231,194,255),pulse);
    }

    // First-run language button: its flag and label are drawn separately.
    void drawActionButton(float x,float y,float w,float h,bool focused)
    {
        constexpr float depth=0.74f;
        const u32 face=focused?actionFocusFace():theme().key;
        drawRaisedButton(x,y,w,h,face,depth);
        if(focused)
        {
            const u32 border=theme().focusBorder;
            const float z=std::min(0.9998f,depth+0.0098f);
            C2D_DrawRectSolid(x-1,y-1,z,w+2,1.5f,border);
            C2D_DrawRectSolid(x-1,y+h-0.5f,z,w+2,1.5f,border);
            C2D_DrawRectSolid(x-1,y+0.5f,z,1.5f,h-1,border);
            C2D_DrawRectSolid(x+w-0.5f,y+0.5f,z,1.5f,h-1,border);
        }
    }

    std::string foldSearchText(const std::string& value)
    {
        std::string folded=value;
        for(std::size_t i=0;i<folded.size();)
        {
            const unsigned char lead=static_cast<unsigned char>(folded[i]);
            if(lead<0x80) { folded[i]=static_cast<char>(std::tolower(lead)); ++i; }
            else if((lead&0xE0)==0xC0 && i+1<folded.size())
            {
                const unsigned char trail=static_cast<unsigned char>(folded[i+1]);
                std::uint32_t cp=((lead&0x1F)<<6)|(trail&0x3F);
                if((cp>=0x00C0 && cp<=0x00D6) || (cp>=0x00D8 && cp<=0x00DE)) cp+=0x20;
                folded[i]=static_cast<char>(0xC0|(cp>>6)); folded[i+1]=static_cast<char>(0x80|(cp&0x3F)); i+=2;
            }
            else if((lead&0xF0)==0xE0) i=std::min(folded.size(),i+3);
            else if((lead&0xF8)==0xF0) i=std::min(folded.size(),i+4);
            else ++i;
        }
        return folded;
    }

    bool searchWordCharacter(std::size_t p)
    {
        if(p>=document.size()) return false;
        const u32 cp=glyphCodepoint(document.substr(p,nextUTF8(document,p)-p));
        if(cp<128) return std::isalnum(static_cast<unsigned char>(cp)) || cp=='_';
        return (cp>=0xC0 && cp<=0x2AF && cp!=0xD7 && cp!=0xF7) ||
               (cp>=0x300 && cp<=0x1FFF) || (cp>=0x2C00 && cp<=0xD7FF);
    }
    void refreshSearchMatches()
    {
        searchMatches.clear();
        if(searchText.empty()) return;
        const std::string haystack=searchCaseSensitive?document:foldSearchText(document);
        const std::string needle=searchCaseSensitive?searchText:foldSearchText(searchText);
        for(std::size_t p=0;p<haystack.size();)
        {
            const auto at=haystack.find(needle,p);
            if(at==std::string::npos) break;
            const auto end=at+needle.size();
            const bool boundary=!searchWholeWord ||
                ((at==0 || !searchWordCharacter(previousUTF8(document,at))) && !searchWordCharacter(end));
            if(boundary) { searchMatches.push_back(at); p=end; }
            else p=nextUTF8(document,at);
        }
    }
    bool selectSearchMatch(std::size_t at)
    {
        searchMatchStart=at; searchCursor=at+searchText.size();
        cursorPosition=at; selectionAnchor=searchCursor;
        hasSelection=true; selectionMode=false; preferredVerticalColumn=-1;
        ensureVisualLines(); finishCursorMovement(); searchReplacementCount=-1; return true;
    }
    bool findNextSearchMatch()
    {
        if(searchMatches.empty()) { searchMatchStart=std::string::npos; return false; }
        auto it=std::lower_bound(searchMatches.begin(),searchMatches.end(),searchCursor);
        return selectSearchMatch(it==searchMatches.end()?searchMatches.front():*it);
    }
    bool findPreviousSearchMatch()
    {
        if(searchMatches.empty()) { searchMatchStart=std::string::npos; return false; }
        const auto from=searchMatchStart==std::string::npos?searchCursor:searchMatchStart;
        auto it=std::lower_bound(searchMatches.begin(),searchMatches.end(),from);
        return selectSearchMatch(it==searchMatches.begin()?searchMatches.back():*(it-1));
    }
    void resetSearchResults()
    {
        clearSelection(); searchCursor=cursorPosition; searchMatchStart=std::string::npos;
        searchReplacementCount=-1; refreshSearchMatches();
    }
    void applySearchReplacement(std::size_t at)
    {
        const auto style=getCharacterStyleAt(at);
        cursorPosition=at+searchText.size(); selectionAnchor=at; hasSelection=true; selectionMode=false;
        deleteSelection();
        boldEnabled=style.bold; italicEnabled=style.italic; underlineEnabled=style.underline;
        typingFontSize=style.size; typingFamily=style.family; typingTextColor=style.color; typingBackgroundColor=style.background;
        insertDocumentText(at,replaceText);
    }
    bool replaceCurrentSearchMatch()
    {
        if(!std::binary_search(searchMatches.begin(),searchMatches.end(),searchMatchStart) && !findNextSearchMatch())
        { searchReplacementCount=0; return false; }
        const auto at=searchMatchStart;
        pushUndo(); applySearchReplacement(at);
        cursorPosition=at+replaceText.size(); clearSelection(); searchCursor=cursorPosition; searchMatchStart=std::string::npos;
        buildVisualLines(); updateScroll(); markModified(); refreshSearchMatches();
        searchReplacementCount=1; return true;
    }
    int replaceAllSearchMatches()
    {
        const int count=static_cast<int>(searchMatches.size());
        if(count)
        {
            pushUndo();
            // Reverse order preserves original offsets and never searches inserted text.
            for(auto it=searchMatches.rbegin();it!=searchMatches.rend();++it)
            {
                applySearchReplacement(*it);
            }
            cursorPosition=searchMatches.front()+replaceText.size();
            clearSelection(); buildVisualLines(); updateScroll(); markModified();
        }
        searchCursor=cursorPosition; searchMatchStart=std::string::npos;
        refreshSearchMatches(); searchReplacementCount=count; return count;
    }

    void drawStartRoundedFace(float x,float y,float w,float h,float radius,u32 top,u32 bottom,float z);
    void drawStartTile(const KeyRect& r,bool selected);
    void drawStartCloseBar(bool back=false);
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
    // Shared field focus for every editor-owned text entry panel.
    void drawFocusableTextField(float x,float y,float w,float h,bool focused)
    {
        const u32 edge=focused?theme().focusBorder:theme().infoBorder;
        const u32 fill=focused?blendRgb(theme().field,actionFocusFace(),0.45f):theme().field;
        const float inset=focused?2.0f:1.0f;
        drawStartRoundedFace(x,y,w,h,5,edge,edge,0.70f);
        drawStartRoundedFace(x+inset,y+inset,w-2*inset,h-2*inset,5-inset,fill,fill,0.74f);
    }
    void drawSearchPanel(bool results)
    {
        C2D_DrawRectSolid(0,0,0.20f,320,240,theme().paper);
        const int field=results?1:0;
        const float fieldY=results?53.0f:37.0f;
        const std::string& value=results?replaceText:searchText;
        drawInterfaceBold(results?(mainMenuEnglish?"Replace with":"Reemplazar por"):(mainMenuEnglish?"Find":"Buscar"),8,results?27.0f:8.0f,304,25,0.72f,theme().ink,0.92f,false);
        drawFocusableTextField(7,fieldY,306,36,searchFocus==field);
        const char* label=value.empty()?(mainMenuEnglish?"Tap to type":"Toca para escribir"):value.c_str();
        const float fieldScale=0.76f*std::min(1.0f,288.0f/std::max(1.0f,measureTextWidthAtScale(label,0.76f)));
        drawLeftCenteredTextInRect(label,7,fieldY,306,36,fieldScale,value.empty()?theme().hint:theme().ink,8.0f,0.92f);
        if(!results)
        {
            for(int i=0;i<2;++i)
            {
                const float y=84+i*57;
                drawStartTile({7,y,187,53},searchFocus==6+i);
                const bool active=i==0?searchCaseSensitive:searchWholeWord;
                C2D_DrawRectSolid(14,y+17,0.89f,19,19,theme().focusBorder);
                C2D_DrawRectSolid(15,y+18,0.90f,17,17,active?COLOR_LAURA:theme().field);
                if(active)
                {
                    C2D_DrawLine(17,y+27,COLOR_BLANCO,22,y+32,COLOR_BLANCO,2,0.93f);
                    C2D_DrawLine(22,y+32,COLOR_BLANCO,30,y+20,COLOR_BLANCO,2,0.93f);
                }
                drawInterfaceBold(i==0?(mainMenuEnglish?"Match case":"Mayús / minús"):(mainMenuEnglish?"Whole word":"Palabra completa"),39,y+2,151,49,0.70f,theme().ink,0.92f,false);
            }
            drawStartTile({201,84,112,110},searchFocus==8);
            drawSearchActionIcon(8,244,105,themed(COLOR_LAURA,theme().hint));
            drawInterfaceBold(mainMenuEnglish?"SEARCH":"BUSCAR",205,138,104,43,0.79f,theme().ink,0.92f,true);
        }
        else
        {
            const char* labels[]={mainMenuEnglish?"Previous":"Anterior",mainMenuEnglish?"Next":"Siguiente",mainMenuEnglish?"Replace":"Reemplazar",mainMenuEnglish?"Replace":"Reemplazar"};
            const auto match=std::lower_bound(searchMatches.begin(),searchMatches.end(),searchMatchStart);
            const int ordinal=match!=searchMatches.end() && *match==searchMatchStart?static_cast<int>(match-searchMatches.begin())+1:0;
            char status[48];
            if(searchReplacementCount>=0) std::snprintf(status,sizeof(status),mainMenuEnglish?"Replaced: %d / %u matches":"Reemplazadas: %d / %u coincidencias",searchReplacementCount,static_cast<unsigned>(searchMatches.size()));
            else std::snprintf(status,sizeof(status),mainMenuEnglish?"Matches: %d / %u":"Coincidencias: %d / %u",ordinal,static_cast<unsigned>(searchMatches.size()));
            drawInterfaceBold(status,8,2,304,25,0.65f,themed(COLOR_LAURA,theme().hint),0.92f,true);
            for(int i=0;i<4;++i)
            {
                const float x=4+(i%2)*157.0f,y=95+(i/2)*54.0f;
                drawStartTile({x,y,155,51},searchFocus==i+2);
                drawSearchActionIcon(i+2,x+8,y+13,themed(COLOR_LAURA,theme().hint));
                C2D_DrawRectSolid(x+42,y+7,0.90f,1,37,theme().infoBorder);
                drawInterfaceBold(labels[i],x+46,y+1,105,49,0.65f,theme().ink,0.92f,true,i==3?(mainMenuEnglish?"all":"todos"):nullptr);
            }
        }
        drawStartCloseBar(true);
    }
    void drawSearchReplace() { drawSearchPanel(false); }
    void drawSearchResultsPanel() { drawSearchPanel(true); }

    const char* listOptionLabel(int style)
    {
        static const char* labels[]={"Ninguna","- Guiones","• Puntos","1. 2. 3.","1) 2) 3)","A. B. C.","a. b. c.","a) b) c)","I. II. III.","i. ii. iii."};
        return uiText(labels[std::max(0,std::min(LIST_STYLE_COUNT-1,style))]);
    }

    const char* styleOptionLabel(int index)
    {
        return uiText(paragraphStylePreset(index).label);
    }

    struct SelectorWindow { float x,y,w,h,footer; };
    constexpr SelectorWindow SMALL_SELECTOR={22,18,276,204,195};
    constexpr SelectorWindow LARGE_SELECTOR={8,8,304,224,205};
    const SelectorWindow& formatSelectorWindow(int kind)
    { return kind==1 || kind==3?LARGE_SELECTOR:SMALL_SELECTOR; }
    constexpr float FONT_BUTTON_X=32.0f,FONT_BUTTON_Y=29.0f;
    constexpr float FONT_BUTTON_W=256.0f,FONT_BUTTON_H=36.0f,FONT_BUTTON_STEP=42.0f;
    constexpr float GRID_BUTTON_X=16.0f,GRID_BUTTON_W=142.0f,GRID_BUTTON_DX=146.0f;
    float gridButtonHeight(int count) { return count==LIST_STYLE_COUNT?34.0f:44.0f; }
    float gridButtonTop(int index,int count)
    {
        const int rows=(count+1)/2;
        const float h=gridButtonHeight(count),step=h+3.0f;
        return (LARGE_SELECTOR.y+LARGE_SELECTOR.footer)*0.5f-(h+(rows-1)*step)*0.5f+(index/2)*step;
    }
    const KeyRect SIZE_BUTTONS[]={{32,78,53,66},{89,78,142,66},{235,78,53,66}};
    u32 selectorWindowEdge() { return themed(C2D_Color32(177,175,179,255),C2D_Color32(87,88,84,255)); }
    u32 selectorWindowBottom() { return themed(C2D_Color32(231,229,234,255),C2D_Color32(48,48,47,255)); }
    void drawSelectorWindow(const SelectorWindow& r)
    {
        const u32 edge=selectorWindowEdge();
        const u32 top=themed(C2D_Color32(250,248,250,255),C2D_Color32(65,65,63,255));
        drawStartRoundedFace(r.x,r.y+2,r.w,r.h,15,C2D_Color32(35,35,35,90),C2D_Color32(35,35,35,90),0.951f);
        drawStartRoundedFace(r.x,r.y,r.w,r.h,15,edge,edge,0.960f);
        drawStartRoundedFace(r.x+1,r.y+1,r.w-2,r.h-2,14,top,selectorWindowBottom(),0.970f);
    }
    void drawSelectorWindowBack(const SelectorWindow& r)
    {
        const u32 ink=theme().ink;
        const float cy=(r.footer+r.y+r.h-1)*0.5f;
        C2D_DrawRectSolid(r.x+1,r.footer,0.980f,r.w-2,1,selectorWindowEdge());
        const char* label=mainMenuEnglish?"Back":"Volver";
        const float scale=0.64f,tw=measureTextWidthAtScale(label,scale);
        const float bx=160-(16+6+tw)*0.5f;
        for(int n=0;n<24;++n)
        {
            const float a=n*0.2617994f,b=(n+1)*0.2617994f;
            C2D_DrawLine(bx+8+8*std::cos(a),cy+8*std::sin(a),ink,bx+8+8*std::cos(b),cy+8*std::sin(b),ink,1,0.986f);
        }
        drawInterfaceBold("B",bx,cy-8,16,16,0.39f,ink,0.987f,true);
        drawInterfaceBold(label,bx+22,r.footer+1,tw+5,r.y+r.h-r.footer-2,scale,ink,0.985f,false);
    }
    void drawSelectorWindowTile(float x,float y,float w,float h,bool active,bool focused,bool monochrome=false)
    {
        const u32 edge=selectorWindowEdge();
        const float pulse=0.5f+0.5f*std::sin(static_cast<float>(osGetTime()%1200)*6.2831853f/1200.0f);
        const u8 gray=static_cast<u8>(185+25*pulse);
        const u32 face=monochrome?(active?themed(C2D_Color32(110,110,110,255),C2D_Color32(100,100,100,255)):
            focused?themed(C2D_Color32(gray,gray,gray,255),theme().keyLight):theme().key):
            active?(focused?blendRgb(COLOR_LAURA,C2D_Color32(119,145,81,255),pulse*0.45f):COLOR_LAURA):focused?actionFocusFace():theme().key;
        drawStartRoundedFace(x,y,w,h,5,focused?theme().focusBorder:edge,edge,0.976f);
        drawStartRoundedFace(x+1,y+1,w-2,h-2,4,face,active?face:blendRgb(face,selectorWindowBottom(),0.25f),0.978f);
    }

    void drawSizeSelectorControls(float size,int focus,bool reading=false,bool mixed=false)
    {
        char label[32];
        if(mixed) std::snprintf(label,sizeof(label),"%s",uiText("Varios"));
        else std::snprintf(label,sizeof(label),reading?"%.0f":"%.0f pt",size);
        const char* labels[]={"-",label,"+"};
        const int actions[]={201,208,202};
        for(int i=0;i<3;++i)
        {
            const auto& r=SIZE_BUTTONS[i];
            drawSelectorWindowTile(r.x,r.y,r.width,r.height,false,focus==actions[i],reading);
            drawInterfaceBold(labels[i],r.x,r.y,r.width,r.height,i==1?0.93f:1.05f,theme().ink,0.986f,true);
        }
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
    void moveSizeSelectorFocus(int& focus,u32 direction)
    {
        if(direction&(KEY_LEFT|KEY_UP)) focus=focus==202?208:201;
        else if(direction&(KEY_RIGHT|KEY_DOWN)) focus=focus==201?208:202;
    }

    void drawFontNameInRect(int family,float x,float y,float width,float height,float scale,u32 ink,float depth)
    {
        TextStyle style; style.family=family; style.color=ink;
        const std::string name=FONT_NAMES[family];
        float textWidth=0.0f;
        for(std::size_t p=0;p<name.size();p=nextUTF8(name,p))
        {
            float w=0; measureDocumentGlyph(style,name.substr(p,nextUTF8(name,p)-p),scale,&w,nullptr); textWidth+=w;
        }
        const auto metrics=documentGlyphMetrics(style,"M",scale);
        const float fit=std::min({1.0f,(width-14)/std::max(1.0f,textWidth),
                                 (height-5)/std::max(1.0f,metrics.ascent+metrics.descent)});
        scale*=fit; textWidth*=fit;
        const float baseline=y+(height-(metrics.ascent+metrics.descent)*fit)*0.5f+metrics.ascent*fit;
        float pos=x+(width-textWidth)*0.5f;
        for(std::size_t p=0;p<name.size();p=nextUTF8(name,p))
        {
            const auto ch=name.substr(p,nextUTF8(name,p)-p);
            float w=0; measureDocumentGlyph(style,ch,scale,&w,nullptr);
            drawDocumentGlyph(style,ch,pos,baseline,scale,depth); pos+=w;
        }
    }
    void drawFontButton(int family,float y,int activeFamily,int focusedFamily)
    {
        const bool active=activeFamily==family;
        drawSelectorWindowTile(FONT_BUTTON_X,y,FONT_BUTTON_W,FONT_BUTTON_H,active,focusedFamily==family,plainTextMode);
        drawFontNameInRect(family,FONT_BUTTON_X,y,FONT_BUTTON_W,FONT_BUTTON_H,0.94f,active?COLOR_BLANCO:theme().ink,0.986f);
    }

    void drawFormatDropdown(int visibleDropdown)
    {
        if(!visibleDropdown) return;
        const auto& window=formatSelectorWindow(visibleDropdown);
        drawSelectorWindow(window);
        if(visibleDropdown==4)
        {
            float size=plainTextMode?plainViewSize:hasSelection?getCursorStyle().size:typingFontSize;
            const bool mixed=!plainTextMode && selectionHasMixedFontSizes(size);
            drawSizeSelectorControls(size,formatFocus,plainTextMode,mixed);
        }
        else if(visibleDropdown==2)
        {
            for(int i=0;i<FONT_COUNT-FONT_LIBERATION;++i)
                drawFontButton(FONT_LIBERATION+i,FONT_BUTTON_Y+i*FONT_BUTTON_STEP,typingFamily,fontMenuSelection);
        }
        else
        {
            const bool lists=visibleDropdown==1;
            const int count=lists?LIST_STYLE_COUNT:PARAGRAPH_STYLE_COUNT;
            const int current=lists?(plainTextMode?displayedPlainListStyle():listStyleOf(getParagraphListId(cursorPosition))):getParagraphTextStyle(cursorPosition);
            const int focus=lists?listMenuSelection:styleMenuSelection;
            const float buttonHeight=gridButtonHeight(count);
            for(int i=0;i<count;++i)
            {
                const float x=GRID_BUTTON_X+(i%2)*GRID_BUTTON_DX,y=gridButtonTop(i,count);
                const bool active=i==current;
                drawSelectorWindowTile(x,y,GRID_BUTTON_W,buttonHeight,active,i==focus,plainTextMode);
                const char* label=lists?listOptionLabel(i):styleOptionLabel(i);
                const u32 color=active?COLOR_BLANCO:theme().ink;
                if(lists)
                    drawCenteredTextInRect(label,x,y,GRID_BUTTON_W,buttonHeight,0.57f,color,0.986f);
                else
                {
                    const auto& preset=paragraphStylePreset(i);
                    // Preserve the original menu typography independently of document point sizes.
                    constexpr float menuScale[]={0.492f,0.564f,0.528f,0.540f,0.516f,0.504f,0.492f,0.480f};
                    static_assert(sizeof(menuScale)/sizeof(menuScale[0])==PARAGRAPH_STYLE_COUNT,"Style menu scale count");
                    const float base=menuScale[i];
                    const float fit=std::min({1.0f,(GRID_BUTTON_W-12)/std::max(1.0f,measureTextWidthAtScale(label,base)),
                        (buttonHeight-5)/std::max(1.0f,measureTextHeightAtScale(label,base))});
                    const float scale=base*fit;
                    const float width=measureTextWidthAtScale(label,scale);
                    const float height=measureTextHeightAtScale(label,scale);
                    const float tx=x+(GRID_BUTTON_W-width)*0.5f,ty=y+(buttonHeight-height)*0.5f;
                    if(preset.italic) drawItalicText(label,tx,ty,scale,color,0.986f);
                    else drawText(label,tx,ty,scale,color,0.986f);
                    if(preset.bold) drawText(label,tx+0.4f,ty,scale,color,0.987f);
                }
            }
        }
        drawSelectorWindowBack(window);
    }
    void drawFormatSelectorWindow() { drawFormatDropdown(formatModalKind); }

    bool formatActionAvailable(int action)
    { return !plainTextMode || (action!=207 && !(action>=210 && action<242) && !(action>=260 && action<260+PARAGRAPH_STYLE_COUNT)); }
    struct FormatControl { int action; float x,y,w,h; };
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
    void moveFormatFocus(u32 direction)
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
            if(!formatActionAvailable(c.action)) continue;
            const float dx=c.x+c.w*0.5f-cx,dy=c.y+c.h*0.5f-cy;
            const float primary=horizontal?((direction&KEY_LEFT)?-dx:dx):((direction&KEY_UP)?-dy:dy);
            const float cross=horizontal?std::fabs(dy):std::fabs(dx);
            if(primary<=0.5f || (horizontal && cross>1.0f)) continue;
            const float score=primary*4.0f+cross;
            if(score<best) { best=score; next=c.action; }
        }
        formatFocus=next;
    }
    void drawFormatFocus()
    {
        const float pulse=0.5f+0.5f*std::sin(static_cast<float>(osGetTime()%1200)*6.2831853f/1200.0f);
        const u8 gray=static_cast<u8>(70+50*pulse);
        const u32 color=darkVisual()?theme().focusBorder:plainTextMode?C2D_Color32(gray,gray,gray,255):C2D_Color32(35+static_cast<u8>(30*pulse),110+static_cast<u8>(65*pulse),55+static_cast<u8>(25*pulse),255);
        for(const auto& c:formatControls()) if(c.action==formatFocus && formatActionAvailable(c.action) && c.action>=210 && c.action<242)
        {
            const float x=c.x-1,y=c.y-1,w=c.w+2,h=c.h+2;
            C2D_DrawRectSolid(x,y,0.985f,w,2,color);
            C2D_DrawRectSolid(x,y+h-2,0.985f,w,2,color);
            C2D_DrawRectSolid(x,y,0.985f,2,h,color);
            C2D_DrawRectSolid(x+w-2,y,0.985f,2,h,color);
            break;
        }
    }

    void drawFormatMenu()
    {
        // The format panel emerges beneath the still-visible toolbar.
        C2D_DrawRectSolid(0,29,0.20f,320,211,theme().paper);
        {
            const auto controls=formatControls();
            const char* labels[]={plainTextMode?(mainMenuEnglish?"Size":"Tamaño"):(mainMenuEnglish?"Text":"Tamaño"),
                mainMenuEnglish?"Lists":"Listas",mainMenuEnglish?"Font":"Fuente",mainMenuEnglish?"Style":"Estilo"};
            const char* second[]={plainTextMode?(mainMenuEnglish?"(reading)":"(lectura)"):(mainMenuEnglish?"size":"de texto"),
                nullptr,plainTextMode?(mainMenuEnglish?"(reading)":"(lectura)"):nullptr,nullptr};
            for(int i=0;i<4;++i)
            {
                const auto& c=controls[i];
                const bool enabled=formatActionAvailable(c.action);
                drawStartTile({c.x,c.y,c.w,c.h},enabled && formatFocus==c.action);
                if(!enabled) drawStartRoundedFace(c.x+2,c.y+2,c.w-4,c.h-4,4,
                    themed(C2D_Color32(232,232,230,255),C2D_Color32(65,65,62,255)),
                    themed(C2D_Color32(211,211,209,255),C2D_Color32(45,45,43,255)),0.75f);
                const u32 ink=enabled?theme().ink:theme().secondary;
                const u32 icon=enabled?themed(COLOR_LAURA,theme().hint):theme().secondary;
                const float x=c.x+8,y=c.y+8;
                if(i==0)
                {
                    C2D_DrawLine(x+3,y+2,icon,x+3,y+23,icon,1.5f,0.92f);
                    C2D_DrawLine(x+3,y+2,icon,x,y+6,icon,1.5f,0.92f);
                    C2D_DrawLine(x+3,y+2,icon,x+6,y+6,icon,1.5f,0.92f);
                    C2D_DrawLine(x+3,y+23,icon,x,y+19,icon,1.5f,0.92f);
                    C2D_DrawLine(x+3,y+23,icon,x+6,y+19,icon,1.5f,0.92f);
                    drawInterfaceBold("A",x+8,y,24,25,0.83f,icon,0.92f,true);
                }
                else if(i==1)
                {
                    for(int n=0;n<3;++n)
                    {
                        C2D_DrawCircleSolid(x+3,y+4+n*8,0.92f,1.8f,icon);
                        C2D_DrawRectSolid(x+8,y+3+n*8,0.92f,20,2,icon);
                    }
                }
                else if(i==2) drawInterfaceBold("Aa",x,y,33,25,0.76f,icon,0.92f,true);
                else
                {
                    C2D_DrawRectSolid(x+3,y,0.89f,23,25,icon);
                    C2D_DrawRectSolid(x+5,y+2,0.90f,19,21,theme().paper);
                    for(int n=0;n<4;++n) C2D_DrawRectSolid(x+8,y+5+n*5,0.92f,n<2?13:10,1,icon);
                }
                C2D_DrawRectSolid(c.x+42,c.y+7,0.90f,1,c.h-14,theme().infoBorder);
                drawInterfaceBold(labels[i],c.x+46,c.y+1,c.w-50,c.h-2,0.66f,ink,0.92f,true,second[i]);
            }
            const u32 labelInk=plainTextMode?theme().secondary:theme().ink;
            drawInterfaceBold(uiText("COLOR DE TEXTO"),18,125,284,19,0.55f,labelInk,0.90f,false);
            drawInterfaceBold(uiText("FONDO DE TEXTO"),18,163,284,19,0.55f,labelInk,0.90f,false);
            for(int i=0;i<12;++i)
            {
                const float x=18.0f+i*24.0f;
                const u8 gray=static_cast<u8>(255-i*255/11);
                const u32 swatch=plainTextMode?C2D_Color32(gray,gray,gray,255):FORMAT_COLORS[i];
                for(int row=0;row<2;++row)
                {
                    const float y=row?184:146;
                    if(!plainTextMode && (row?typingBackgroundColor:typingTextColor)==FORMAT_COLORS[i])
                        C2D_DrawRectSolid(x-2,y-2,0.22f,24,22,theme().ink);
                    C2D_DrawRectSolid(x,y,0.23f,20,18,swatch);
                    C2D_DrawRectSolid(x,y,0.24f,20,1,theme().border);
                    C2D_DrawRectSolid(x,y+17,0.24f,20,1,theme().border);
                }
            }
            drawFormatFocus();
        }
        drawStartCloseBar(true);
    }

    int getFormatMenuAction(float x,float y)
    {
        if(dropdownSliding(osGetTime())) return -1;
        if(formatDropdown)
        {
            const auto& window=formatSelectorWindow(formatDropdown);
            if(x>=window.x && x<window.x+window.w && y>=window.footer && y<window.y+window.h) return 204;
            if(formatDropdown==4)
            {
                return sizeSelectorAction(x,y);
            }
            if(formatDropdown==2)
            {
                for(int i=0;i<FONT_COUNT-FONT_LIBERATION;++i)
                {
                    const float top=FONT_BUTTON_Y+i*FONT_BUTTON_STEP;
                    if(x>=FONT_BUTTON_X && x<=FONT_BUTTON_X+FONT_BUTTON_W && y>=top && y<=top+FONT_BUTTON_H)
                        return 270+FONT_LIBERATION+i;
                }
                return -1;
            }
            const int count=formatDropdown==1?LIST_STYLE_COUNT:PARAGRAPH_STYLE_COUNT;
            for(int i=0;i<count;++i)
            {
                const float left=GRID_BUTTON_X+(i%2)*GRID_BUTTON_DX,top=gridButtonTop(i,count);
                if(x>=left && x<=left+GRID_BUTTON_W && y>=top && y<=top+gridButtonHeight(count))
                    return (formatDropdown==1?250:260)+i;
            }
            return -1;
        }
        for(const auto& c:formatControls())
            if(formatActionAvailable(c.action) && x>=c.x && x<=c.x+c.w && y>=c.y && y<=c.y+c.h) return c.action;
        return -1;
    }

    void reset3DSliderAnchor();

    void changeSelectedSize(float delta)
    {
        if(plainTextMode)
        {
            plainViewSize=std::max(MIN_FONT_SIZE,std::min(MAX_FONT_SIZE,plainViewSize+delta));
            syncTypingStyleToCursor(); reset3DSliderAnchor(); preferredVerticalColumn=-1;
            buildVisualLines(); updateScroll(); cursorLastMoved=osGetTime(); return;
        }
        const std::size_t a=std::min(cursorPosition,selectionAnchor);
        const std::size_t b=std::max(cursorPosition,selectionAnchor);
        if(a>=b)
        {
            typingFontSize=std::max(MIN_FONT_SIZE,
                                   std::min(MAX_FONT_SIZE,typingFontSize+delta));
            reset3DSliderAnchor();
            preferredVerticalColumn=-1;
            buildVisualLines();
            updateScroll();
            cursorLastMoved=osGetTime();
            return;
        }

        const float referenceSize=getCursorStyle().size;
        bool changed=false;
        for(std::size_t p=a;p<b;p=nextUTF8(document,p))
            if(!isSeparator(document[p])) { changed=true; break; }
        if(changed)
        {
            pushUndo();
            for(std::size_t p=a;p<b;p=nextUTF8(document,p))
            {
                if(isSeparator(document[p])) continue;
                TextStyle st=getCharacterStyleAt(p);
                st.size=std::max(MIN_FONT_SIZE,std::min(MAX_FONT_SIZE,st.size+delta));
                characterStyles[p]=st;
            }
            markModified();
        }
        typingFontSize=std::max(MIN_FONT_SIZE,std::min(MAX_FONT_SIZE,referenceSize+delta));
        reset3DSliderAnchor();
        preferredVerticalColumn=-1;
        buildVisualLines();
        updateScroll();
        cursorLastMoved=osGetTime();
    }

    void changeSelectedColor(u32 color,bool background)
    {
        // El color elegido siempre pasa a ser el formato de escritura futuro.
        // Si se trata de un fondo no blanco, el texto futuro pasa a blanco.
        if(background)
        {
            typingBackgroundColor=color;
            if(color!=COLOR_BLANCO)
                typingTextColor=COLOR_BLANCO;
            else if(typingTextColor==COLOR_BLANCO)
                typingTextColor=COLOR_CARBON;
        }
        else
        {
            typingTextColor=color;
        }

        // Y, además, se aplica inmediatamente a todos los caracteres
        // seleccionados, sin perder sus otros atributos de formato.
        if(!hasSelection)
            return;

        const std::size_t a=selectionStart();
        const std::size_t b=selectionEnd();
        if(a>=b)
            return;

        pushUndo();

        for(std::size_t p=a;p<b;p=nextUTF8(document,p))
        {
            auto it=characterStyles.find(p);
            if(it==characterStyles.end())
            {
                TextStyle inherited{
                    boldEnabled,italicEnabled,underlineEnabled,
                    typingFontSize,typingTextColor,typingBackgroundColor,typingFamily
                };
                it=characterStyles.emplace(p,inherited).first;
            }

            if(background)
            {
                it->second.background=color;
                if(color!=COLOR_BLANCO)
                    it->second.color=COLOR_BLANCO;
                else if(it->second.color==COLOR_BLANCO)
                    it->second.color=COLOR_CARBON;
            }
            else
            {
                it->second.color=color;
            }
        }

        markModified();
    }

    void applySelectedFont(int family)
    {
        family=validFamily(family);
        if(plainTextMode)
        {
            plainViewFamily=family; syncTypingStyleToCursor(); preferredVerticalColumn=-1;
            buildVisualLines(); updateScroll(); cursorLastMoved=osGetTime(); return;
        }
        pushUndo();
        if(hasSelection)
        {
            for(std::size_t p=selectionStart();p<selectionEnd();p=nextUTF8(document,p))
            {
                if(isSeparator(document[p])) continue;
                TextStyle st=getCharacterStyleAt(p); st.family=family;
                if(family==FONT_SPECIAL) st.italic=false;
                characterStyles[p]=st;
            }
            markModified();
        }
        typingFamily=family;
        if(family==FONT_SPECIAL) italicEnabled=false;
        preferredVerticalColumn=-1;
        buildVisualLines(); updateScroll();
        cursorLastMoved=osGetTime();
    }

    void applySelectedParagraphStyle(int id)
    {
        if(id<0 || id>=PARAGRAPH_STYLE_COUNT) return;
        const auto& preset=paragraphStylePreset(id);
        const std::size_t first=getParagraphStart(hasSelection?selectionStart():cursorPosition);
        const std::size_t endpoint=hasSelection && selectionEnd()>selectionStart()
            ?previousUTF8(document,selectionEnd()):cursorPosition;
        const std::size_t last=getParagraphStart(endpoint);
        pushUndo();
        for(std::size_t p=first;p<=last;)
        {
            setParagraphPreset(p,id);
            const std::size_t end=getParagraphEnd(p);
            for(std::size_t c=p;c<end;c=nextUTF8(document,c))
            {
                if(isSeparator(document[c])) continue;
                TextStyle style=getCharacterStyleAt(c);
                style.size=preset.size;
                style.bold=preset.bold;
                style.italic=preset.italic && style.family!=FONT_SPECIAL;
                style.underline=false;
                characterStyles[c]=style;
            }
            if(end>=document.size()) break;
            p=end+1;
        }
        setTypingParagraphStyle(id);
        reset3DSliderAnchor();
        preferredVerticalColumn=-1;
        buildVisualLines();
        updateScroll();
        cursorLastMoved=osGetTime();
        markModified();
    }

    void applySelectedListStyle(int style)
    {
        if(style<0 || style>=LIST_STYLE_COUNT) return;
        if(plainTextMode)
        {
            const std::size_t first=getParagraphStart(hasSelection?selectionStart():cursorPosition);
            const std::size_t last=getParagraphStart(hasSelection && selectionEnd()>selectionStart()?previousUTF8(document,selectionEnd()):cursorPosition);
            std::vector<std::size_t> paragraphs;
            for(std::size_t p=first;;)
            {
                paragraphs.push_back(p);
                const std::size_t end=getParagraphEnd(p);
                if(p>=last || end>=document.size()) break;
                p=end+1;
            }
            pushUndo();
            for(std::size_t i=paragraphs.size();i>0;--i)
            {
                const auto p=paragraphs[i-1];
                int ordinal=0; std::size_t oldLength=0;
                detectPlainMarker(p,ordinal,oldLength);
                const std::string marker=style?listMarker(style,static_cast<int>(i))+" ":std::string();
                document.replace(p,oldLength,marker);
                auto shift=[&](std::size_t pos)
                {
                    if(pos<p) return pos;
                    if(pos<p+oldLength) return p+marker.size();
                    return pos-oldLength+marker.size();
                };
                cursorPosition=shift(cursorPosition);
                selectionAnchor=shift(selectionAnchor);
            }
            plainListStyle=style;
            if(!hasSelection) selectionAnchor=cursorPosition;
            preferredVerticalColumn=-1;
            buildVisualLines(); updateScroll(); markModified(); return;
        }
        const std::size_t first=getParagraphStart(hasSelection?selectionStart():cursorPosition);
        const std::size_t endPosition=hasSelection && selectionEnd()>selectionStart()
            ? previousUTF8(document,selectionEnd()):cursorPosition;
        const std::size_t last=getParagraphStart(endPosition);
        int id=0;
        if(style>0)
        {
            const int current=getParagraphListId(first);
            const int previous=first>0?getParagraphListId(first-1):0;
            if(listStyleOf(previous)==style) id=previous;
            else if(listStyleOf(current)==style) id=current;
            else id=allocateListId(style);
        }
        pushUndo();
        for(std::size_t p=first;p<=last;)
        {
            if(id>0) paragraphListIds[p]=id;
            else paragraphListIds.erase(p);
            const std::size_t end=getParagraphEnd(p);
            if(end>=document.size()) break;
            p=end+1;
        }
        preferredVerticalColumn=-1;
        buildVisualLines();
        updateScroll();
        cursorLastMoved=osGetTime();
        markModified();
    }

    void applyFontSizeToRange(std::size_t start,std::size_t end,float requestedSize)
    {
        const float size=std::max(MIN_FONT_SIZE,std::min(MAX_FONT_SIZE,requestedSize));
        start=std::min(start,document.size());
        end=std::min(end,document.size());
        if(start>end) std::swap(start,end);

        bool changed=false;
        for(std::size_t p=start;p<end;p=nextUTF8(document,p))
        {
            if(!isSeparator(document[p])) { changed=true; break; }
        }
        if(changed)
        {
            pushUndo();
            for(std::size_t p=start;p<end;p=nextUTF8(document,p))
            {
                if(isSeparator(document[p])) continue;
                // Se modifica exclusivamente size: el resto de atributos
                // individuales de cada carácter permanece intacto.
                TextStyle st=getCharacterStyleAt(p);
                st.size=size;
                characterStyles[p]=st;
            }
            markModified();
        }
        typingFontSize=size;
        reset3DSliderAnchor();
        preferredVerticalColumn=-1;
        buildVisualLines();
        updateScroll();
        cursorLastMoved=osGetTime();
    }

    void editFontSizeManually(bool editDefault=false)
    {
        // La selección real del editor es la autoridad: no inferirla únicamente
        // comparando cursorPosition y selectionAnchor.
        const std::size_t savedCursor=cursorPosition;
        const std::size_t savedAnchor=selectionAnchor;
        const bool savedHasSelection=hasSelection;
        const bool savedSelectionMode=selectionMode;
        const std::size_t savedStart=savedHasSelection?selectionStart():savedCursor;
        const std::size_t savedEnd=savedHasSelection?selectionEnd():savedCursor;

        char input[8]={0};
        SwkbdState keyboardState;
        swkbdInit(&keyboardState,SWKBD_TYPE_NUMPAD,editDefault?2:1,5);
        swkbdSetHintText(&keyboardState,mainMenuEnglish?"Size in points (8-48)":"Tamaño en puntos (8–48)");
        if(editDefault)
        {
            char initial[16]; std::snprintf(initial,sizeof(initial),"%g",static_cast<double>(defaultFontSize));
            swkbdSetInitialText(&keyboardState,initial);
            swkbdSetButton(&keyboardState,SWKBD_BUTTON_LEFT,mainMenuEnglish?"Cancel":"Cancelar",false);
            swkbdSetButton(&keyboardState,SWKBD_BUTTON_RIGHT,mainMenuEnglish?"OK":"Aceptar",true);
        }
        const SwkbdButton result=swkbdInputText(&keyboardState,input,sizeof(input));

        // Restaurar el estado de edición inmediatamente al volver del teclado.
        // El teclado del sistema no debe decidir qué texto queda seleccionado.
        cursorPosition=std::min(savedCursor,document.size());
        selectionAnchor=std::min(savedAnchor,document.size());
        hasSelection=savedHasSelection && savedStart<savedEnd;
        selectionMode=savedSelectionMode;

        if(result!=SWKBD_BUTTON_CONFIRM || input[0]=='\0')
            return;

        char* end=nullptr;
        const float value=std::strtof(input,&end);
        if(end==input || *end!='\0' || !std::isfinite(value) ||
           value<MIN_FONT_SIZE || value>MAX_FONT_SIZE)
            return;

        if(editDefault) { defaultFontSize=value; return; }
        if(plainTextMode)
        {
            plainViewSize=value; syncTypingStyleToCursor(); reset3DSliderAnchor();
            preferredVerticalColumn=-1; buildVisualLines(); updateScroll(); cursorLastMoved=osGetTime();
        }
        else if(hasSelection)
        {
            // Se aplica el mismo tamaño a cada carácter seleccionado, sin
            // reemplazar sus atributos individuales de negrita, cursiva o color.
            applyFontSizeToRange(savedStart,savedEnd,value);
        }
        else
        {
            // Sin selección, solo cambia el formato de escritura futura.
            typingFontSize=value;
            reset3DSliderAnchor();
            preferredVerticalColumn=-1;
            buildVisualLines();
            updateScroll();
            cursorLastMoved=osGetTime();
        }

        // La operación de formato no debe colapsar ni desplazar la selección.
        cursorPosition=std::min(savedCursor,document.size());
        selectionAnchor=std::min(savedAnchor,document.size());
        hasSelection=savedHasSelection && savedStart<savedEnd;
        selectionMode=savedSelectionMode;
    }
    void confirmFormatDropdown()
    {
        const int type=formatDropdown;
        if(!type) return;
        setDropdown(0);

        if(type==1) applySelectedListStyle(listMenuSelection);
        else if(type==2) applySelectedFont(fontMenuSelection);
        else if(type==3) applySelectedParagraphStyle(styleMenuSelection);
    }
    void activateFormatMenu(int action)
    {
        if(!formatActionAvailable(action)) return;
        if(action==204)
        {
            if(formatDropdown || dropdownSliding(osGetTime())) { if(formatDropdown==4) formatFocus=205; setDropdown(0); }
            else setFormatMenu(false);

            return;
        }
        if(action==201) { formatFocus=201; changeSelectedSize(-1.0f); }
        else if(action==202) { formatFocus=202; changeSelectedSize(1.0f); }
        else if(action==205) { formatFocus=208; setDropdown(4); }
        else if(action==208) { formatFocus=208; editFontSizeManually(); }
        else if(action==203)
        {
            listMenuSelection=std::max(0,std::min(LIST_STYLE_COUNT-1,plainTextMode?displayedPlainListStyle():listStyleOf(getParagraphListId(cursorPosition))));

            setDropdown(1);
        }
        else if(action==206)
        {
            fontMenuSelection=std::max(static_cast<int>(FONT_LIBERATION),std::min(static_cast<int>(FONT_SPECIAL),typingFamily));

            setDropdown(2);
        }
        else if(action==207)
        {
            styleMenuSelection=std::max(0,std::min(PARAGRAPH_STYLE_COUNT-1,getParagraphTextStyle(cursorPosition)));

            setDropdown(3);
        }
        else if((formatDropdown==1 && action>=250 && action<250+LIST_STYLE_COUNT) ||
                (formatDropdown==3 && action>=260 && action<260+PARAGRAPH_STYLE_COUNT))
        {
            const int index=action-(formatDropdown==1?250:260);
            int& focus=formatDropdown==1?listMenuSelection:styleMenuSelection;
            focus=index;
            confirmFormatDropdown();
        }
        else if(action>=270+FONT_LIBERATION && action<270+FONT_COUNT)
        {
            const int family=action-270;
            fontMenuSelection=family;
            confirmFormatDropdown();
        }
        else if(action>=210 && action<222)
            changeSelectedColor(FORMAT_COLORS[action-210],false);
        else if(action>=230 && action<242)
            changeSelectedColor(FORMAT_COLORS[action-230],true);
    }

    void drawToolbar()
    {
        for(int i=0;i<7;++i)
        {
            const float x=4.0f+i*45.0f;

            const bool active=
                i==0?boldEnabled:
                i==1?italicEnabled && typingFamily!=FONT_SPECIAL:
                i==2?underlineEnabled:
                i==5?formatMenuOpen:
                i==6?showParagraphMarks:false;

            char spacing[8];
            const char* label="";

            switch(i)
            {
                case 0: label=mainMenuEnglish?"B":"N"; break;
                case 1: label=mainMenuEnglish?"I":"K"; break;
                case 2: label=mainMenuEnglish?"U":"S"; break;
                case 3: label=""; break;

                case 4:
                    std::snprintf(
                        spacing,sizeof(spacing),"%.1f",
                        getParagraphSpacing(cursorPosition)
                    );
                    label=spacing;
                    break;

                case 5: label="Aa"; break;
                case 6: label=""; break;
            }

            drawKey(
                {x,3,43,23},i<3?"":label,active,
                i==5?0.46f:0.45f,i==5?COLOR_MODIFIER_FACE:COLOR_TECLA,theme().ink,plainTextMode && i==5 && !formatMenuOpen
            );

            const u32 glyphInk=darkVisual() && active?COLOR_CARBON:theme().ink;
            if(i<3)
            {
                constexpr float scale=0.45f;
                // Center the capital glyph, not the line-feed box or underline.
                // All three labels share the native font's baseline and ascent.
                const auto* info=fontGetGlyphInfo(nullptr);
                const float factor=30.0f*scale/info->cellHeight;
                const float ascent=info->baselinePos*factor;
                const float ty=3.0f+(23.0f-ascent)*0.5f-(i==2?3.0f:2.0f);
                const float baseline=ty+ascent;
                fontGlyphPos_s glyph{};
                fontCalcGlyphPos(&glyph,nullptr,
                    fontGlyphIndexFromCodePoint(nullptr,static_cast<unsigned char>(label[0])),
                    0,factor,factor);
                const float left=x+(43.0f-glyph.width)*0.5f;
                const float tx=left-glyph.xOffset;
                if(i==0)
                    drawBoldText(label,tx-0.275f,ty,scale,glyphInk,0.80f);
                else if(i==1)
                    // Existing italic renderer shears x by -0.22*y about its origin.
                    drawItalicText(label,tx+0.22f*ascent*0.5f,ty,scale,glyphInk,0.80f);
                else
                {
                    drawText(label,tx,ty,scale,glyphInk,0.80f);
                    C2D_DrawRectSolid(left,std::round(baseline+1.5f),0.81f,
                                      glyph.width,1.0f,glyphInk);
                }
            }
            if(i==1 && typingFamily==FONT_SPECIAL && !hasSelection)
                C2D_DrawRectSolid(x+1,4,0.90f,41,21,themed(C2D_Color32(220,218,208,130),C2D_Color32(32,32,30,130)));
            if(i==3)
                drawAlignmentIcon(x+11.0f,9.75f);
            else if(i==6)
                drawCenteredTextInRect("¶",x,3.0f,43.0f,23.0f,0.56f,glyphInk,0.90f);
            if(plainTextMode && i<5)
            {
                const u64 elapsed=osGetTime()-plainRejectedAt;
                const bool flash=i==plainRejectedButton && elapsed<320 && (elapsed/80)%2==0;
                C2D_DrawRectSolid(x+1,4,0.94f,41,21,flash?C2D_Color32(190,82,82,180):themed(C2D_Color32(222,222,222,175),C2D_Color32(32,32,30,175)));
            }
        }
    }

    bool isDeadKeyActive(int key)
    {
        if(key==39)
        {
            return pendingDeadKey=="´" ||
                   pendingDeadKey=="¨" ||
                   pendingDeadKey=="`";
        }

        if(key==48)
            return pendingDeadKey=="^";

        return false;
    }

    // Dedicated touch-keyboard rendering: no changes to toolbar or menu buttons.
    void drawKeyboardKey(const KeyRect& r,const char* label,bool active=false,
                         float scale=0.60f,u32 faceColor=COLOR_TECLA,u32 labelColor=COLOR_CARBON,
                         bool topBorder=false,bool leftBorder=false)
    {
        const bool modifier=faceColor==COLOR_MODIFIER_FACE;
        const u32 divider=themed(C2D_Color32(153,155,147,255),theme().keyEdge);
        const u32 top=active?C2D_Color32(140,156,111,255):
            modifier?themed(C2D_Color32(252,229,205,255),C2D_Color32(174,128,89,255)):
                     themed(C2D_Color32(255,255,253,255),C2D_Color32(85,85,80,255));
        const u32 upper=active?C2D_Color32(114,134,79,255):
            modifier?themed(C2D_Color32(244,208,172,255),C2D_Color32(159,111,74,255)):
                     themed(C2D_Color32(248,247,242,255),C2D_Color32(75,75,70,255));
        const u32 lower=active?COLOR_LAURA:
            modifier?theme().modifier:themed(C2D_Color32(234,233,226,255),theme().key);
        const u32 bottom=active?C2D_Color32(65,85,41,255):
            modifier?themed(C2D_Color32(213,164,121,255),C2D_Color32(102,69,46,255)):
                     themed(C2D_Color32(210,208,199,255),theme().keySide);
        const u32 shine=active?C2D_Color32(163,177,136,255):
            modifier?themed(C2D_Color32(255,240,223,255),C2D_Color32(190,140,100,255)):themed(COLOR_BLANCO,theme().keyLight);
        const u32 shade=active?C2D_Color32(54,72,35,255):
            modifier?themed(C2D_Color32(207,161,123,255),C2D_Color32(91,61,41,255)):
                     themed(C2D_Color32(194,193,185,255),theme().keyShade);
        // Shared right/bottom dividers; add matching edge lines only where requested.
        const float x=r.x,y=r.y,w=r.width-1.0f,h=r.height-1.0f;
        const float a=std::round(h*0.25f),b=std::round(h*0.65f);
        C2D_DrawRectSolid(x,y,0.50f,r.width,r.height,divider);
        // Square pixel corners: the only dark intersection is the shared divider.
        C2D_DrawRectSolid(x,y,0.60f,w,1.0f,top);
        C2D_DrawRectangle(x,y+1.0f,0.60f,w,a-1.0f,top,top,upper,upper);
        C2D_DrawRectangle(x,y+a,0.60f,w,b-a,upper,upper,lower,lower);
        C2D_DrawRectangle(x,y+b,0.60f,w,h-b-1.0f,lower,lower,bottom,bottom);
        C2D_DrawRectSolid(x,y+h-1.0f,0.60f,w,1.0f,bottom);
        C2D_DrawRectSolid(x+1.0f,y,0.70f,w-2.0f,0.8f,shine);
        C2D_DrawRectangle(x,y+1.0f,0.70f,0.8f,h-2.0f,shine,shine,bottom,bottom);
        C2D_DrawRectangle(x+w-0.8f,y+1.0f,0.70f,0.8f,h-2.0f,upper,upper,shade,shade);
        C2D_DrawRectSolid(x+1.0f,y+h-1.0f,0.75f,w-2.0f,0.8f,shade);
        if(topBorder) C2D_DrawRectSolid(x,y,0.77f,r.width,1.0f,divider);
        if(leftBorder) C2D_DrawRectSolid(x,y,0.77f,1.0f,r.height,divider);

        if(!label || !label[0]) return;
        C2D_Text t;
        C2D_TextParse(&t,textBuffer,label);
        C2D_TextOptimize(&t);
        float textWidth=0.0f,textHeight=0.0f;
        C2D_TextGetDimensions(&t,scale,scale,&textWidth,&textHeight);
        const bool opening=std::strcmp(label,"(")==0 || std::strcmp(label,"[")==0;
        const bool closing=std::strcmp(label,")")==0 || std::strcmp(label,"]")==0;
        const float tx=r.x+(r.width-textWidth)*0.5f+(opening?-2.0f:closing?2.0f:0.0f);
        const bool raised=std::strcmp(label,"¿")==0 || std::strcmp(label,"¡")==0 ||
                          std::strcmp(label,"«")==0 || std::strcmp(label,"»")==0;
        const float ty=r.y+(r.height-textHeight)*0.5f-(raised?3.0f:(opening||closing)?1.0f:0.0f);
        C2D_DrawText(&t,C2D_WithColor,tx,ty,0.80f,scale,scale,active?COLOR_BLANCO:darkVisual()?(modifier?COLOR_BLANCO:labelColor==COLOR_CARBON?theme().ink:theme().secondary):labelColor);
    }

    void drawEnterKey(bool shift,bool alt)
    {
        const char* label=alt?(mainMenuEnglish?"PG":"PAG"):(shift?"PAR":(mainMenuEnglish?"RET":"ENT"));

        const KeyRect r={
            KEY_SPECIAL_X,
            KEY_START_Y+KEY_ROW_STEP,
            KEY_SPECIAL_WIDTH,
            KEY_HEIGHT*2.0f
        };

        drawKeyboardKey(r,label,activeTouchKey==104,0.37f);
    }

    void drawKeyboard(bool shift,bool alt,int visibleTop,int visibleBottom)
    {
        // The existing scissor clips boundary rows. Avoid submitting fully
        // covered rows, with a conservative margin for the native font labels.
        const auto rowVisible=[&](float y,float height)
        {
            constexpr float margin=8.0f;
            return y-margin<visibleBottom && y+height+margin>visibleTop;
        };
        for(int r=0;r<5;++r)
        {
            if(!rowVisible(KEY_START_Y+r*KEY_ROW_STEP,KEY_HEIGHT)) continue;
            for(int c=0;c<10;++c)
            {
                const int key=r*10+c;

                const u32 rowLabelColor=(r==0 || r==4 || (r==3 && c>=7))
                    ? C2D_Color32(112,112,112,255) : COLOR_CARBON;
                const char* keyLabel=getKeyLabel(keyboard[r][c],shift,alt,capsLock);
                drawKeyboardKey(
                    getKeyRect(r,c),keyLabel,
                    activeTouchKey==key || isDeadKeyActive(key),
                    0.60f,COLOR_TECLA,rowLabelColor,r==0,c==0
                );
            }
        }

        const char* deleteLabel=alt?"LINE":(shift?"WORD":"DEL");

        if(rowVisible(KEY_START_Y,KEY_HEIGHT))
            drawKeyboardKey(
                {KEY_SPECIAL_X,KEY_START_Y,KEY_SPECIAL_WIDTH,KEY_HEIGHT},
                deleteLabel,
                activeTouchKey==103,
                0.34f,COLOR_TECLA,COLOR_CARBON,true,false
            );

        if(rowVisible(KEY_START_Y+KEY_ROW_STEP,KEY_HEIGHT*2.0f))
            drawEnterKey(shift,alt);

        const char* label=(shift&&alt)?"RESET":
                          (alt?(mainMenuEnglish?"INDENT":"SANGRÍA"):
                          (shift?"TAB":(mainMenuEnglish?"SPACE":"ESPACIO")));

        // La fila inferior se divide en tres teclas contiguas: SHIFT, ESPACIO y ALT GR.
        // Los modificadores ocupan los extremos y ceden el ancho central a la barra.
        const float modifierHeight=KEY_HEIGHT+3.0f, modifierY=KEY_BOTTOM_Y-1.5f;
        if(!rowVisible(modifierY,modifierHeight)) return;
        drawKeyboardKey({KEY_START_X,modifierY,KEY_SHIFT_WIDTH,modifierHeight},"SHIFT",shift||capsLock,0.31f,COLOR_MODIFIER_FACE,COLOR_CARBON,true,true);
        drawKeyboardKey({KEY_SPACE_X,modifierY,KEY_SPACE_WIDTH,modifierHeight},label,activeTouchKey==101,0.42f,COLOR_TECLA,COLOR_CARBON,true,false);
        drawKeyboardKey({KEY_ALTGR_X,modifierY,KEY_ALTGR_WIDTH,modifierHeight},"ALT GR",alt,0.33f,COLOR_MODIFIER_FACE,COLOR_CARBON,true,false);
    }

    std::vector<std::pair<float,std::size_t>> previewCursorStops;
    void drawFormattedPreview(const std::string& word,float centerX,std::size_t wordStart)
    {
        if(word.empty()) return;
        constexpr float PREVIEW_SCALE=0.87f;
        auto dimensions=[&](float scale,float& width,GlyphMetrics& metrics)
        {
            width=0; metrics={0,0};
            for(std::size_t p=0;p<word.size();p=nextUTF8(word,p))
            {
                const auto ch=word.substr(p,nextUTF8(word,p)-p);
                const auto st=getCharacterStyleAt(wordStart+p);
                float w=0; measureDocumentGlyph(st,ch,scale,&w,nullptr);
                width+=w+(st.italic && st.family==FONT_NATIVE?1.0f:0.0f);
                const auto g=documentGlyphMetrics(st,ch,scale);
                metrics.ascent=std::max(metrics.ascent,g.ascent);
                metrics.descent=std::max(metrics.descent,g.descent);
            }
        };
        float width=0; GlyphMetrics metrics{0,0}; dimensions(PREVIEW_SCALE,width,metrics);
        const float scale=PREVIEW_SCALE*std::min({1.0f,300.0f/std::max(1.0f,width),38.0f/std::max(1.0f,metrics.ascent+metrics.descent)});
        // The first measurement is already final when the preview fits.
        if(scale!=PREVIEW_SCALE) dimensions(scale,width,metrics);
        const float height=metrics.ascent+metrics.descent;
        const float y=34.0f+(44.0f-height)*0.5f,baseline=y+metrics.ascent;
        struct PreviewGlyph { std::size_t p; float left,right,bearing; TextStyle style; u32 background; };
        std::vector<PreviewGlyph> glyphs;
        float x=centerX-width*0.5f;
        previewCursorStops.clear();
        previewCursorStops.emplace_back(x,wordStart);
        const std::size_t sourceBytes=word.size()-std::min(word.size(),pendingDeadKey.size());
        for(std::size_t p=0;p<word.size();)
        {
            const auto next=nextUTF8(word,p);
            const auto ch=word.substr(p,next-p);
            auto st=getCharacterStyleAt(wordStart+std::min(p,sourceBytes));
            const u32 background=darkVisual() && st.background==COLOR_BLANCO?theme().paper:st.background;
            st.color=visibleDocumentInk(st.color,background);
            float w=0; measureDocumentGlyph(st,ch,scale,&w,nullptr);
            const float bearing=st.italic && st.family==FONT_NATIVE?1.0f:0.0f;
            const float right=x+w+bearing;
            glyphs.push_back({p,x,right,bearing,st,background});
            x=right;
            if(next<=sourceBytes) previewCursorStops.emplace_back(x,std::min(document.size(),wordStart+next));
            p=next;
        }
        // Draw adjacent equal backgrounds as one span with shared integer edges.
        for(std::size_t i=0;i<glyphs.size();)
        {
            std::size_t j=i+1;
            while(j<glyphs.size() && glyphs[j].background==glyphs[i].background) ++j;
            drawHighlightSpan(glyphs[i].left,glyphs[j-1].right,y-2.0f,height+4.0f,glyphs[i].background,0.86f);
            i=j;
        }
        for(const auto& g:glyphs)
        {
            const auto ch=word.substr(g.p,nextUTF8(word,g.p)-g.p);
            drawDocumentGlyph(g.style,ch,g.left+g.bearing,baseline,scale,0.91f);
            if(g.style.underline) drawHighlightSpan(g.left,g.right,std::round(baseline+1.0f),1.0f,g.style.color,0.93f);
        }
        const auto stop=std::find_if(previewCursorStops.begin(),previewCursorStops.end(),
            [](const auto& s){return s.second==cursorPosition;});
        if(stop!=previewCursorStops.end())
        {
            u32 background=theme().paper;
            for(const auto& g:glyphs)
                if(std::round(stop->first)>=std::round(g.left) && std::round(stop->first)<std::round(g.right))
                { background=g.background; break; }
            const float top=std::max(35.0f,y-1.0f);
            drawInsertionCursor(stop->first,top,std::min(77.0f,y+height+1.0f)-top,background);
        }
    }

    void drawWordViewer()
    {
        previewCursorStops.clear();
        C2D_DrawRectSolid(
            5,33,0.5f,310,46,themed(C2D_Color32(105,105,105,255),theme().keyEdge)
        );

        C2D_DrawRectSolid(
            6,34,0.6f,308,44,theme().paper
        );

        std::size_t wordStart=cursorPosition;
        const std::string word=getCurrentWord(wordStart);

        if(word.empty())
        {
            drawText(
                mainMenuEnglish?"Current word":"Palabra actual",
                10,48,0.49f,theme().secondary
            );
            return;
        }

        drawFormattedPreview(word,160.0f,wordStart);
    }

    void countDocumentWordsAndCharacters(std::size_t& words,std::size_t& characters)
    {
        words=characters=0;
        bool inside=false;
        for(std::size_t p=0;p<document.size();)
        {
            const std::size_t q=nextUTF8(document,p);
            // Preserve the original UTF-8 grouping and whitespace definition.
            const char ch=document[p];
            const bool space=q-p==1 && (ch==' ' || ch=='\t' || isSeparator(ch));
            if(!space && !inside) ++words;
            inside=!space;
            ++characters;
            p=q;
        }
    }

    struct PrintGlyphMetrics { float advance,lineHeight; };

    PrintGlyphMetrics printGlyphMetrics(const TextStyle& style,const std::string& glyph)
    {
        static std::map<std::pair<std::string,int>,PrintGlyphMetrics> cache;
        const auto key=std::make_pair(glyph,validFamily(style.family)*4+fontFace(style));
        auto it=cache.find(key);
        if(it==cache.end())
        {
            const auto sample=glyph=="\t"?std::string(" "):glyph;
            const auto font=fontForGlyph(style,sample);
            float width=0.0f;
            measureDocumentGlyph(style,glyph,1.0f,&width,nullptr);
            const auto* info=C2D_FontGetInfo(font);
            float cellToEm=1.0f;
            if(font && info && info->tglp && info->tglp->cellHeight)
            {
                // mkbcfnt convierte 24/30 pt a 32/40 px a 96 dpi.
                const float rasterEm=style.family==FONT_SPECIAL?40.0f:32.0f;
                cellToEm=info->tglp->cellHeight/rasterEm;
            }
            if(cache.size()>8192) cache.clear();
            it=cache.emplace(key,PrintGlyphMetrics{width*cellToEm/30.0f,
                std::max(1.2f,cellToEm)}).first;
        }
        const float size=std::max(MIN_FONT_SIZE,std::min(MAX_FONT_SIZE,style.size));
        return {it->second.advance*size,it->second.lineHeight*size};
    }

    std::size_t countA4Pages()
    {
        static std::size_t pages=1;
        if(!documentPagesDirty) return pages;
        const u64 now=osGetTime();
        if(pageTypingStart && now-pageTypingLast<180 && now-pageTypingStart<1000)
            return pages;
        pageTypingStart=pageTypingLast=0;
        constexpr float pointsPerMm=72.0f/25.4f;
        constexpr float usableWidth=210.0f*pointsPerMm-144.0f;
        constexpr float usableHeight=297.0f*pointsPerMm-144.0f;
        pages=1;
        float usedHeight=0.0f;
        auto addLine=[&](float height)
        {
            if(usedHeight>0.0f && usedHeight+height>usableHeight)
            {
                ++pages;
                usedHeight=0.0f;
            }
            usedHeight+=height;
        };
        for(std::size_t paragraph=0;paragraph<=document.size();)
        {
            const auto end=getParagraphEnd(paragraph);
            const float spacing=getParagraphSpacing(paragraph);
            const float width=std::max(40.0f,usableWidth-12.0f*getParagraphIndent(paragraph)-
                (getParagraphListId(paragraph)>0?18.0f:0.0f));
            TextStyle defaultStyle;
            defaultStyle.size=paragraphStylePreset(getParagraphTextStyle(paragraph)).size;
            if(plainTextMode) defaultStyle=TextStyle{};
            else if(paragraph<end) defaultStyle=getCharacterStyleAt(paragraph);
            const float emptyHeight=printGlyphMetrics(defaultStyle,"M").lineHeight;
            std::size_t p=paragraph;
            bool needsEmptyLine=true;
            while(p<end)
            {
                const std::size_t start=p;
                std::size_t lastBreak=std::string::npos;
                float lineWidth=0.0f,lineHeight=0.0f,breakHeight=0.0f;
                while(p<end && document[p]!='\v')
                {
                    const auto next=nextUTF8(document,p);
                    const auto glyph=document.substr(p,next-p);
                    const auto metrics=printGlyphMetrics(plainTextMode?TextStyle{}:getCharacterStyleAt(p),glyph);
                    if(p>start && lineWidth+metrics.advance>width)
                    {
                        if(lastBreak!=std::string::npos)
                        {
                            p=lastBreak;
                            lineHeight=breakHeight;
                        }
                        break;
                    }
                    lineWidth+=metrics.advance;
                    lineHeight=std::max(lineHeight,metrics.lineHeight);
                    p=next;
                    if(glyph==" " || glyph=="\t")
                    {
                        lastBreak=p;
                        breakHeight=lineHeight;
                    }
                }
                addLine((lineHeight>0.0f?lineHeight:emptyHeight)*spacing);
                needsEmptyLine=false;
                if(p<end && document[p]=='\v')
                {
                    ++p;
                    needsEmptyLine=true;
                }
            }
            if(needsEmptyLine && !(paragraph==end && end<document.size() && document[end]=='\f'))
                addLine(emptyHeight*spacing);
            if(end>=document.size()) break;
            if(document[end]=='\f')
            {
                ++pages;
                usedHeight=0.0f;
            }
            paragraph=end+1;
        }
        documentPagesDirty=false;
        return pages;
    }

    void drawInfoBars()
    {
        const std::time_t now=std::time(nullptr);
        std::tm localTime{};

        std::tm* current=std::localtime(&now);

        if(current)
            localTime=*current;

        char clock[16]="--:--";

        std::strftime(
            clock,sizeof(clock),"%H:%M",&localTime
        );

        const u64 nowMs=osGetTime();
        static u64 batteryPoll=0;
        static u8 batteryLevel=0;
        static bool batteryAvailable=false;
        if(!batteryPoll || nowMs-batteryPoll>=1000)
        {
            batteryAvailable=R_SUCCEEDED(PTMU_GetBatteryLevel(&batteryLevel));
            batteryPoll=nowMs;
        }

        char batteryText[12];
        if(batteryAvailable)
        {
            const int batteryPercent=std::min(100,static_cast<int>(batteryLevel)*20);
            std::snprintf(batteryText,sizeof(batteryText),"%d",batteryPercent);
        }
        else std::snprintf(batteryText,sizeof(batteryText),"--");

        // La barra superior gana altura para alojar tipografía legible.
        // Both bands are enlarged outside the document viewport.
        C2D_DrawRectSolid(0,0,0.92f,400,20,theme().field);
        C2D_DrawRectSolid(0,224,0.92f,400,16,theme().field);
        C2D_DrawRectSolid(0,0,0.93f,400,1,theme().infoBorder);
        C2D_DrawRectSolid(0,19,0.93f,400,1,theme().infoBorder);
        C2D_DrawRectSolid(0,0,0.93f,1,20,theme().infoBorder);
        C2D_DrawRectSolid(399,0,0.93f,1,20,theme().infoBorder);
        C2D_DrawRectSolid(0,224,0.93f,400,1,theme().infoBorder);
        C2D_DrawRectSolid(0,239,0.93f,400,1,theme().infoBorder);
        C2D_DrawRectSolid(0,224,0.93f,1,16,theme().infoBorder);
        C2D_DrawRectSolid(399,224,0.93f,1,16,theme().infoBorder);

        // Batería monocroma: dos superficies negras planas, sin contorno,
        // brillos, sombreado ni capas de profundidad.
        const float bx=5.0f,by=3.0f,bw=25.0f,bh=14.0f;
        const u32 batteryBlack=themed(C2D_Color32(0,0,0,255),theme().ink);
        C2D_DrawRectSolid(bx,by,0.965f,bw,bh,batteryBlack);
        C2D_DrawRectSolid(bx+bw,by+4.0f,0.965f,3.0f,6.0f,batteryBlack);
        // Cifras blancas, centradas y reforzadas para que se lean en la 3DS pequeña.
        drawCenteredTextInRect(batteryText,bx+0.5f,by+0.5f,bw-1.0f,bh-1.0f,0.42f,themed(COLOR_BLANCO,theme().canvas),0.98f);
        drawCenteredTextInRect(batteryText,bx+0.8f,by+0.5f,bw-1.0f,bh-1.0f,0.42f,themed(COLOR_BLANCO,theme().canvas),0.981f);

        static std::string timestampPath;
        static u64 timestampPoll=0;
        static std::time_t cachedTimestamp=0;
        if(timestampPath!=currentFilePath || !timestampPoll || nowMs-timestampPoll>=1000)
        {
            timestampPath=currentFilePath;
            cachedTimestamp=currentFilePath.empty()?0:readDocumentTimestamp(currentFilePath);
            timestampPoll=nowMs;
        }
        const std::time_t fileModifiedTime=currentFilePath.empty()?lastModified:cachedTimestamp;
        std::tm modifiedTime{};
        std::tm* modifiedLocal=std::localtime(&fileModifiedTime);
        if(modifiedLocal) modifiedTime=*modifiedLocal;
        char modifiedStamp[24]="--/--/-- --:--";
        if(fileModifiedTime>0)
            std::strftime(modifiedStamp,sizeof(modifiedStamp),mainMenuEnglish?"%m/%d/%y %H:%M":"%d/%m/%y %H:%M",&modifiedTime);

        C2D_Text modifiedStampText,separatorText;
        C2D_TextParse(&modifiedStampText,textBuffer,modifiedStamp);
        C2D_TextOptimize(&modifiedStampText);
        C2D_TextParse(&separatorText,textBuffer,"-");
        C2D_TextOptimize(&separatorText);
        float modifiedStampWidth=0.0f,separatorWidth=0.0f;
        C2D_TextGetDimensions(&modifiedStampText,0.46f,0.46f,&modifiedStampWidth,nullptr);
        C2D_TextGetDimensions(&separatorText,0.46f,0.46f,&separatorWidth,nullptr);

        std::string documentName=uiText("Sin título");
        if(!currentFilePath.empty())
        {
            const std::size_t slash=currentFilePath.find_last_of('/');
            const std::string fullName=currentFilePath.substr(slash==std::string::npos?0:slash+1);
            const std::size_t extensionStart=fullName.find_last_of('.');
            const std::string extension=(extensionStart!=std::string::npos && extensionStart>0)
                ? fullName.substr(extensionStart) : std::string{};
            std::string stem=(extension.empty()?fullName:fullName.substr(0,extensionStart));
            const float infoAvailableWidth=309.0f;
            const float infoGap=8.0f;
            const float maxNameWidth=std::max(24.0f,
                infoAvailableWidth-2.0f*infoGap-separatorWidth-modifiedStampWidth);
            std::string candidate=fullName;
            const std::string modifiedSuffix=documentModified?" *":"";
            while(measureTextWidthAtScale(candidate+modifiedSuffix,0.46f)>maxNameWidth && !stem.empty())
            {
                stem.erase(previousUTF8(stem,stem.size()));
                candidate=stem+"[…]"+extension;
            }
            if(candidate!=fullName && candidate.find("[…]")==std::string::npos)
                candidate=stem+"[…]"+extension;
            documentName=candidate;
        }
        if(documentModified) documentName+=" *";

        C2D_Text documentNameText;
        C2D_TextParse(&documentNameText,textBuffer,documentName.c_str());
        C2D_TextOptimize(&documentNameText);
        float documentNameWidth=0.0f;
        C2D_TextGetDimensions(&documentNameText,0.46f,0.46f,&documentNameWidth,nullptr);
        const float infoGap=8.0f;
        const float totalInfoWidth=documentNameWidth+infoGap+separatorWidth+infoGap+modifiedStampWidth;
        const float infoStart=37.0f+(309.0f-totalInfoWidth)*0.5f;
        // Nombre y fecha comparten tamaño; el guión y los espacios evitan que se junten.
        drawCenteredTextInRect(documentName.c_str(),infoStart,0.0f,documentNameWidth+0.5f,20.0f,0.46f,theme().ink,0.98f);
        drawCenteredTextInRect(documentName.c_str(),infoStart+0.35f,0.0f,documentNameWidth+0.5f,20.0f,0.46f,theme().ink,0.981f);
        drawCenteredTextInRect("-",infoStart+documentNameWidth+infoGap,0.0f,separatorWidth,20.0f,0.46f,theme().ink,0.98f);
        drawCenteredTextInRect(modifiedStamp,infoStart+documentNameWidth+infoGap+separatorWidth+infoGap,0.0f,modifiedStampWidth,20.0f,0.46f,theme().ink,0.98f);

        // Hora de sistema ampliada para mejorar su lectura en la 3DS original.
        drawCenteredTextInRect(clock,351.0f,0.0f,47.0f,20.0f,0.52f,theme().ink,0.98f);

        static std::size_t words=0,characters=0;
        if(documentCountsDirty)
        {
            countDocumentWordsAndCharacters(words,characters);
            documentCountsDirty=false;
        }

        const std::size_t pages=countA4Pages();

        char wordText[32];
        char characterText[32];
        char pageText[24];

        std::snprintf(
            wordText,sizeof(wordText),mainMenuEnglish?"Words: %lu":"Palabras: %lu",
            static_cast<unsigned long>(words)
        );

        std::snprintf(
            characterText,sizeof(characterText),mainMenuEnglish?"Characters: %lu":"Caracteres: %lu",
            static_cast<unsigned long>(characters)
        );

        std::snprintf(
            pageText,sizeof(pageText),mainMenuEnglish?"Pages: %lu":"Páginas: %lu",
            static_cast<unsigned long>(pages)
        );

        const auto stat=[&](const char* label,float x,float w)
        {
            const float scale=0.42f*std::min(1.0f,(w-8)/std::max(1.0f,measureTextWidthAtScale(label,0.42f)));
            drawCenteredTextInRect(label,x,224,w,16,scale,theme().ink,0.98f);
        };
        stat(wordText,0,132); stat(characterText,132,146); stat(pageText,278,122);
    }


    // One transient notice, shared by the existing left-slide confirmation layer.
    enum class NoticeKind { Ordinary, MissingSD, WriteError, Protected, Invalid };
    void showNotice(const char* message,NoticeKind kind=NoticeKind::Ordinary)
    {
        fileBrowserMessage=message;
        if(automaticSaveInProgress) return;
        noticeMessage=message;
        saveSuccessNotice=false;
        noticeOpen=true;
        noticeStart=osGetTime();
        confirmSlide.set(true,noticeStart,NOTICE_SLIDE_IN_MS);

        if(kind==NoticeKind::Protected) showClipboardFeedback(ClipboardFeedback::Locked);
        if(kind==NoticeKind::WriteError || kind==NoticeKind::Protected || kind==NoticeKind::Invalid)
            pulseNotificationLed(true);
    }
    void showSaveSuccess()
    {
        showNotice("Documento guardado");
        saveSuccessNotice=true;
        showClipboardFeedback(ClipboardFeedback::DocumentSaved);
    }
    bool sdCardDetected()
    {
        bool detected=false;
        if(R_SUCCEEDED(FSUSER_IsSdmcDetected(&detected))) return detected;
        struct stat st{};
        return stat("sdmc:/",&st)==0;
    }
    void pollSdCard(u64 now)
    {
        if(lastSdProbe && now-lastSdProbe<SD_PROBE_MS) return;
        lastSdProbe=now;
        const bool missing=!sdCardDetected();
        if(missing && (!sdMissing || now-lastSdPulse>=SD_LED_INTERVAL_MS))
        {
            pulseNotificationLed(true);
            lastSdPulse=now;
        }
        if(missing && !sdMissing && !noticeOpen && !confirmationAction && !manualOpen && !aboutOpen)
            showNotice("Error: tarjeta SD no disponible",NoticeKind::MissingSD);
        sdMissing=missing;
    }
    void reportFileError(const char* message,NoticeKind kind=NoticeKind::Ordinary)
    {
        if(!sdCardDetected())
        {
            const u64 now=osGetTime();
            if(!sdMissing || now-lastSdPulse>=SD_LED_INTERVAL_MS)
            { pulseNotificationLed(true); lastSdPulse=now; }
            sdMissing=true; lastSdProbe=now;
            showNotice("Error: tarjeta SD no disponible",NoticeKind::MissingSD);
        }
        else showNotice(message,kind);
    }

    void resetDocumentForNewFile();

    std::string rtfEscapeText(const std::string& input)
    {
        std::string out;
        for(std::size_t i=0;i<input.size();)
        {
            const unsigned char c=static_cast<unsigned char>(input[i]);
            if(c<0x80)
            {
                if(c=='\\' || c=='{' || c=='}') { out.push_back('\\'); out.push_back(static_cast<char>(c)); }
                else if(c=='\n') out+="\\par\n";
                else if(c=='\v') out+="\\line ";
                else if(c=='\f') out+="\\page ";
                else if(c=='\t') out+="\\tab ";
                else out.push_back(static_cast<char>(c));
                ++i;
                continue;
            }
            std::uint32_t cp=0; std::size_t n=1;
            if((c&0xE0)==0xC0 && i+1<input.size()) { cp=((c&0x1F)<<6)|(static_cast<unsigned char>(input[i+1])&0x3F); n=2; }
            else if((c&0xF0)==0xE0 && i+2<input.size()) { cp=((c&0x0F)<<12)|((static_cast<unsigned char>(input[i+1])&0x3F)<<6)|(static_cast<unsigned char>(input[i+2])&0x3F); n=3; }
            else if((c&0xF8)==0xF0 && i+3<input.size()) { cp=((c&7)<<18)|((static_cast<unsigned char>(input[i+1])&0x3F)<<12)|((static_cast<unsigned char>(input[i+2])&0x3F)<<6)|(static_cast<unsigned char>(input[i+3])&0x3F); n=4; }
            if(cp<=0xFFFF) out+="\\u"+std::to_string(static_cast<int>(static_cast<std::int16_t>(cp)))+"?";
            else
            {
                cp-=0x10000;
                const int hi=static_cast<int>(0xD800+(cp>>10));
                const int lo=static_cast<int>(0xDC00+(cp&0x3FF));
                out+="\\u"+std::to_string(static_cast<int>(static_cast<std::int16_t>(hi)))+"?\\u"+std::to_string(static_cast<int>(static_cast<std::int16_t>(lo)))+"?";
            }
            i+=n;
        }
        return out;
    }

    void appendUtf8(std::string& out,std::uint32_t cp)
    {
        if(cp<=0x7F) out.push_back(static_cast<char>(cp));
        else if(cp<=0x7FF) { out.push_back(static_cast<char>(0xC0|(cp>>6))); out.push_back(static_cast<char>(0x80|(cp&0x3F))); }
        else if(cp<=0xFFFF) { out.push_back(static_cast<char>(0xE0|(cp>>12))); out.push_back(static_cast<char>(0x80|((cp>>6)&0x3F))); out.push_back(static_cast<char>(0x80|(cp&0x3F))); }
        else { out.push_back(static_cast<char>(0xF0|(cp>>18))); out.push_back(static_cast<char>(0x80|((cp>>12)&0x3F))); out.push_back(static_cast<char>(0x80|((cp>>6)&0x3F))); out.push_back(static_cast<char>(0x80|(cp&0x3F))); }
    }

    std::vector<u32> collectRtfColors()
    {
        std::vector<u32> colors={COLOR_CARBON,COLOR_BLANCO};
        auto add=[&](u32 c){ if(std::find(colors.begin(),colors.end(),c)==colors.end()) colors.push_back(c); };
        add(typingTextColor); add(typingBackgroundColor);
        for(const auto& e:characterStyles) { add(e.second.color); add(e.second.background); }
        return colors;
    }

    int rtfColorIndex(const std::vector<u32>& colors,u32 color)
    {
        auto it=std::find(colors.begin(),colors.end(),color);
        return it==colors.end()?0:static_cast<int>(it-colors.begin())+1;
    }

    bool buildRtfDocument(std::string& out)
    {
        std::map<std::size_t,int> rtfParagraphOverrides;
        std::vector<int> rtfListStyles;
        int previousId=0,currentOverride=0;
        for(std::size_t p=0;p<=document.size();)
        {
            const int id=getParagraphListId(p);
            if(id>0)
            {
                if(id!=previousId)
                {
                    rtfListStyles.push_back(listStyleOf(id));
                    currentOverride=static_cast<int>(rtfListStyles.size());
                }
                rtfParagraphOverrides[p]=currentOverride;
            }
            previousId=id;
            const auto end=getParagraphEnd(p);
            if(end>=document.size()) break;
            p=end+1;
        }
        const auto colors=collectRtfColors();
        out="{\\rtf1\\ansi\\ansicpg1252\\deff1\\uc1\\viewkind4\n{\\fonttbl";
        for(int family=0;family<FONT_COUNT;++family)
            out+="{\\f"+std::to_string(family)+(family==FONT_LORA?"\\froman ":(family==FONT_SPECIAL||family==FONT_MONO)?"\\fmodern ":"\\fswiss ")+FONT_RTF_NAMES[family]+";}";
        out+="}\n{\\colortbl;";
        for(u32 c:colors)
        {
            out+="\\red"+std::to_string(c&255);
            out+="\\green"+std::to_string((c>>8)&255);
            out+="\\blue"+std::to_string((c>>16)&255)+";";
        }
        out+="}\n{\\stylesheet";
        for(int id=0;id<PARAGRAPH_STYLE_COUNT;++id)
        {
            const auto& preset=paragraphStylePreset(id);
            out+="{\\s"+std::to_string(id);
            if(id!=0) out+="\\sbasedon0";
            out+="\\snext"+std::to_string(preset.next);
            out+=(preset.alignment==2?"\\qc":"\\ql");
            out+="\\li"+std::to_string(preset.indent*240)+"\\fi0\\sl240\\slmult1\\f1\\fs"+
                std::to_string(static_cast<int>(preset.size*2.0f));
            out+=(preset.bold?"\\b":"\\b0");
            out+=(preset.italic?"\\i":"\\i0");
            out+="\\ulnone";
            if(preset.outline>=0) out+="\\outlinelevel"+std::to_string(preset.outline);
            out+=" "+std::string(preset.rtfName)+";}";
        }
        out+="}\n";
        if(!rtfListStyles.empty())
        {
            static const int nfc[]={0,23,23,0,0,3,4,4,1,2};
            out+="{\\*\\listtable";
            for(int style=1;style<LIST_STYLE_COUNT;++style)
            {
                const std::string id=std::to_string(style);
                out+="{\\list\\listtemplateid"+id+"\\listsimple1{\\listlevel\\levelnfc"+std::to_string(nfc[style])+"\\leveljc0\\levelfollow0\\levelstartat1";
                if(style==1 || style==2)
                    out+=style==1?"{\\leveltext\\'01-;}{\\levelnumbers;}":"{\\leveltext\\'01\\u8226?;}{\\levelnumbers;}";
                else
                    out+=(style==4 || style==7)?"{\\leveltext\\'02\\'00);}{\\levelnumbers\\'01;}":"{\\leveltext\\'02\\'00.;}{\\levelnumbers\\'01;}";
                out+="\\fi-360\\li360\\tx360}\\listrestarthdn0\\listid"+id+"}";
            }
            out+="}\n{\\*\\listoverridetable";
            for(std::size_t i=0;i<rtfListStyles.size();++i)
                out+="{\\listoverride\\listid"+std::to_string(rtfListStyles[i])+"\\listoverridecount0\\ls"+std::to_string(i+1)+"}";
            out+="}\n";
        }
        out+="\\pard\\ql\\f0\\fs24 ";
        std::size_t paragraph=0;
        int lastAlign=-1,lastIndent=-1,lastListId=-1; float lastSpacing=-1.0f;
        auto appendParagraphFormat=[&](std::size_t p)
        {
            const int align=getParagraphAlignment(p);
            const int indent=getParagraphIndent(p);
            const float spacing=getParagraphSpacing(p);
            const int internalListId=getParagraphListId(p);
            const auto listOverride=rtfParagraphOverrides.find(p);
            const int styleId=getParagraphTextStyle(p);
            const auto& preset=paragraphStylePreset(styleId);
            out+="\\pard\\s"+std::to_string(styleId)+"\\f1\\fs"+
                 std::to_string(static_cast<int>(preset.size*2.0f))+
                 (preset.bold?"\\b":"\\b0")+(preset.italic?"\\i":"\\i0")+"\\ulnone ";
            out+="\\ls"+std::to_string(listOverride==rtfParagraphOverrides.end()?0:listOverride->second)+"\\ilvl0 ";
            if(align!=lastAlign) { out+=(align==1?"\\qr ":align==2?"\\qc ":align==3?"\\qj ":"\\ql "); lastAlign=align; }
            if(indent!=lastIndent || internalListId!=lastListId)
            {
                out+="\\li"+std::to_string(indent*240+(internalListId>0?360:0))+
                     "\\fi"+std::to_string(internalListId>0?-360:0)+" ";
                lastIndent=indent; lastListId=internalListId;
            }
            if(std::fabs(spacing-lastSpacing)>0.001f) { out+="\\sl"+std::to_string(static_cast<int>(spacing*240.0f))+"\\slmult1 "; lastSpacing=spacing; }
        };
        auto styleIt=characterStyles.cbegin();
        const TextStyle fallbackStyle{boldEnabled,italicEnabled,underlineEnabled,typingFontSize,
                                      typingTextColor,typingBackgroundColor,typingFamily};
        const auto styleAt=[&](std::size_t p)
        {
            if(plainTextMode) return TextStyle{};
            while(styleIt!=characterStyles.cend() && styleIt->first<p) ++styleIt;
            return styleIt!=characterStyles.cend() && styleIt->first==p?styleIt->second:fallbackStyle;
        };
        const auto sameStyle=[](const TextStyle& a,const TextStyle& b)
        {
            return a.bold==b.bold && a.italic==b.italic && a.underline==b.underline &&
                   a.size==b.size && a.family==b.family && a.color==b.color && a.background==b.background;
        };
        for(std::size_t p=0;p<document.size();)
        {
            if(p==paragraph) appendParagraphFormat(p);
            if(document[p]=='\n')
            {
                out+="\\par\n"; ++p; paragraph=p; lastAlign=-1; lastIndent=-1; lastListId=-1; lastSpacing=-1.0f; continue;
            }
            if(document[p]=='\v') { out+="\\line "; ++p; continue; }
            if(document[p]=='\f') { out+="\\page "; ++p; paragraph=p; lastAlign=-1; lastIndent=-1; lastListId=-1; lastSpacing=-1.0f; continue; }
            const TextStyle st=styleAt(p);
            std::size_t q=nextUTF8(document,p);
            while(q<document.size() && !isSeparator(document[q]) && sameStyle(st,styleAt(q)))
                q=nextUTF8(document,q);
            out+="{\\f"+std::to_string(validFamily(st.family))+" ";
            out+=(st.bold?"\\b ":"\\b0 ");
            out+=(st.italic && st.family!=FONT_SPECIAL?"\\i ":"\\i0 ");
            out+=(st.underline?"\\ul ":"\\ulnone ");
            out+="\\fs"+std::to_string(std::max(static_cast<int>(MIN_FONT_SIZE*2.0f),
                std::min(static_cast<int>(MAX_FONT_SIZE*2.0f),static_cast<int>(st.size*2.0f))));
            out+="\\cf"+std::to_string(rtfColorIndex(colors,st.color));
            out+="\\highlight"+std::to_string(rtfColorIndex(colors,st.background))+" ";
            out+=rtfEscapeText(document.substr(p,q-p));
            out+="}";
            p=q;
        }
        if(document.empty())
        {
            if(getParagraphListId(0)>0 || explicitParagraphStyle(0)>=0)
            {
                appendParagraphFormat(0);
            }
        }
        else if(document.back()=='\n' || document.back()=='\f')
        {
            appendParagraphFormat(document.size());
        }
        out+="}";
        return true;
    }

    void appendCp1252(std::string& out,unsigned char value)
    {
        static const std::uint16_t table[32]={
            0x20AC,0x0081,0x201A,0x0192,0x201E,0x2026,0x2020,0x2021,
            0x02C6,0x2030,0x0160,0x2039,0x0152,0x008D,0x017D,0x008F,
            0x0090,0x2018,0x2019,0x201C,0x201D,0x2022,0x2013,0x2014,
            0x02DC,0x2122,0x0161,0x203A,0x0153,0x009D,0x017E,0x0178
        };
        const std::uint32_t cp=(value>=0x80&&value<=0x9F)?table[value-0x80]:value;
        appendUtf8(out,cp);
    }

    std::map<int,int> readRtfListStyles(const std::string& input)
    {
        std::map<int,int> definitions,overrides;
        auto groupEnd=[&](std::size_t start)
        {
            int depth=0;
            for(std::size_t p=start;p<input.size();++p)
            {
                if(input[p]=='\\') { if(p+1<input.size()) ++p; continue; }
                if(input[p]=='{') ++depth;
                else if(input[p]=='}' && --depth==0) return p;
            }
            return input.size();
        };
        auto controlInt=[](const std::string& group,const std::string& word,int fallback)
        {
            const std::string key="\\"+word;
            std::size_t p=0;
            while((p=group.find(key,p))!=std::string::npos)
            {
                p+=key.size();
                if(p<group.size() && (std::isdigit(static_cast<unsigned char>(group[p])) || group[p]=='-'))
                    return std::atoi(group.c_str()+p);
            }
            return fallback;
        };
        auto scan=[&](const std::string& table,const std::string& child,bool definition)
        {
            const auto tableStart=input.find(table);
            if(tableStart==std::string::npos) return;
            const auto end=groupEnd(tableStart);
            std::size_t p=tableStart+table.size();
            while((p=input.find(child,p))!=std::string::npos && p<end)
            {
                const std::size_t childEnd=groupEnd(p);
                if(childEnd>end) break;
                const std::string group=input.substr(p,childEnd-p+1);
                const int id=controlInt(group,"listid",0);
                if(definition && id!=0)
                {
                    const int nfc=controlInt(group,"levelnfc",0);
                    const auto start=group.find("\\leveltext");
                    const auto finish=start==std::string::npos?start:group.find('}',start);
                    const std::string levelText=start==std::string::npos?"":group.substr(start,finish-start);
                    const bool paren=levelText.find(')')!=std::string::npos;
                    int style=3;
                    switch(nfc)
                    {
                        case 23: style=(levelText.find('-')!=std::string::npos ||
                                        levelText.find("\\'2d")!=std::string::npos ||
                                        levelText.find("\\'96")!=std::string::npos)?1:2; break;
                        case 0: style=paren?4:3; break;
                        case 1: style=8; break;
                        case 2: style=9; break;
                        case 3: style=5; break;
                        case 4: style=paren?7:6; break;
                    }
                    definitions[id]=style;
                }
                else if(!definition)
                {
                    const int ls=controlInt(group,"ls",0);
                    const auto it=definitions.find(id);
                    if(ls>0) overrides[ls]=it==definitions.end()?3:it->second;
                }
                p=childEnd+1;
            }
        };
        scan("{\\*\\listtable","{\\list\\",true);
        scan("{\\*\\listoverridetable","{\\listoverride\\",false);
        return overrides;
    }

    std::map<int,int> readRtfParagraphStyleIds(const std::string& input)
    {
        std::map<int,int> result;
        const auto begin=input.find("{\\stylesheet");
        if(begin==std::string::npos) return result;
        int depth=1;
        std::size_t child=std::string::npos;
        for(std::size_t p=begin+12;p<input.size() && depth>0;++p)
        {
            if(input[p]=='\\') { if(p+1<input.size()) ++p; continue; }
            if(input[p]=='{')
            {
                if(depth==1) child=p;
                ++depth;
            }
            else if(input[p]=='}')
            {
                --depth;
                if(depth!=1 || child==std::string::npos) continue;
                const std::string group=input.substr(child,p-child+1);
                child=std::string::npos;
                std::size_t tag=group.find("\\s");
                while(tag!=std::string::npos && (tag+2>=group.size() ||
                    !std::isdigit(static_cast<unsigned char>(group[tag+2]))))
                    tag=group.find("\\s",tag+2);
                if(tag==std::string::npos) continue;
                const int number=std::atoi(group.c_str()+tag+2);
                const auto semicolon=group.rfind(';');
                if(semicolon==std::string::npos) continue;
                std::string name=group.substr(0,semicolon);
                while(!name.empty() && std::isspace(static_cast<unsigned char>(name.back()))) name.pop_back();
                for(int id=0;id<PARAGRAPH_STYLE_COUNT;++id)
                {
                    const auto& preset=paragraphStylePreset(id);
                    for(const char* label:{preset.rtfName,preset.label})
                    {
                        const std::string candidate=label;
                        if(name.size()>=candidate.size() &&
                            name.compare(name.size()-candidate.size(),candidate.size(),candidate)==0 &&
                            (name.size()==candidate.size() || std::isspace(static_cast<unsigned char>(name[name.size()-candidate.size()-1]))))
                            result[number]=id;
                    }
                }
            }
        }
        return result;
    }

    std::map<int,int> readRtfFontFamilies(const std::string& input)
    {
        std::map<int,int> result;
        const auto begin=input.find("{\\fonttbl");
        if(begin==std::string::npos) return result;
        int depth=1;
        for(std::size_t p=begin+9;p<input.size() && depth>0;)
        {
            if(input[p]=='{') { ++depth; ++p; continue; }
            if(input[p]=='}') { --depth; ++p; continue; }
            if(input.compare(p,2,"\\f")==0 && p+2<input.size() && std::isdigit(static_cast<unsigned char>(input[p+2])))
            {
                const int n=std::atoi(input.c_str()+p+2);
                const auto end=input.find(';',p+2);
                if(end==std::string::npos) break;
                const std::string entry=input.substr(p,end-p);
                int family=FONT_LIBERATION;
                for(int i=1;i<FONT_COUNT;++i)
                    if(entry.find(FONT_RTF_NAMES[i])!=std::string::npos) family=i;
                result[n]=family; p=end+1; continue;
            }
            ++p;
        }
        return result;
    }

    bool parseRtfDocument(const std::string& input,std::string& out,
                          std::map<std::size_t,TextStyle>& styles,
                          std::map<std::size_t,int>& indents,
                          std::map<std::size_t,int>& alignments,
                          std::map<std::size_t,float>& spacings,
                          std::map<std::size_t,int>& listIds,
                          std::map<std::size_t,int>& textStyleIds,
                          std::size_t previewLimit=0,bool truncatedInput=false)
    {
        const std::size_t bom=input.compare(0,3,"\xef\xbb\xbf")==0?3:0;
        const auto header=input.find_first_not_of(" \r\n\t",bom);
        if(header==std::string::npos || input.compare(header,5,"{\\rtf")!=0) return false;
        const auto importedListStyles=readRtfListStyles(input);
        const auto importedTextStyles=readRtfParagraphStyleIds(input);
        const auto importedFontFamilies=readRtfFontFamilies(input);
        // Los RTF de Laura anteriores a los estilos invertían qc/qr al escribir.
        // Reconocer su cabecera propia para conservar la apariencia al reabrirlos.
        const bool legacyLauraAlignment=input.compare(0,
            sizeof("{\\rtf1\\ansi\\ansicpg1252\\deff0\\uc1\\viewkind4\n{\\colortbl;")-1,
            "{\\rtf1\\ansi\\ansicpg1252\\deff0\\uc1\\viewkind4\n{\\colortbl;")==0 &&
            importedTextStyles.empty();
        std::map<int,int> importedListIds;
        std::vector<u32> colors;
        const std::size_t ct=input.find("{\\colortbl");
        if(ct!=std::string::npos)
        {
            const std::size_t ce=input.find('}',ct);
            if(ce!=std::string::npos)
            {
                std::size_t q=ct;
                while((q=input.find("\\red",q))!=std::string::npos && q<ce)
                {
                    q+=4; int r=std::atoi(input.c_str()+q);
                    const auto gpos=input.find("\\green",q); if(gpos==std::string::npos||gpos>ce) break;
                    int g=std::atoi(input.c_str()+gpos+6);
                    const auto bpos=input.find("\\blue",gpos); if(bpos==std::string::npos||bpos>ce) break;
                    int b=std::atoi(input.c_str()+bpos+5);
                    colors.push_back(C2D_Color32(r,g,b,255)); q=bpos+5;
                }
            }
        }
        struct State { TextStyle style; int align=0; int indent=0; float spacing=1.0f; int listId=0; int paragraphStyle=-1; int uc=1; bool skip=false; };
        int defaultFamily=FONT_LIBERATION;
        State st; std::vector<State> stack; out.clear(); styles.clear(); indents.clear(); alignments.clear(); spacings.clear(); listIds.clear(); textStyleIds.clear();
        indents[0]=0; alignments[0]=0; spacings[0]=1.0f;
        auto recordParagraphFormat=[&]()
        {
            indents[out.size()]=st.indent;
            alignments[out.size()]=st.align;
            spacings[out.size()]=st.spacing;
            if(st.listId>0) listIds[out.size()]=st.listId;
            else listIds.erase(out.size());
            const std::size_t separator=out.find_last_of("\n\f");
            const std::size_t start=separator==std::string::npos?0:separator+1;
            if(st.paragraphStyle>=0) textStyleIds[start]=st.paragraphStyle;
            else textStyleIds.erase(start);
        };
        int fallback=0;
        for(std::size_t i=header;i<input.size();)
        {
            if(previewLimit && out.size()>=previewLimit) return true;
            if(out.size()>MAX_DECODED_DOCUMENT_BYTES || stack.size()>256) return false;
            char c=input[i++];
            if(c=='{') { stack.push_back(st); continue; }
            if(c=='}') { if(stack.empty()) return false; st=stack.back(); stack.pop_back(); continue; }
            if(st.skip)
            {
                if(c=='\\' && i<input.size() && (input[i]=='{' || input[i]=='}' || input[i]=='\\')) ++i;
                continue;
            }
            if(c!='\\') { if(c=='\r'||c=='\n') continue; const std::size_t pos=out.size(); out.push_back(c); styles[pos]=st.style; continue; }
            if(i>=input.size()) break;
            char sym=input[i++];
            if(sym=='\\'||sym=='{'||sym=='}') { const std::size_t pos=out.size(); out.push_back(sym); styles[pos]=st.style; continue; }
            if(sym=='\'')
            {
                if(i+1<input.size())
                {
                    char hex[3]={input[i],input[i+1],0}; i+=2;
                    const unsigned char v=static_cast<unsigned char>(std::strtoul(hex,nullptr,16));
                    const std::size_t pos=out.size(); appendCp1252(out,v); styles[pos]=st.style;
                }
                continue;
            }
            if(!std::isalpha(static_cast<unsigned char>(sym)))
            {
                if(sym=='~') { const std::size_t pos=out.size(); out.push_back(' '); styles[pos]=st.style; }
                else if(sym=='-'||sym=='_') { const std::size_t pos=out.size(); out.push_back('-'); styles[pos]=st.style; }
                continue;
            }
            std::string word(1,sym);
            while(i<input.size() && std::isalpha(static_cast<unsigned char>(input[i]))) word.push_back(input[i++]);
            bool negative=false; if(i<input.size()&&input[i]=='-') { negative=true; ++i; }
            int number=0; bool hasNumber=false;
            while(i<input.size()&&std::isdigit(static_cast<unsigned char>(input[i]))) { hasNumber=true; number=number*10+(input[i++]-'0'); }
            if(negative) number=-number;
            if(i<input.size()&&input[i]==' ') ++i;
            if(word=="fonttbl"||word=="stylesheet"||word=="info"||word=="generator"||word=="colortbl"||word=="listtable"||word=="listoverridetable"||word=="listtext"||word=="pntext"||word=="pict"||word=="object"||word=="header"||word=="footer") { st.skip=true; continue; }
            if(word=="pard") { st.align=0; st.indent=0; st.spacing=1.0f; st.listId=0; st.paragraphStyle=-1; recordParagraphFormat(); }
            else if(word=="s"&&hasNumber)
            {
                const auto style=importedTextStyles.find(number);
                st.paragraphStyle=style==importedTextStyles.end()?-1:style->second;
                if(st.paragraphStyle>=0)
                {
                    const auto& preset=paragraphStylePreset(st.paragraphStyle);
                    st.style.size=preset.size;
                    st.style.bold=preset.bold;
                    st.style.italic=preset.italic;
                    st.style.underline=false;
                    st.align=preset.alignment;
                    st.indent=preset.indent;
                    st.spacing=1.0f;
                }
                recordParagraphFormat();
            }
            else if(word=="deff" && hasNumber)
            {
                const auto f=importedFontFamilies.find(number);
                defaultFamily=f==importedFontFamilies.end()?FONT_LIBERATION:f->second;
                st.style.family=defaultFamily;
            }
            else if(word=="plain") { st.style=TextStyle{}; st.style.family=defaultFamily; }
            else if(word=="f" && hasNumber)
            {
                const auto f=importedFontFamilies.find(number);
                st.style.family=f==importedFontFamilies.end()?FONT_LIBERATION:f->second;
            }
            else if(word=="b") st.style.bold=!hasNumber||number!=0;
            else if(word=="i") st.style.italic=!hasNumber||number!=0;
            else if(word=="ul") st.style.underline=true;
            else if(word=="ulnone") st.style.underline=false;
            else if(word=="fs"&&hasNumber) st.style.size=std::max(MIN_FONT_SIZE,std::min(MAX_FONT_SIZE,number/2.0f));
            else if(word=="cf"&&hasNumber) st.style.color=(number>0&&static_cast<std::size_t>(number)<=colors.size())?colors[number-1]:COLOR_CARBON;
            else if(word=="highlight"&&hasNumber) st.style.background=(number>0&&static_cast<std::size_t>(number)<=colors.size())?colors[number-1]:COLOR_BLANCO;
            else if(word=="ql") { st.align=0; recordParagraphFormat(); }
            else if(word=="qc") { st.align=legacyLauraAlignment?1:2; recordParagraphFormat(); }
            else if(word=="qr") { st.align=legacyLauraAlignment?2:1; recordParagraphFormat(); }
            else if(word=="qj") { st.align=3; recordParagraphFormat(); }
            else if(word=="li"&&hasNumber) { const int manualIndent=number-(st.listId>0?360:0); st.indent=std::max(0,std::min(MAX_INDENT_LEVEL,manualIndent/240)); recordParagraphFormat(); }
            else if(word=="ls"&&hasNumber)
            {
                st.listId=0;
                if(number>0)
                {
                    auto it=importedListIds.find(number);
                    if(it==importedListIds.end())
                    {
                        const auto style=importedListStyles.find(number);
                        const int value=(static_cast<int>(importedListIds.size())+1)*LIST_ID_BASE+
                            (style==importedListStyles.end()?3:style->second);
                        it=importedListIds.emplace(number,value).first;
                    }
                    st.listId=it->second;
                }
                recordParagraphFormat();
            }
            else if(word=="sl"&&hasNumber) { st.spacing=std::max(0.5f,std::min(3.0f,std::fabs(number/240.0f))); recordParagraphFormat(); }
            else if(word=="uc"&&hasNumber) st.uc=std::max(0,std::min(8,number));
            else if(word=="u"&&hasNumber)
            {
                int signedValue=number; if(signedValue<0) signedValue+=65536;
                std::uint32_t cp=static_cast<std::uint32_t>(signedValue);
                bool consumedSurrogateFallback=false;
                if(cp>=0xD800&&cp<=0xDBFF&&i<input.size()&&input[i]=='?')
                {
                    ++i;
                    consumedSurrogateFallback=true;
                    if(i+2<input.size()&&input.compare(i,2,"\\u")==0)
                    {
                        i+=2;
                        bool lowNegative=false;
                        if(i<input.size()&&input[i]=='-') { lowNegative=true; ++i; }
                        int low=0;
                        while(i<input.size()&&std::isdigit(static_cast<unsigned char>(input[i]))) low=low*10+(input[i++]-'0');
                        if(lowNegative) low=-low;
                        if(i<input.size()&&input[i]=='?') ++i;
                        const std::uint32_t lo=static_cast<std::uint32_t>(low<0?low+65536:low);
                        if(lo>=0xDC00&&lo<=0xDFFF) cp=0x10000+((cp-0xD800)<<10)+(lo-0xDC00);
                    }
                    fallback=0;
                }
                const std::size_t pos=out.size(); appendUtf8(out,cp); styles[pos]=st.style;
                fallback=consumedSurrogateFallback?0:st.uc;
            }
            else if(word=="par"||word=="line"||word=="page"||word=="tab")
            {
                const std::size_t pos=out.size();
                if(word=="par") { out.push_back('\n'); indents[pos+1]=st.indent; alignments[pos+1]=st.align; spacings[pos+1]=st.spacing; if(st.listId>0) listIds[pos+1]=st.listId; else listIds.erase(pos+1); if(st.paragraphStyle>=0) textStyleIds[pos+1]=st.paragraphStyle; else textStyleIds.erase(pos+1); }
                else if(word=="line") out.push_back('\v');
                else if(word=="page") { out.push_back('\f'); indents[pos+1]=st.indent; alignments[pos+1]=st.align; spacings[pos+1]=st.spacing; if(st.listId>0) listIds[pos+1]=st.listId; else listIds.erase(pos+1); if(st.paragraphStyle>=0) textStyleIds[pos+1]=st.paragraphStyle; else textStyleIds.erase(pos+1); }
                else { out.push_back('\t'); styles[pos]=st.style; }
            }
            if(fallback>0 && i<input.size() && input[i]!='\\') { ++i; --fallback; }
        }
        if((!stack.empty() && !(previewLimit && truncatedInput)) || out.size()>MAX_DECODED_DOCUMENT_BYTES) return false;
        for(auto& e:styles)
            if(e.second.family==FONT_SPECIAL) e.second.italic=false;
        return true;
    }

    bool ensureDocumentDirectory()
    {
        mkdir("sdmc:/3ds",0777);
        mkdir(DOCUMENT_DIRECTORY,0777);
        struct stat st;
        return stat(DOCUMENT_DIRECTORY,&st)==0 && S_ISDIR(st.st_mode);
    }

    bool ensureLicenseFile()
    {
        if(!ensureDocumentDirectory()) return false;

        const char* licensePath="sdmc:/3ds/Laura/LICENSE.RTF";

        static const char licenseRtf[]=R"LAURARTF({\rtf1\ansi\ansicpg1252\deff0\uc1{\fonttbl{\f0\fswiss Arial;}}\viewkind4\pard\f0\fs22
\pard\sa120\b LICENCIA LAURA\b0\par
\pard\sa120\b LICENCIA DE USO NO COMERCIAL Y REDISTRIBUCI\u211?N SIN MODIFICACIONES\b0\par
\pard\sa140\par
\pard\sa100 Copyright (c) 2026 Fabi\u225?n Contreras. Todos los derechos reservados, salvo los permisos expresamente concedidos en esta licencia.\par
\pard\sa140\par
\pard\sa120\b 1. PERMISOS\b0\par
\pard\sa140\par
\pard\sa100 Se permite descargar, instalar, utilizar, copiar y redistribuir Laura, tanto en su c\u243?digo fuente como en sus versiones compiladas, siempre que cada copia redistribuida se mantenga \u237?ntegra y sin modificaciones y conserve los avisos de autor\u237?a y el texto de esta licencia.\par
\pard\sa140\par
\pard\sa100 Se permite examinar, estudiar y modificar el c\u243?digo fuente de Laura exclusivamente para uso personal y privado. Las modificaciones realizadas bajo este permiso deber\u225?n permanecer en el \u225?mbito privado de quien las efect\u250?e.\par
\pard\sa140\par
\pard\sa120\b 2. RESTRICCIONES DE MODIFICACI\u211?N Y DISTRIBUCI\u211?N\b0\par
\pard\sa140\par
\pard\sa100 No se permite publicar, distribuir, sublicenciar, compartir ni poner a disposici\u243?n de terceros versiones modificadas de Laura, ya sea en forma de c\u243?digo fuente, archivos compilados, adaptaciones o trabajos derivados.\par
\pard\sa140\par
\pard\sa100 La autorizaci\u243?n para modificar el programa no incluye autorizaci\u243?n para distribuir las modificaciones ni para permitir que terceros accedan a ellas.\par
\pard\sa140\par
\pard\sa120\b 3. PROHIBICI\u211?N DE USO COMERCIAL\b0\par
\pard\sa140\par
\pard\sa100 Queda prohibido todo uso comercial de Laura, tanto en su versi\u243?n original como en cualquier modificaci\u243?n realizada para uso privado.\par
\pard\sa140\par
\pard\sa100 Esta prohibici\u243?n comprende, entre otras actividades:\par
\pard\sa100 \u8226? Vender el programa o cualquiera de sus copias.\par
\pard\sa100 \u8226? Cobrar por su descarga, distribuci\u243?n, instalaci\u243?n, acceso, soporte o utilizaci\u243?n.\par
\pard\sa100 \u8226? Incluirlo o integrarlo en productos, paquetes o servicios ofrecidos comercialmente.\par
\pard\sa100 \u8226? Utilizarlo para prestar servicios a cambio de una remuneraci\u243?n o para promover una actividad comercial.\par
\pard\sa100 \u8226? Explotarlo con fines de lucro, directa o indirectamente, o permitir que terceros lo hagan.\par
\pard\sa140\par
\pard\sa100 La redistribuci\u243?n gratuita de copias \u237?ntegras y sin modificaciones s\u237? est\u225? permitida, siempre que se respeten todas las dem\u225?s condiciones de esta licencia. La ausencia de cobro no autoriza la distribuci\u243?n de versiones modificadas.\par
\pard\sa140\par
\pard\sa120\b 4. CONSERVACI\u211?N DE LA AUTOR\u205?A Y DE LA LICENCIA\b0\par
\pard\sa140\par
\pard\sa100 Toda copia redistribuida deber\u225? conservar los avisos de derechos de autor, la identificaci\u243?n de la autor\u237?a y el texto \u237?ntegro de esta licencia. No se permite eliminar, alterar ni ocultar dichos avisos.\par
\pard\sa140\par
\pard\sa100 La redistribuci\u243?n no transfiere la titularidad de los derechos de autor ni concede derechos distintos de los expresamente indicados en esta licencia.\par
\pard\sa140\par
\pard\sa120\b 5. COMPONENTES Y MATERIALES DE TERCEROS\b0\par
\pard\sa140\par
\pard\sa100 Esta licencia se aplica \u250?nicamente a los elementos de Laura sobre los que su titular tenga derechos suficientes para conceder estos permisos. Los componentes, bibliotecas, herramientas, tipograf\u237?as y dem\u225?s materiales de terceros mantienen sus propias licencias y condiciones. Nada de esta licencia pretende restringir derechos que sus respectivos titulares hayan concedido bajo otras licencias.\par
\pard\sa140\par
\pard\sa100 Liberation Sans, Liberation Mono y Lora: SIL Open Font License 1.1. Special Elite (Brian J. Bonislawsky / Astigmatic): Apache License 2.0. Las conversiones BCFNT mantienen las licencias originales, sin quedar sujetas a las restricciones propias de Laura. Los textos originales y los avisos de autor\u237?a se reproducen al final del documento.\par
\pard\sa140\par
\pard\sa120\b 6. AUSENCIA DE GARANT\u205?A Y LIMITACI\u211?N DE RESPONSABILIDAD\b0\par
\pard\sa140\par
\pard\sa100 Laura se proporciona \u171?tal cual\u187?, sin garant\u237?as expresas ni impl\u237?citas, en la medida permitida por la legislaci\u243?n aplicable. En la medida permitida por dicha legislaci\u243?n, el titular no ser\u225? responsable por da\u241?os o perjuicios derivados del uso, imposibilidad de uso, modificaci\u243?n o redistribuci\u243?n autorizada del programa.\par
\pard\sa140\par
\pard\sa120\b 7. INCUMPLIMIENTO Y AUTORIZACIONES ADICIONALES\b0\par
\pard\sa140\par
\pard\sa100 Cualquier uso que exceda los permisos concedidos por esta licencia requiere autorizaci\u243?n previa y expresa por escrito del titular de los derechos. Esta posibilidad de autorizaci\u243?n adicional no se extiende al uso comercial, que permanece prohibido de manera absoluta por esta licencia. El incumplimiento de sus condiciones deja sin efecto los permisos concedidos a la persona infractora, sin perjuicio de los derechos y acciones que correspondan conforme a la legislaci\u243?n aplicable.\par
\pard\sa140\par
\pard\sa120\b 8. ACEPTACI\u211?N\b0\par
\pard\sa140\par
\pard\sa100 Al ejercer cualquiera de los permisos concedidos por esta licencia, la persona usuaria acepta quedar sujeta a sus condiciones.\par
\pard\sa140\par
\pard\sa120\b Autor: Fabi\u225?n Contreras\b0\par
\pard\sa120\b Proyecto: Laura \u8212? Procesador de textos para Nintendo 3DS\b0\par
\pard\sa120\b A\u241?o: 2026\b0\par
\pard\sa140\par
\pard\sa100 Esta es una licencia personalizada de disponibilidad de c\u243?digo fuente (source-available). No es una licencia de c\u243?digo abierto aprobada por la Open Source Initiative.\par
\pard\sa140\par
\page
{\pard\sa120\b LAURA LICENSE\b0\par
\pard\sa120\b NON-COMMERCIAL USE AND UNMODIFIED REDISTRIBUTION LICENSE\b0\par
\pard\sa140\par
\pard\sa100 Copyright (c) 2026 Fabi\u225?n Contreras. All rights reserved, except for the permissions expressly granted under this license.\par
\pard\sa140\par
\pard\sa120\b 1. PERMISSIONS\b0\par
\pard\sa140\par
\pard\sa100 Permission is granted to download, install, use, copy, and redistribute Laura, in both source-code and compiled forms, provided that every redistributed copy remains complete and unmodified and retains the copyright notices and the text of this license.\par
\pard\sa140\par
\pard\sa100 Permission is granted to examine, study, and modify Laura's source code exclusively for personal and private use. Modifications made under this permission must remain private to the person who makes them.\par
\pard\sa140\par
\pard\sa120\b 2. RESTRICTIONS ON MODIFICATION AND DISTRIBUTION\b0\par
\pard\sa140\par
\pard\sa100 You may not publish, distribute, sublicense, share, or otherwise make modified versions of Laura available to third parties, whether as source code, compiled files, adaptations, or derivative works.\par
\pard\sa140\par
\pard\sa100 Permission to modify the program does not include permission to distribute those modifications or allow third parties to access them.\par
\pard\sa140\par
\pard\sa120\b 3. PROHIBITION OF COMMERCIAL USE\b0\par
\pard\sa140\par
\pard\sa100 All commercial use of Laura is prohibited, both in its original version and in any modification made for private use.\par
\pard\sa140\par
\pard\sa100 This prohibition includes, among other activities:\par
\pard\sa100 \u8226? Selling the program or any of its copies.\par
\pard\sa100 \u8226? Charging for its download, distribution, installation, access, support, or use.\par
\pard\sa100 \u8226? Including or integrating it into products, packages, or services offered commercially.\par
\pard\sa100 \u8226? Using it to provide services for compensation or to promote a commercial activity.\par
\pard\sa100 \u8226? Exploiting it for profit, directly or indirectly, or allowing third parties to do so.\par
\pard\sa140\par
\pard\sa100 Free redistribution of complete and unmodified copies is permitted, provided that all other conditions of this license are respected. The absence of a charge does not authorize the distribution of modified versions.\par
\pard\sa140\par
\pard\sa120\b 4. PRESERVATION OF AUTHORSHIP AND LICENSE\b0\par
\pard\sa140\par
\pard\sa100 Every redistributed copy must retain the copyright notices, identification of authorship, and the full text of this license. These notices may not be removed, altered, or concealed.\par
\pard\sa140\par
\pard\sa100 Redistribution does not transfer ownership of copyright or grant rights other than those expressly stated in this license.\par
\pard\sa140\par
\pard\sa120\b 5. THIRD-PARTY COMPONENTS AND MATERIALS\b0\par
\pard\sa140\par
\pard\sa100 This license applies only to those elements of Laura for which its rights holder has sufficient rights to grant these permissions. Third-party components, libraries, tools, fonts, and other materials remain subject to their own licenses and terms. Nothing in this license is intended to restrict rights granted by their respective holders under other licenses.\par
\pard\sa140\par
\pard\sa100 Liberation Sans, Liberation Mono and Lora: SIL Open Font License 1.1. Special Elite (Brian J. Bonislawsky / Astigmatic): Apache License 2.0. BCFNT conversions retain their original licenses and are not subject to Laura's own restrictions. Original license texts and copyright notices appear at the end of this document.\par
\pard\sa140\par
\pard\sa120\b 6. DISCLAIMER OF WARRANTY AND LIMITATION OF LIABILITY\b0\par
\pard\sa140\par
\pard\sa100 Laura is provided "as is", without express or implied warranties, to the extent permitted by applicable law. To the extent permitted by that law, the rights holder shall not be liable for damages arising from use, inability to use, modification, or authorized redistribution of the program.\par
\pard\sa140\par
\pard\sa120\b 7. BREACH AND ADDITIONAL AUTHORIZATIONS\b0\par
\pard\sa140\par
\pard\sa100 Any use exceeding the permissions granted by this license requires the rights holder's prior express written authorization. The possibility of additional authorization does not extend to commercial use, which remains absolutely prohibited under this license. A breach of its conditions terminates the permissions granted to the breaching person, without prejudice to any rights and remedies available under applicable law.\par
\pard\sa140\par
\pard\sa120\b 8. ACCEPTANCE\b0\par
\pard\sa140\par
\pard\sa100 By exercising any of the permissions granted under this license, the user agrees to be bound by its terms.\par
\pard\sa140\par
\pard\sa120\b Author: Fabi\u225?n Contreras\b0\par
\pard\sa120\b Project: Laura \u8212? Word Processor for Nintendo 3DS\b0\par
\pard\sa120\b Year: 2026\b0\par
\pard\sa140\par
\pard\sa100 This is a custom source-available license. It is not an open-source license approved by the Open Source Initiative.\par
}
})LAURARTF";
        FILE* file=std::fopen(licensePath,"wb");
        if(!file) return false;

        std::string license(licenseRtf);
        license.pop_back();
        struct FontLicense { const char* title; const char* filename; };
        const FontLicense fontLicenses[]={
            {"Liberation Sans / Liberation Mono - SIL OFL 1.1","Liberation-OFL.txt"},
            {"Lora - SIL OFL 1.1","Lora-OFL.txt"},
            {"Special Elite - Apache 2.0","SpecialElite-Apache.txt"}
        };
        license+="\\page\\pard\\sa120\\b THIRD-PARTY FONT LICENSES / LICENCIAS TIPOGRAFICAS\\b0\\par\n";
        for(const auto& entry:fontLicenses)
        {
            license+="\\pard\\sa120\\b "+rtfEscapeText(entry.title)+"\\b0\\par\n";
            if(std::strcmp(entry.filename,"SpecialElite-Apache.txt")==0)
                license+="\\pard\\sa100 Copyright (c) 2010 by Brian J. Bonislawsky DBA Astigmatic (AOETI). All rights reserved. Available under the Apache 2.0 licence.\\par\n";
            const std::string path=std::string("romfs:/fonts/credits/")+entry.filename;
            FILE* source=std::fopen(path.c_str(),"rb");
            if(source)
            {
                std::string contents; char buf[1024]; std::size_t n;
                while((n=std::fread(buf,1,sizeof(buf),source))>0) contents.append(buf,n);
                std::fclose(source);
                contents.erase(std::remove(contents.begin(),contents.end(),'\r'),contents.end());
                license+="\\pard\\sa40 "+rtfEscapeText(contents)+"\\par\n";
            }
            else license+="\\pard Original license not available in this build / Licencia original no disponible en esta compilacion.\\par\n";
            license+="\\pard\\sa120\\par\n";
        }
        license+="}";
        const std::size_t size=license.size();
        const std::size_t written=std::fwrite(license.data(),1,size,file);
        const int closeResult=std::fclose(file);
        if(written!=size || closeResult!=0)
        {
            std::remove(licensePath);
            return false;
        }
        return true;
    }

    // Only regular RTF files directly inside Laura are eligible. FAT has no symlinks.
    bool safeBrowserName(const std::string& name)
    {
        if(name.size()<=4 || name.size()>255 || name.front()=='.') return false;
        for(unsigned char ch:name)
            if(ch<32 || ch==127 || ch=='/' || ch=='\\' || ch==':' ||
               ch=='*' || ch=='?' || ch=='"' || ch=='<' || ch=='>' || ch=='|') return false;
        std::string ext=name.substr(name.size()-4);
        std::transform(ext.begin(),ext.end(),ext.begin(),[](unsigned char c){return static_cast<char>(std::tolower(c));});
        return ext==".rtf" || ext==".txt";
    }
    bool isPlainPath(const std::string& path)
    {
        if(path.size()<4) return false;
        std::string ext=path.substr(path.size()-4);
        std::transform(ext.begin(),ext.end(),ext.begin(),[](unsigned char c){return static_cast<char>(std::tolower(c));});
        return ext==".txt";
    }
    bool scopedDocumentPath(const std::string& path)
    {
        const std::string prefix=std::string(DOCUMENT_DIRECTORY)+"/";
        return path.compare(0,prefix.size(),prefix)==0 && safeBrowserName(path.substr(prefix.size()));
    }
    bool browserPath(const std::string& name,std::string& path)
    {
        if(!safeBrowserName(name)) return false;
        path=std::string(DOCUMENT_DIRECTORY)+"/"+name;
        struct stat info{};
        return stat(path.c_str(),&info)==0 && S_ISREG(info.st_mode);
    }
    void refreshFileBrowser()
    {
        fileBrowserEntries.clear(); fileBrowserSelection=0; fileBrowserFirstVisible=0;
        browserPreviewPath.clear(); browserPreviewLines.clear(); browserNameLines.clear();
        browserPreviewTimestamp=0; browserPreviewValid=false;
        if(!ensureDocumentDirectory()) { reportFileError("No se pudo acceder a la SD"); return; }
        DIR* dir=opendir(DOCUMENT_DIRECTORY);
        if(!dir) { reportFileError("No se pudo abrir la carpeta"); return; }
        dirent* ent;
        while((ent=readdir(dir))!=nullptr)
        {
            const std::string name=ent->d_name;
            std::string path;
            if(browserPath(name,path)) fileBrowserEntries.push_back(name);
        }
        closedir(dir);
        std::sort(fileBrowserEntries.begin(),fileBrowserEntries.end());
        const auto recovery=std::find(fileBrowserEntries.begin(),fileBrowserEntries.end(),"recovery.rtf");
        if(recovery!=fileBrowserEntries.end()) std::rotate(fileBrowserEntries.begin(),recovery,recovery+1);
        fileBrowserMessage=fileBrowserEntries.empty()?"No hay documentos": "Selecciona un documento";
    }

    bool isProtectedLicensePath(const std::string& path)
    {
        std::string filename=path.substr(path.find_last_of("/\\")+1);
        std::transform(filename.begin(),filename.end(),filename.begin(),
            [](unsigned char c){ return static_cast<char>(std::tolower(c)); });
        return filename=="license.rtf";
    }

    std::time_t readDocumentTimestamp(const std::string& path)
    {
        struct stat info{};
        if(stat(path.c_str(),&info)==0)
        {
            if(info.st_mtime>0) return info.st_mtime;
            if(info.st_ctime>0) return info.st_ctime;
        }

        // Algunas combinaciones de FAT/libctru no exponen st_mtime de forma
        // consistente. Laura conserva una copia persistente de la fecha.
        const std::string metadataPath=path+".laura-meta";
        FILE* metadata=std::fopen(metadataPath.c_str(),"rb");
        if(metadata)
        {
            long long stored=0;
            const bool valid=std::fscanf(metadata,"%lld",&stored)==1 && stored>0;
            std::fclose(metadata);
            if(valid) return static_cast<std::time_t>(stored);
        }
        return 0;
    }

    void writeDocumentTimestamp(const std::string& path,std::time_t timestamp)
    {
        if(timestamp<=0) return;
        const std::string metadataPath=path+".laura-meta";
        FILE* metadata=std::fopen(metadataPath.c_str(),"wb");
        if(!metadata) return;
        std::fprintf(metadata,"%lld\n",static_cast<long long>(timestamp));
        std::fclose(metadata);
    }

    // Posición local del editor: no modifica el contenido ni la fecha del documento.
    void persistDocumentView()
    {
        if(currentFilePath.empty() || currentFilePath==RECOVERY_PATH ||
           !scopedDocumentPath(currentFilePath) || isProtectedLicensePath(currentFilePath) ||
           access(currentFilePath.c_str(),F_OK)!=0) return;
        const std::string path=currentFilePath+".laura-view";
        unsigned long long oldCursor=0,oldLine=0; float oldSize=0; int oldFamily=0;
        FILE* previous=std::fopen(path.c_str(),"rb");
        if(previous)
        {
            const int fields=std::fscanf(previous,"%llu %llu %f %d",&oldCursor,&oldLine,&oldSize,&oldFamily);
            const bool unchanged=fields>=2 && oldCursor==cursorPosition && oldLine==firstVisibleLine &&
                (!plainTextMode || (fields==4 && oldSize==plainViewSize && oldFamily==plainViewFamily));
            std::fclose(previous);
            if(unchanged) return;
        }
        const std::string temporary=path+".tmp";
        FILE* file=std::fopen(temporary.c_str(),"wb");
        if(!file) return;
        const bool wrote=std::fprintf(file,"%llu %llu %.2f %d\n",
            static_cast<unsigned long long>(cursorPosition),
            static_cast<unsigned long long>(firstVisibleLine),plainViewSize,plainViewFamily)>0;
        const bool closed=std::fclose(file)==0;
        if(wrote && closed)
        {
            if(std::rename(temporary.c_str(),path.c_str())!=0)
            {
                const std::string backup=path+".bak";
                std::remove(backup.c_str());
                if(std::rename(path.c_str(),backup.c_str())==0)
                {
                    if(std::rename(temporary.c_str(),path.c_str())==0) std::remove(backup.c_str());
                    else std::rename(backup.c_str(),path.c_str());
                }
            }
        }
        std::remove(temporary.c_str());
    }

    void restoreDocumentView(const std::string& path)
    {
        if(path==RECOVERY_PATH || isProtectedLicensePath(path)) return;
        FILE* file=std::fopen((path+".laura-view").c_str(),"rb");
        if(!file) return;
        unsigned long long cursor=0,line=0;
        float size=12.0f; int family=FONT_LIBERATION;
        const int fields=std::fscanf(file,"%llu %llu %f %d",&cursor,&line,&size,&family);
        const bool valid=fields>=2;
        std::fclose(file);
        if(!valid) return;
        if(plainTextMode && fields==4 && std::isfinite(size) && size>=MIN_FONT_SIZE && size<=MAX_FONT_SIZE && family>=FONT_LIBERATION && family<FONT_COUNT)
        { plainViewSize=size; plainViewFamily=family; syncTypingStyleToCursor(); buildVisualLines(); }
        cursorPosition=static_cast<std::size_t>(std::min<unsigned long long>(cursor,document.size()));
        while(cursorPosition>0 && cursorPosition<document.size() &&
              (static_cast<unsigned char>(document[cursorPosition])&0xc0)==0x80) --cursorPosition;
        firstVisibleLine=static_cast<std::size_t>(std::min<unsigned long long>(line,visualLines.empty()?0:visualLines.size()-1));
        selectionAnchor=cursorPosition;
        preferredVerticalColumn=-1;
        syncTypingStyleToCursor();
    }

    std::string plainDocument(std::size_t& mappedCursor)
    {
        std::string out;
        out.reserve(document.size());
        int previousId=0,ordinal=0;
        for(std::size_t p=0;p<=document.size();++p)
        {
            if(p==0 || document[p-1]=='\n' || document[p-1]=='\f')
            {
                const int id=getParagraphListId(p);
                if(id>0)
                {
                    ordinal=id==previousId?ordinal+1:1;
                    out+=listMarker(listStyleOf(id),ordinal)+" ";
                }
                else ordinal=0;
                previousId=id;
            }
            if(p==cursorPosition) mappedCursor=out.size();
            if(p==document.size()) break;
            out+=(document[p]=='\v'||document[p]=='\f')?'\n':document[p];
        }
        return out;
    }
    void setPlainDocumentMode(bool plain)
    {
        plainTextMode=plain; plainListStyle=0; plainRejectedButton=-1;
        characterStyles.clear(); paragraphListIds.clear(); paragraphTextStyles.clear();
        paragraphIndents.clear(); paragraphIndents[0]=0;
        paragraphAlignments.clear(); paragraphAlignments[0]=0;
        paragraphLineSpacing.clear(); paragraphLineSpacing[0]=1.0f;
        boldEnabled=italicEnabled=underlineEnabled=false;
        typingFontSize=plain?plainViewSize:12.0f;
        typingFamily=plain?plainViewFamily:FONT_LIBERATION;
        typingTextColor=COLOR_CARBON; typingBackgroundColor=COLOR_BLANCO;
        undoHistory.clear(); redoHistory.clear(); clearSelection();
        preferredVerticalColumn=-1;
        buildVisualLines(); updateScroll();
    }
    bool parsePlainDocument(const std::string& data,std::string& out)
    {
        out.clear(); out.reserve(data.size());
        std::size_t i=data.compare(0,3,"\xef\xbb\xbf")==0?3:0;
        while(i<data.size())
        {
            const unsigned char c=data[i];
            if(c<128)
            {
                if(c==0 || (c<32 && c!='\t' && c!='\r' && c!='\n' && c!='\f' && c!='\v')) return false;
                if(c=='\r')
                { out+='\n'; ++i; if(i<data.size() && data[i]=='\n') ++i; }
                else { out+=(c=='\f'||c=='\v')?'\n':static_cast<char>(c); ++i; }
                continue;
            }
            const int n=c>=0xc2 && c<=0xdf?2:c>=0xe0 && c<=0xef?3:c>=0xf0 && c<=0xf4?4:0;
            if(!n || i+static_cast<std::size_t>(n)>data.size()) return false;
            for(int j=1;j<n;++j) if((static_cast<unsigned char>(data[i+j])&0xc0)!=0x80) return false;
            const unsigned char next=data[i+1];
            if((c==0xe0 && next<0xa0)||(c==0xed && next>=0xa0)||(c==0xf0 && next<0x90)||(c==0xf4 && next>=0x90)) return false;
            out.append(data,i,n); i+=n;
        }
        return true;
    }

    bool saveDocumentToPath(const std::string& path)
    {
        if(!scopedDocumentPath(path)) { reportFileError("Documento no disponible"); return false; }
        if(isProtectedLicensePath(path))
        {
            reportFileError("LICENSE.RTF es un documento protegido",NoticeKind::Protected);
            return false;
        }
        if(!ensureDocumentDirectory()) { reportFileError("Error: tarjeta SD no disponible",NoticeKind::WriteError); return false; }
        if(document.size()>MAX_DECODED_DOCUMENT_BYTES)
        { showNotice("Archivo demasiado grande"); return false; }
        const bool toPlain=isPlainPath(path);
        std::size_t mappedCursor=cursorPosition;
        std::string rtf;
        if(toPlain) rtf=plainDocument(mappedCursor);
        else buildRtfDocument(rtf);
        if(rtf.size()>MAX_DOCUMENT_FILE_BYTES || (toPlain && rtf.size()>MAX_DECODED_DOCUMENT_BYTES))
        { showNotice("Archivo demasiado grande"); return false; }
        const std::string temporaryPath=path+".tmp";
        FILE* file=std::fopen(temporaryPath.c_str(),"wb");
        if(!file) { reportFileError("No se pudo crear el archivo",NoticeKind::WriteError); return false; }
        const std::size_t written=std::fwrite(rtf.data(),1,rtf.size(),file);
        const int closeResult=std::fclose(file);
        if(written!=rtf.size() || closeResult!=0)
        {
            std::remove(temporaryPath.c_str());
            reportFileError("Error al escribir el documento",NoticeKind::WriteError);
            return false;
        }
        const std::string backupPath=path+".bak";
        std::remove(backupPath.c_str());
        const bool hadPreviousFile=(access(path.c_str(),F_OK)==0);
        if(hadPreviousFile && std::rename(path.c_str(),backupPath.c_str())!=0)
        {
            std::remove(temporaryPath.c_str());
            reportFileError("No se pudo preparar el reemplazo del archivo",NoticeKind::WriteError);
            return false;
        }
        if(std::rename(temporaryPath.c_str(),path.c_str())!=0)
        {
            if(hadPreviousFile) std::rename(backupPath.c_str(),path.c_str());
            std::remove(temporaryPath.c_str());
            reportFileError("Error al reemplazar el documento",NoticeKind::WriteError);
            return false;
        }
        if(hadPreviousFile) std::remove(backupPath.c_str());
        if(path!=RECOVERY_PATH && toPlain!=plainTextMode)
        {
            if(toPlain)
            {
                document.swap(rtf); cursorPosition=std::min(mappedCursor,document.size());
                plainViewSize=12.0f; plainViewFamily=FONT_LIBERATION;
            }
            setPlainDocumentMode(toPlain);
        }
        currentFilePath=path; documentModified=false; lastModified=std::time(nullptr);
        persistDocumentView();
        writeDocumentTimestamp(path,lastModified);
        struct utimbuf fileTimes;
        fileTimes.actime=lastModified;
        fileTimes.modtime=lastModified;
        utime(path.c_str(),&fileTimes);
        fileBrowserMessage="Documento guardado";
        return true;
    }

    bool loadDocumentFromPath(const std::string& path)
    {
        if(!scopedDocumentPath(path)) { reportFileError("Documento no disponible"); return false; }
        FILE* file=std::fopen(path.c_str(),"rb");
        if(!file) { reportFileError("No se pudo abrir el archivo"); return false; }
        if(std::fseek(file,0,SEEK_END)!=0) { std::fclose(file); return false; }
        const long length=std::ftell(file);
        if(length<0 || static_cast<unsigned long>(length)>MAX_DOCUMENT_FILE_BYTES) { std::fclose(file); reportFileError("Archivo demasiado grande"); return false; }
        std::rewind(file); std::string data(static_cast<std::size_t>(length),'\0');
        const std::size_t got=std::fread(&data[0],1,data.size(),file); std::fclose(file);
        if(got!=data.size()) { reportFileError("Lectura incompleta"); return false; }
        std::string loaded;
        std::map<std::size_t,TextStyle> styles;
        std::map<std::size_t,int> indents,alignments;
        std::map<std::size_t,float> spacings;
        std::map<std::size_t,int> listIds,textStyleIds;
        const bool fromPlain=isPlainPath(path);
        if(fromPlain?!parsePlainDocument(data,loaded):!parseRtfDocument(data,loaded,styles,indents,alignments,spacings,listIds,textStyleIds))
        {
            if(loaded.size()>MAX_DECODED_DOCUMENT_BYTES) showNotice("Archivo demasiado grande");
            else reportFileError(fromPlain?"El archivo TXT no es texto UTF-8 válido":"El archivo no parece ser RTF válido",NoticeKind::Invalid);
            return false;
        }
        if(loaded.size()>MAX_DECODED_DOCUMENT_BYTES) { showNotice("Archivo demasiado grande"); return false; }
        // File changes reset document state only; the session clipboard survives.
        persistDocumentView();
        plainTextMode=fromPlain; plainViewSize=12.0f; plainViewFamily=FONT_LIBERATION; plainListStyle=0; plainRejectedButton=-1;
        document.swap(loaded); characterStyles.swap(styles);
        paragraphIndents.swap(indents); paragraphAlignments.swap(alignments); paragraphLineSpacing.swap(spacings); paragraphListIds.swap(listIds); paragraphTextStyles.swap(textStyleIds);
        if(paragraphIndents.empty()) paragraphIndents[0]=0;
        if(paragraphAlignments.empty()) paragraphAlignments[0]=0;
        if(paragraphLineSpacing.empty()) paragraphLineSpacing[0]=1.0f;
        cursorPosition=firstVisibleLine=0; preferredVerticalColumn=-1;
        hasSelection=selectionMode=false; selectionAnchor=0;
        typingFontSize=12.0f;
        typingFamily=FONT_LIBERATION;
        typingTextColor=COLOR_CARBON;
        typingBackgroundColor=COLOR_BLANCO;
        boldEnabled=italicEnabled=underlineEnabled=false;
        if(explicitParagraphStyle(0)>=0 && getParagraphEnd(0)==0)
            setTypingParagraphStyle(getParagraphTextStyle(0));
        const TextStyle initialStyle=getCursorStyle();
        boldEnabled=initialStyle.bold;
        italicEnabled=initialStyle.italic;
        underlineEnabled=initialStyle.underline;
        typingFontSize=initialStyle.size;
        typingFamily=validFamily(initialStyle.family);
        typingTextColor=initialStyle.color;
        typingBackgroundColor=initialStyle.background;
        undoHistory.clear(); redoHistory.clear(); pendingDeadKey.clear();
        currentFilePath=path; documentModified=false;
        lastModified=readDocumentTimestamp(path);
        // Si un archivo antiguo todavía expone una fecha del sistema de archivos,
        // conservarla en el metadato de Laura para futuras aperturas.
        if(lastModified>0) writeDocumentTimestamp(path,lastModified);
        buildVisualLines(); restoreDocumentView(path); updateScroll(); return true;
    }

    bool writeAtomicTextFile(const std::string& path,const std::string& value)
    {
        const std::string temporary=path+".tmp";
        FILE* file=std::fopen(temporary.c_str(),"wb");
        if(!file) return false;
        const std::size_t written=value.empty()?0:std::fwrite(value.data(),1,value.size(),file);
        const int closeResult=std::fclose(file);
        if(written!=value.size() || closeResult!=0)
        {
            std::remove(temporary.c_str());
            return false;
        }
        std::remove(path.c_str());
        if(std::rename(temporary.c_str(),path.c_str())!=0)
        {
            std::remove(temporary.c_str());
            return false;
        }
        return true;
    }

    void persistEditorPreferences()
    {
        char value[64];
        std::snprintf(value,sizeof(value),"%d %.2f %d %d\n",defaultFontFamily,defaultFontSize,
                      (hudFadeActive?!hudFadeOut:hudVisible)?1:0,showParagraphMarks?1:0);
        writeAtomicTextFile(PREFERENCES_PATH,value);
    }
    void loadEditorPreferences()
    {
        defaultFontFamily=FONT_LIBERATION; defaultFontSize=12.0f;
        if(FILE* file=std::fopen(PREFERENCES_PATH,"rb"))
        {
            int family=FONT_LIBERATION,hud=1,marks=0; float size=12.0f;
            const int fields=std::fscanf(file,"%d %f %d %d",&family,&size,&hud,&marks);
            std::fclose(file);
            if(fields==4)
            {
                if(family>=FONT_LIBERATION && family<FONT_COUNT) defaultFontFamily=family;
                if(std::isfinite(size) && size>=MIN_FONT_SIZE && size<=MAX_FONT_SIZE) defaultFontSize=size;
                hudVisible=hud!=0; showParagraphMarks=marks!=0;
            }
        }
    }
    void removeRecoveryFiles()
    {
        std::remove(RECOVERY_PATH);
        std::remove(RECOVERY_META_PATH);
        std::remove((std::string(RECOVERY_PATH)+".laura-meta").c_str());
        std::remove((std::string(RECOVERY_PATH)+".tmp").c_str());
        std::remove((std::string(RECOVERY_PATH)+".bak").c_str());
        std::remove((std::string(RECOVERY_META_PATH)+".tmp").c_str());
    }

    bool saveRecoverySnapshot()
    {
        if(!ensureDocumentDirectory()) return false;
        const std::string originalPath=currentFilePath;
        const bool originalModified=documentModified;
        const std::time_t originalModifiedTime=lastModified;
        const std::string originalMessage=fileBrowserMessage;

        const bool saved=saveDocumentToPath(RECOVERY_PATH);
        currentFilePath=originalPath;
        documentModified=originalModified;
        lastModified=originalModifiedTime;
        fileBrowserMessage=originalMessage;
        if(!saved) return false;

        return writeAtomicTextFile(RECOVERY_META_PATH,originalPath);
    }

    bool loadRecoverySnapshot()
    {
        if(access(RECOVERY_PATH,F_OK)!=0) return false;
        if(!loadDocumentFromPath(RECOVERY_PATH)) return false;

        FILE* meta=std::fopen(RECOVERY_META_PATH,"rb");
        std::string originalPath;
        if(meta)
        {
            char buffer[512]={0};
            const std::size_t count=std::fread(buffer,1,sizeof(buffer)-1,meta);
            std::fclose(meta);
            originalPath.assign(buffer,count);
        }

        currentFilePath=scopedDocumentPath(originalPath) && originalPath!=RECOVERY_PATH && !isProtectedLicensePath(originalPath)?originalPath:std::string();
        if(isPlainPath(currentFilePath))
        { setPlainDocumentMode(true); restoreDocumentView(currentFilePath); }
        documentModified=true;
        lastModified=currentFilePath.empty()?0:readDocumentTimestamp(currentFilePath);
        fileBrowserMessage="Documento recuperado";
        buildVisualLines();
        updateScroll();
        return true;
    }

    void writeSessionState(const char* state)
    {
        writeAtomicTextFile(SESSION_STATE_PATH,state);
    }

    void initializeRecoverySession()
    {
        ensureDocumentDirectory();
        bool previousSessionWasOpen=false;
        FILE* state=std::fopen(SESSION_STATE_PATH,"rb");
        if(state)
        {
            char buffer[16]={0};
            const std::size_t count=std::fread(buffer,1,sizeof(buffer)-1,state);
            std::fclose(state);
            previousSessionWasOpen=(std::string(buffer,count)=="OPEN");
        }

        const bool hasRecovery=(access(RECOVERY_PATH,F_OK)==0);
        if(previousSessionWasOpen && hasRecovery)
        {
            mainMenuOpen=true;
            mainMenuSelection=0;
            confirmationAction=4;
            confirmationSelection=1;

        }
        else if(!previousSessionWasOpen)
        {
            removeRecoveryFiles();
        }

        writeSessionState("OPEN");
        lastAutoSaveTime=osGetTime();
    }

    void performAutomaticSave()
    {
        persistDocumentView();
        if(!documentModified || isProtectedLicensePath(currentFilePath)) return;
        automaticSaveInProgress=true;
        saveRecoverySnapshot();
        automaticSaveInProgress=false;
    }

    void finishNormalSession()
    {
        persistDocumentView();
        removeRecoveryFiles();
        writeSessionState("CLOSED");
        std::remove("sdmc:/3ds/Laura/LICENSE.RTF");
    }

    void openFileBrowser()
    {
        fileBrowserOpen=true; refreshFileBrowser();
        fileBrowserAction=-1; fileOperation=0; pendingBrowserName.clear(); pendingRenameName.clear(); browserScrollDragging=false;
        browserReturnToEditor=false;
        browserSlide.set(true,osGetTime(),240);
        menuTouchLatch=(hidKeysHeld()&KEY_TOUCH)!=0;
    }

    void closeFileBrowser()
    {
        fileBrowserOpen=false;
        fileOpenConfirmationOpen=false;
        pendingBrowserName.clear(); pendingRenameName.clear(); browserScrollDragging=false;
        browserSlide.set(false,osGetTime(),200);
        menuTouchLatch=(hidKeysHeld()&KEY_TOUCH)!=0;
    }

    void selectBrowserEntry(int row)
    {
        if(row<0 || row>=static_cast<int>(fileBrowserEntries.size())) return;
        fileBrowserSelection=row;
        if(row<fileBrowserFirstVisible) fileBrowserFirstVisible=row;
        if(row>=fileBrowserFirstVisible+BROWSER_VISIBLE_ROWS) fileBrowserFirstVisible=row-BROWSER_VISIBLE_ROWS+1;
    }
    std::string foldBrowserName(std::string name)
    {
        std::transform(name.begin(),name.end(),name.begin(),[](unsigned char c){return static_cast<char>(std::tolower(c));});
        return name;
    }
    bool prepareBrowserRename(const std::string& oldName)
    {
        SwkbdState keyboardState; char input[256]={0};
        const std::string stem=oldName.substr(0,oldName.size()-4);
        swkbdInit(&keyboardState,SWKBD_TYPE_NORMAL,2,63);
        swkbdSetButton(&keyboardState,SWKBD_BUTTON_LEFT,mainMenuEnglish?"Cancel":"Cancelar",false);
        swkbdSetButton(&keyboardState,SWKBD_BUTTON_RIGHT,mainMenuEnglish?"OK":"Aceptar",true);
        swkbdSetHintText(&keyboardState,mainMenuEnglish?"New file name":"Nuevo nombre del archivo");
        swkbdSetValidation(&keyboardState,SWKBD_ANYTHING,0,0);
        swkbdSetInitialText(&keyboardState,stem.c_str());
        const auto result=swkbdInputText(&keyboardState,input,sizeof(input));
        menuTouchLatch=(hidKeysHeld()&KEY_TOUCH)!=0; activeTouchKey=-1; nextRepeatTime=0;
        if(result!=SWKBD_BUTTON_CONFIRM) return false;
        std::string name=input;
        while(!name.empty() && std::isspace(static_cast<unsigned char>(name.front()))) name.erase(name.begin());
        while(!name.empty() && std::isspace(static_cast<unsigned char>(name.back()))) name.pop_back();
        if(name.size()>=4)
        {
            const std::string ext=foldBrowserName(name.substr(name.size()-4));
            if(ext==".rtf" || ext==".txt") name.resize(name.size()-4);
        }
        if(name.empty() || name.back()=='.' || name.back()==' ')
        { showNotice("Nombre de archivo no válido",NoticeKind::Invalid); return false; }
        name+=oldName.substr(oldName.size()-4);
        if(name==oldName) return false;
        if(isProtectedLicensePath(name) || foldBrowserName(name)=="recovery.rtf")
        { showNotice("Documento protegido",NoticeKind::Protected); return false; }
        if(!safeBrowserName(name))
        { showNotice("Nombre de archivo no válido",NoticeKind::Invalid); return false; }
        const std::string destination=std::string(DOCUMENT_DIRECTORY)+"/"+name;
        if(access(destination.c_str(),F_OK)==0 || foldBrowserName(name)==foldBrowserName(oldName))
        { showNotice("Ya existe un archivo con ese nombre"); return false; }
        pendingRenameName=name;
        return true;
    }

    void beginBrowserAction(int action)
    {
        if(action<0 || action>3 || fileBrowserSelection<0 ||
           fileBrowserSelection>=static_cast<int>(fileBrowserEntries.size())) return;
        std::string path;
        if(!browserPath(fileBrowserEntries[fileBrowserSelection],path))
        { reportFileError("Documento no disponible"); return; }
        if((path==RECOVERY_PATH && (action==1 || action==2)) || (action!=0 && isProtectedLicensePath(path)))
        { reportFileError("LICENSE.RTF es un documento protegido",NoticeKind::Protected); return; }
        pendingBrowserName=fileBrowserEntries[fileBrowserSelection]; pendingRenameName.clear();
        if(action==2 && !prepareBrowserRename(pendingBrowserName)) { pendingBrowserName.clear(); return; }
        fileOperation=action==2?4:action==3?2:action; fileOpenConfirmationOpen=true;
        fileOpenConfirmationSelection=1;
        menuTouchLatch=(hidKeysHeld()&KEY_TOUCH)!=0;
    }
    bool duplicateBrowserDocument(const std::string& name,const std::string& sourcePath,std::string& newName)
    {
        // O_EXCL ensures no existing document can ever be overwritten.
        FILE* input=std::fopen(sourcePath.c_str(),"rb");
        if(!input) return false;
        std::string base=name.substr(0,name.size()-4);
        int fd=-1; std::string destination;
        for(int i=1;i<=9999;++i)
        {
            newName=base+" ("+std::to_string(i)+")"+(isPlainPath(sourcePath)?".txt":".rtf");
            if(!safeBrowserName(newName)) break;
            destination=std::string(DOCUMENT_DIRECTORY)+"/"+newName;
            fd=open(destination.c_str(),O_WRONLY|O_CREAT|O_EXCL,0666);
            if(fd>=0 || errno!=EEXIST) break;
        }
        if(fd<0) { std::fclose(input); return false; }
        FILE* output=fdopen(fd,"wb");
        if(!output) { close(fd); std::fclose(input); std::remove(destination.c_str()); return false; }
        char buffer[4096]; std::size_t count; bool ok=true;
        while((count=std::fread(buffer,1,sizeof(buffer),input))>0)
            if(std::fwrite(buffer,1,count,output)!=count) { ok=false; break; }
        if(std::ferror(input)) ok=false;
        std::fclose(input);
        if(std::fclose(output)!=0) ok=false;
        if(!ok) { std::remove(destination.c_str()); return false; }
        writeDocumentTimestamp(destination,std::time(nullptr));
        return true;
    }
    bool renameBrowserDocument(const std::string& source,const std::string& newName)
    {
        if(!scopedDocumentPath(source) || !safeBrowserName(newName) ||
           isProtectedLicensePath(newName) || foldBrowserName(newName)=="recovery.rtf") return false;
        const std::string destination=std::string(DOCUMENT_DIRECTORY)+"/"+newName;
        if(access(destination.c_str(),F_OK)==0)
        { showNotice("Ya existe un archivo con ese nombre"); return false; }
        const bool current=foldBrowserName(currentFilePath)==foldBrowserName(source);
        if(current) persistDocumentView();
        const char* suffixes[]={".laura-meta",".laura-view"};
        bool moved[2]={false,false};
        // Never overwrite existing metadata. Move auxiliary files first and
        // roll them back if any part of the operation fails.
        for(int i=0;i<2;++i)
            if(access((destination+suffixes[i]).c_str(),F_OK)==0) return false;
        for(int i=0;i<2;++i)
        {
            const std::string from=source+suffixes[i],to=destination+suffixes[i];
            if(access(from.c_str(),F_OK)!=0) continue;
            if(std::rename(from.c_str(),to.c_str())!=0)
            {
                for(int j=0;j<i;++j) if(moved[j])
                    std::rename((destination+suffixes[j]).c_str(),(source+suffixes[j]).c_str());
                return false;
            }
            moved[i]=true;
        }
        if(access(destination.c_str(),F_OK)==0 || std::rename(source.c_str(),destination.c_str())!=0)
        {
            for(int i=0;i<2;++i) if(moved[i])
                std::rename((destination+suffixes[i]).c_str(),(source+suffixes[i]).c_str());
            return false;
        }
        if(current)
        {
            currentFilePath=destination;
            if(access(RECOVERY_PATH,F_OK)==0) writeAtomicTextFile(RECOVERY_META_PATH,destination);
        }
        return true;
    }

    void finishBrowserAction(int choice)
    {
        fileOpenConfirmationOpen=false;
        if(choice!=0) { pendingBrowserName.clear(); pendingRenameName.clear(); return; }
        std::string path;
        if(!browserPath(pendingBrowserName,path))
        { reportFileError("Documento no disponible"); pendingBrowserName.clear(); return; }
        if((path==RECOVERY_PATH && (fileOperation==1 || fileOperation==4)) || (fileOperation!=0 && isProtectedLicensePath(path)))
        { reportFileError("LICENSE.RTF es un documento protegido",NoticeKind::Protected); pendingBrowserName.clear(); return; }
        if(fileOperation==2)
        {
            fileOperation=3; fileOpenConfirmationOpen=true;
            fileOpenConfirmationSelection=1;
            return;
        }
        if(fileOperation==0)
        {
            if(path==RECOVERY_PATH?loadRecoverySnapshot():loadDocumentFromPath(path))
            {
                removeRecoveryFiles(); browserReturnToEditor=true;
                closeFileBrowser();
            }
        }
        else if(fileOperation==1)
        {
            std::string name;
            if(duplicateBrowserDocument(pendingBrowserName,path,name))
            {
                refreshFileBrowser();
                const auto it=std::find(fileBrowserEntries.begin(),fileBrowserEntries.end(),name);
                if(it!=fileBrowserEntries.end()) selectBrowserEntry(static_cast<int>(it-fileBrowserEntries.begin()));
                fileBrowserMessage="Documento duplicado";
            }
            else reportFileError("No se pudo duplicar el documento",NoticeKind::WriteError);
        }
        else if(fileOperation==4)
        {
            fileBrowserMessage="No se pudo renombrar el documento";
            if(renameBrowserDocument(path,pendingRenameName))
            {
                const std::string name=pendingRenameName;
                refreshFileBrowser();
                const auto it=std::find(fileBrowserEntries.begin(),fileBrowserEntries.end(),name);
                if(it!=fileBrowserEntries.end()) selectBrowserEntry(static_cast<int>(it-fileBrowserEntries.begin()));
                fileBrowserMessage="Documento renombrado";
            }
            else if(!noticeOpen) reportFileError("No se pudo renombrar el documento",NoticeKind::WriteError);
        }
        else if(fileOperation==3)
        {
            const int previous=fileBrowserSelection;
            if(std::remove(path.c_str())==0)
            {
                if(path==RECOVERY_PATH) removeRecoveryFiles();
                std::remove((path+".laura-meta").c_str());
                std::remove((path+".laura-view").c_str());
                auto folded=[](std::string value){std::transform(value.begin(),value.end(),value.begin(),[](unsigned char c){return static_cast<char>(std::tolower(c));});return value;};
                if(folded(currentFilePath)==folded(path))
                {
                    resetDocumentForNewFile(); documentModified=false; lastModified=0;
                    removeRecoveryFiles();
                }
                refreshFileBrowser();
                selectBrowserEntry(std::min(previous,static_cast<int>(fileBrowserEntries.size())-1));
                fileBrowserMessage="Documento eliminado";
            }
            else reportFileError("No se pudo eliminar el documento",NoticeKind::WriteError);
        }
        pendingBrowserName.clear(); pendingRenameName.clear();
    }

    void activateFileBrowserRow(int row)
    {
        if(row<0||row>=static_cast<int>(fileBrowserEntries.size())) return;
        selectBrowserEntry(row);
        fileBrowserAction=0;
    }

    bool beginSaveAs(bool asTitle=true)
    {
        if(!ensureDocumentDirectory())
        {
            reportFileError("No se pudo acceder a la carpeta Laura",NoticeKind::WriteError); return false;
        }
        saveAsTitle=asTitle; saveAsText=plainTextMode; saveStem.clear();
        if(!currentFilePath.empty())
        {
            const std::string name=currentFilePath.substr(currentFilePath.find_last_of('/')+1);
            if(name.size()>4) saveStem=name.substr(0,name.size()-4);
        }
        savePanelOpen=true; savePanelFocus=0;
        saveTextWarning=false;
        savePanelSlide.set(true,osGetTime(),240);
        menuTouchLatch=(hidKeysHeld()&KEY_TOUCH)!=0;
        return true;
    }
    void editSaveStem()
    {
        SwkbdState keyboardState; char input[192]={0};
        swkbdInit(&keyboardState,SWKBD_TYPE_NORMAL,2,48);
        swkbdSetButton(&keyboardState,SWKBD_BUTTON_LEFT,mainMenuEnglish?"Cancel":"Cancelar",false);
        swkbdSetButton(&keyboardState,SWKBD_BUTTON_RIGHT,mainMenuEnglish?"OK":"Aceptar",true);
        swkbdSetHintText(&keyboardState,uiText("Nombre del archivo"));
        swkbdSetValidation(&keyboardState,SWKBD_ANYTHING,0,0);
        if(!saveStem.empty()) swkbdSetInitialText(&keyboardState,saveStem.c_str());
        const auto result=swkbdInputText(&keyboardState,input,sizeof(input));
        menuTouchLatch=(hidKeysHeld()&KEY_TOUCH)!=0; activeTouchKey=-1; nextRepeatTime=0;
        if(result==SWKBD_BUTTON_CONFIRM) { saveStem=input;  }
    }
    void requestSaveConfirmation()
    {
        std::string name=saveStem;
        while(!name.empty() && std::isspace(static_cast<unsigned char>(name.front()))) name.erase(name.begin());
        while(!name.empty() && std::isspace(static_cast<unsigned char>(name.back()))) name.pop_back();
        if(name.size()>=4)
        {
            std::string extension=name.substr(name.size()-4);
            std::transform(extension.begin(),extension.end(),extension.begin(),[](unsigned char c){return static_cast<char>(std::tolower(c));});
            if(extension==".rtf" || extension==".txt") name.resize(name.size()-4);
        }
        if(name.empty())
        {
            showNotice("No puedes introducir un nombre vacío."); return;
        }
        for(char& ch:name)
            if(ch=='/' || ch=='\\' || ch==':' || ch=='*' || ch=='?' || ch=='"' || ch=='<' || ch=='>' || ch=='|') ch='_';
        if(name.front()=='.') name.front()='_';
        pendingSaveName=name+(saveAsText?".txt":".rtf");
        if(!safeBrowserName(pendingSaveName))
        {
            showNotice("Nombre de archivo no válido",NoticeKind::Invalid); return;
        }
        const std::string path=std::string(DOCUMENT_DIRECTORY)+"/"+pendingSaveName;
        if(isProtectedLicensePath(path) || foldBrowserName(pendingSaveName)=="recovery.rtf")
        { showNotice("Documento protegido",NoticeKind::Protected); return; }
        saveNameExists=access(path.c_str(),F_OK)==0;
        saveNameConfirmed=false; saveOverwriteConfirmed=false;
        saveNameSelection=1;
        saveTextWarning=false; saveNameConfirmationOpen=true; saveNameJustOpened=true;

        confirmSlide.set(true,osGetTime(),240);
    }
    void cancelSavePanel()
    {
        savePanelOpen=false; savePanelSlide.set(false,osGetTime(),200);
        saveStem.clear();  exitAfterSave=false;
        menuTouchLatch=(hidKeysHeld()&KEY_TOUCH)!=0;
    }
    void activateSavePanel(int action)
    {
        savePanelFocus=action;
        if(action==0) editSaveStem();
        else if(action==1 || action==2) saveAsText=action==2;
        else if(action==4) requestSaveConfirmation();
    }

    void finishSaveName(bool confirmed)
    {
        if(!confirmed)
        {
            saveNameConfirmationOpen=false; saveTextWarning=false;
            pendingSaveName.clear();
            saveNameJustOpened=false; saveNameExists=false; saveNameConfirmed=false; saveOverwriteConfirmed=false;
            menuTouchLatch=(hidKeysHeld()&KEY_TOUCH)!=0;
            return;
        }
        const std::string path=std::string(DOCUMENT_DIRECTORY)+"/"+pendingSaveName;
        if(!saveNameConfirmed) saveNameConfirmed=true;
        else if(saveNameExists && !saveOverwriteConfirmed && !saveTextWarning) saveOverwriteConfirmed=true;
        saveNameExists=access(path.c_str(),F_OK)==0;
        if((saveNameExists && !saveOverwriteConfirmed) || (saveAsText && !plainTextMode && !saveTextWarning))
        {
            if(!saveNameExists || saveOverwriteConfirmed) saveTextWarning=true;
            saveNameSelection=1; saveNameJustOpened=true;
            confirmSlide.set(true,osGetTime(),240); return;
        }
        persistDocumentView();
        const bool saved=saveDocumentToPath(path);
        saveNameConfirmationOpen=false; saveTextWarning=false;
        pendingSaveName.clear();
        saveNameJustOpened=false; saveNameExists=false; saveNameConfirmed=false; saveOverwriteConfirmed=false;
        if(saved)
        {
            savePanelOpen=false; savePanelSlide.snap(false);
            mainMenuOpen=true; removeRecoveryFiles();
            if(exitAfterSave) { showClipboardFeedback(ClipboardFeedback::DocumentSaved); editorExitRequested=true; }
            else showSaveSuccess();
        }
        else savePanelFocus=4;
        exitAfterSave=false;
        menuTouchLatch=(hidKeysHeld()&KEY_TOUCH)!=0;
        if(saved && fileBrowserOpen) closeFileBrowser();
    }

    void performConfirmedAction(int action)
    {
        if(action==1)
        {
            resetDocumentForNewFile();
            currentFilePath.clear();
            documentModified=false;
            removeRecoveryFiles();
        }
        else if(action==3) editorExitRequested=true;
        else if(action==4)
        {
            if(confirmationSelection==0)
            {
                if(loadRecoverySnapshot())
                {
                    mainMenuOpen=false;

                }
                else
                {
                    mainMenuOpen=true;

                    if(!noticeOpen) reportFileError("No se pudo recuperar el documento");
                }
            }
            else
            {
                removeRecoveryFiles();
                mainMenuOpen=true;

            }
        }
    }

    // Reused by the Start menu and the native-style confirmation.
    void drawFileOpenConfirmation();

    // Wrap the cached excerpt only when the selection changes, not each frame.
    std::vector<std::string> browserWrappedLines(const std::string& text,float width,float scale,std::size_t maxLines)
    {
        std::vector<std::string> lines;
        for(std::size_t p=0;p<text.size() && lines.size()<maxLines;)
        {
            std::size_t q=p,lastSpace=std::string::npos;
            while(q<text.size() && !isSeparator(text[q]))
            {
                const std::size_t next=nextUTF8(text,q);
                std::string candidate=text.substr(p,next-p);
                std::replace(candidate.begin(),candidate.end(),'\t',' ');
                if(q>p && measureTextWidthAtScale(candidate,scale)>width) break;
                if(text[q]==' ') lastSpace=q;
                q=next;
            }
            if(q<text.size() && !isSeparator(text[q]) && lastSpace!=std::string::npos && lastSpace>p) q=lastSpace;
            if(q==p && q<text.size() && !isSeparator(text[q])) q=nextUTF8(text,q);
            std::string line=text.substr(p,q-p);
            std::replace(line.begin(),line.end(),'\t',' ');
            while(!line.empty() && line.back()==' ') line.pop_back();
            p=q;
            if(p<text.size() && isSeparator(text[p])) ++p;
            else while(p<text.size() && text[p]==' ') ++p;
            if(lines.size()+1==maxLines && p<text.size())
            {
                while(!line.empty() && measureTextWidthAtScale(line+"...",scale)>width)
                {
                    std::size_t k=line.size()-1;
                    while(k>0 && (static_cast<unsigned char>(line[k])&0xc0)==0x80) --k;
                    line.resize(k);
                }
                line+="...";
            }
            lines.push_back(line);
        }
        return lines;
    }

    void updateBrowserPreview(const std::string& name)
    {
        const std::string path=std::string(DOCUMENT_DIRECTORY)+"/"+name;
        if(path==browserPreviewPath) return;
        browserPreviewPath=path; browserPreviewLines.clear(); browserPreviewValid=false;
        browserNameLines=browserWrappedLines(name,190,0.83f,2);
        browserPreviewTimestamp=readDocumentTimestamp(path);
        if(browserPreviewTimestamp<=0 && path==currentFilePath) browserPreviewTimestamp=lastModified;
        FILE* file=std::fopen(path.c_str(),"rb");
        if(!file) return;
        constexpr std::size_t prefixLimit=256u*1024u;
        const bool plain=isPlainPath(path);
        const std::size_t limit=plain?2048u:prefixLimit;
        std::string data(limit,'\0'),excerpt;
        const std::size_t got=std::fread(&data[0],1,data.size(),file);
        const bool readError=std::ferror(file)!=0;
        const bool truncated=got==limit && std::fgetc(file)!=EOF;
        std::fclose(file);
        if(readError) return;
        data.resize(got);
        if(plain)
        {
            if(truncated && !data.empty())
            {
                std::size_t last=data.size()-1;
                while(last>0 && (static_cast<unsigned char>(data[last])&0xc0)==0x80) --last;
                const unsigned char lead=data[last];
                const std::size_t n=lead<0x80?1:lead<0xe0?2:lead<0xf0?3:4;
                if(data.size()-last<n) data.resize(last);
            }
            browserPreviewValid=parsePlainDocument(data,excerpt);
        }
        else
        {
            std::map<std::size_t,TextStyle> styles;
            std::map<std::size_t,int> indents,alignments,listIds,textStyles;
            std::map<std::size_t,float> spacings;
            browserPreviewValid=parseRtfDocument(data,excerpt,styles,indents,alignments,spacings,listIds,textStyles,1024,truncated);
            if(truncated && excerpt.empty()) browserPreviewValid=false;
        }
        if(browserPreviewValid) browserPreviewLines=browserWrappedLines(excerpt,135,0.48f,11);
    }

    void drawFileBrowserTop()
    {
        C2D_DrawRectSolid(0,0,0.94f,400,240,theme().paper);
        drawStartRoundedFace(4,3,392,35,7,C2D_Color32(140,156,111,255),C2D_Color32(54,72,35,255),0.95f);
        drawStartRoundedFace(5,4,390,33,6,COLOR_LAURA,COLOR_LAURA,0.96f);
        drawInterfaceBold(mainMenuEnglish?"Open Document":"Abrir Documento",10,3,380,35,0.90f,COLOR_PAPEL,0.985f,true);
        if(fileBrowserSelection<0 || fileBrowserSelection>=static_cast<int>(fileBrowserEntries.size()))
        {
            drawCenteredText(uiText(fileBrowserMessage.c_str()),200,113,0.56f,theme().secondary,0.99f);
            return;
        }
        updateBrowserPreview(fileBrowserEntries[fileBrowserSelection]);
        const u32 rule=theme().infoBorder;
        C2D_DrawRectSolid(213,45,0.97f,1,189,rule);
        C2D_DrawRectSolid(12,126,0.97f,191,1,rule);
        drawInterfaceBold(mainMenuEnglish?"File name:":"Nombre de archivo:",12,49,191,29,0.72f,theme().ink,0.985f,false);
        for(std::size_t i=0;i<browserNameLines.size();++i)
            drawInterfaceBold(browserNameLines[i].c_str(),12,77+i*24,191,24,0.83f,theme().ink,0.99f,false);
        drawInterfaceBold(mainMenuEnglish?"Last modified:":"Fecha de",12,130,191,45,0.70f,theme().ink,0.985f,false,mainMenuEnglish?nullptr:"modificación:");
        char date[40]="--/--/-- - --:--";
        if(browserPreviewTimestamp>0)
        {
            const std::tm* modified=std::localtime(&browserPreviewTimestamp);
            if(modified) std::strftime(date,sizeof(date),mainMenuEnglish?"%m/%d/%y - %H:%M":"%d/%m/%y - %H:%M",modified);
        }
        drawInterfaceBold(date,12,178,191,35,0.83f,theme().ink,0.99f,false);
        if(fileBrowserMessage!="Selecciona un documento" && !fileBrowserMessage.empty() && !fileOpenConfirmationOpen)
            drawInterfaceBold(uiText(fileBrowserMessage.c_str()),12,214,191,22,0.55f,theme().secondary,0.99f,false);
        // Letter sheet (8.5:11), with a folded corner and an unformatted excerpt.
        constexpr float x=237,y=40,w=151,h=195.4f,fold=14;
        const u32 paper=C2D_Color32(255,255,255,255),edge=C2D_Color32(141,141,139,255);
        C2D_DrawRectSolid(x+2,y+3,0.955f,w,h,C2D_Color32(0,0,0,40));
        for(int row=0;row<static_cast<int>(fold);++row)
        {
            C2D_DrawRectSolid(x,y+row,0.973f,w-fold+row,1,edge);
            if(row>0) C2D_DrawRectSolid(x+1,y+row,0.974f,w-fold+row-2,1,paper);
            C2D_DrawRectSolid(x+w-fold,y+row,0.976f,row+1,1,C2D_Color32(221,221,219,255));
        }
        C2D_DrawRectSolid(x,y+fold,0.973f,w,h-fold,edge);
        C2D_DrawRectSolid(x+1,y+fold,0.974f,w-2,h-fold-1,paper);
        C2D_DrawLine(x+w-fold,y,edge,x+w-fold,y+fold,edge,1,0.978f);
        C2D_DrawLine(x+w-fold,y+fold,edge,x+w,y+fold,edge,1,0.978f);
        if(!browserPreviewValid || browserPreviewLines.empty())
        {
            const char* label=!browserPreviewValid?(mainMenuEnglish?"Preview unavailable":"Vista no disponible"):
                (mainMenuEnglish?"Empty document":"Documento vacío");
            drawInterfaceBold(label,x+7,y+73,w-14,30,0.45f,COLOR_CARBON,0.99f,true);
        }
        else for(std::size_t i=0;i<browserPreviewLines.size();++i)
            drawText(browserPreviewLines[i].c_str(),x+8,y+20+i*15.0f,0.48f,COLOR_CARBON,0.99f);
    }

    float browserThumbHeight()
    {
        return std::max(8.0f,BROWSER_SCROLL_H*std::min(1.0f,
            static_cast<float>(BROWSER_VISIBLE_ROWS)/std::max(1,static_cast<int>(fileBrowserEntries.size()))));
    }
    int browserMaxFirst()
    {
        return std::max(0,static_cast<int>(fileBrowserEntries.size())-BROWSER_VISIBLE_ROWS);
    }
    float browserThumbY()
    {
        return BROWSER_SCROLL_Y+(BROWSER_SCROLL_H-browserThumbHeight())*
            fileBrowserFirstVisible/std::max(1,browserMaxFirst());
    }
    void drawFileBrowser()
    {
        C2D_DrawRectSolid(0,0,0.20f,320,240,theme().paper);
        const int count=static_cast<int>(fileBrowserEntries.size());
        const float rowX=BROWSER_LIST_X+1.0f,rowW=BROWSER_SCROLL_X-rowX;
        C2D_DrawRectSolid(BROWSER_LIST_X,BROWSER_LIST_Y,0.80f,BROWSER_LIST_W,BROWSER_LIST_H,themed(C2D_Color32(48,48,48,255),theme().keyEdge));
        for(int i=0;i<BROWSER_VISIBLE_ROWS;++i)
        {
            const int index=fileBrowserFirstVisible+i;
            const float y=BROWSER_LIST_Y+1.0f+i*BROWSER_ROW_H;
            const bool selected=index<count && index==fileBrowserSelection;
            C2D_DrawRectSolid(rowX,y,0.82f,rowW,BROWSER_ROW_H,selected?themed(C2D_Color32(222,232,203,255),C2D_Color32(49,65,32,255)):
                index%2?themed(C2D_Color32(232,232,232,255),C2D_Color32(55,55,51,255)):theme().field);
            if(selected)
            {
                const float edge=1.0f;
                const u32 border=theme().focusBorder;
                C2D_DrawRectSolid(rowX,y,0.85f,rowW,edge,border);
                C2D_DrawRectSolid(rowX,y+BROWSER_ROW_H-edge,0.85f,rowW,edge,border);
                C2D_DrawRectSolid(rowX,y+edge,0.85f,edge,BROWSER_ROW_H-2*edge,border);
                C2D_DrawRectSolid(rowX+rowW-edge,y+edge,0.85f,edge,BROWSER_ROW_H-2*edge,border);
            }
            if(index<count)
            {
                const auto& name=fileBrowserEntries[index];
                drawInterfaceBold(name.c_str(),rowX+7,y,rowW-14,BROWSER_ROW_H,0.66f,theme().ink,0.90f,false);
            }
        }
        if(count==0)
            drawCenteredText(uiText(fileBrowserMessage.c_str()),154,84,0.42f,theme().secondary,0.90f);
        C2D_DrawRectSolid(BROWSER_SCROLL_X,BROWSER_SCROLL_Y,0.85f,1,BROWSER_SCROLL_H,themed(C2D_Color32(153,155,147,255),theme().keyEdge));
        C2D_DrawRectSolid(BROWSER_SCROLL_X+1,BROWSER_SCROLL_Y,0.82f,10,BROWSER_SCROLL_H,themed(C2D_Color32(224,223,217,255),theme().canvas));
        if(count>0)
        {
            const float y=browserThumbY(),h=browserThumbHeight();
            C2D_DrawRectSolid(BROWSER_SCROLL_X+2,y,0.90f,8,h,COLOR_LAURA);
            C2D_DrawRectSolid(BROWSER_SCROLL_X+3,y+1,0.91f,1,std::max(0.0f,h-2),C2D_Color32(140,156,111,255));
        }
        const char* labels[]={mainMenuEnglish?"Open":"Abrir",mainMenuEnglish?"Duplicate":"Duplicar",
            mainMenuEnglish?"Rename":"Renombrar",mainMenuEnglish?"Delete":"Eliminar"};
        const bool valid=count>0 && fileBrowserSelection>=0 && fileBrowserSelection<count;
        const bool protectedFile=valid && isProtectedLicensePath(fileBrowserEntries[fileBrowserSelection]);
        const bool recoveryFile=valid && fileBrowserEntries[fileBrowserSelection]=="recovery.rtf";
        for(int i=0;i<4;++i)
        {
            const float x=BROWSER_ACTION_X+(i%2)*BROWSER_ACTION_STEP_X,y=BROWSER_ACTION_Y+(i/2)*BROWSER_ACTION_STEP_Y;
            const bool enabled=valid && (i==0 || (!protectedFile && (!recoveryFile || i==3)));
            const bool focused=enabled && fileBrowserAction==i;
            const float pulse=0.5f+0.5f*std::sin(static_cast<float>(osGetTime()%1200)*6.2831853f/1200.0f);
            const u32 accent=i==3?C2D_Color32(190,82,82,255):COLOR_LAURA;
            const float amount=focused?0.17f+0.31f*pulse:0.0f;
            const u32 top=blendRgb(themed(C2D_Color32(245,243,247,255),C2D_Color32(79,79,76,255)),accent,amount);
            const u32 bottom=blendRgb(themed(C2D_Color32(213,212,219,255),C2D_Color32(54,54,52,255)),accent,amount);
            const u32 edge=themed(C2D_Color32(150,149,153,255),C2D_Color32(87,88,84,255));
            drawStartRoundedFace(x,y,BROWSER_ACTION_W,BROWSER_ACTION_H,6,edge,edge,0.70f);
            drawStartRoundedFace(x+1,y+1,BROWSER_ACTION_W-2,BROWSER_ACTION_H-2,5,top,bottom,0.74f);
            drawInterfaceBold(labels[i],x+4,y+1,BROWSER_ACTION_W-8,BROWSER_ACTION_H-2,0.67f,
                              enabled?theme().ink:theme().secondary,0.92f,true);
        }
        drawStartCloseBar(true);
    }

    void reset3DSliderAnchor()
    {
        sliderLastPosition=std::max(0.0f,std::min(1.0f,osGet3DSliderState()));
        sliderLastAppliedSize=std::max(MIN_FONT_SIZE,
                                       std::min(MAX_FONT_SIZE,
                                           hasSelection?getCursorStyle().size:typingFontSize));
        sliderCalibrated=true;
        sliderMovementActive=false;
        sliderUndoPushed=false;
        sizeIndicatorVisible=false;
        sizeIndicatorUntil=0;
    }

    float snapFontSize(float size)
    {
        size=std::max(MIN_FONT_SIZE,std::min(MAX_FONT_SIZE,size));
        float best=FONT_SIZE_STEPS[0];
        float distance=std::fabs(size-best);
        for(std::size_t i=1;i<sizeof(FONT_SIZE_STEPS)/sizeof(FONT_SIZE_STEPS[0]);++i)
        {
            const float d=std::fabs(size-FONT_SIZE_STEPS[i]);
            if(d<distance) { best=FONT_SIZE_STEPS[i]; distance=d; }
        }
        return best;
    }

    // Slider edits change formatting or reading size, never document text.
    void rebuildSliderLayout(bool printLayoutChanged)
    {
        const bool countsWereDirty=documentCountsDirty;
        const bool pagesWereDirty=documentPagesDirty;
        buildVisualLines();
        documentCountsDirty=countsWereDirty;
        documentPagesDirty=pagesWereDirty || printLayoutChanged;
    }

    void applySliderFontSize(float size)
    {
        size=snapFontSize(size);
        if(std::fabs(size-sliderLastAppliedSize)<0.01f) return;
        if(plainTextMode)
        {
            plainViewSize=size; syncTypingStyleToCursor(); sliderLastAppliedSize=size;
            // TXT reading size does not change its printed A4 layout.
            preferredVerticalColumn=-1; rebuildSliderLayout(false); updateScroll(); cursorLastMoved=osGetTime(); return;
        }

        if(hasSelection && !sliderUndoPushed)
        {
            pushUndo();
            sliderUndoPushed=true;
        }
        typingFontSize=size;
        if(hasSelection)
        {
            const std::size_t a=selectionStart(),b=selectionEnd();
            for(std::size_t p=a;p<b;p=nextUTF8(document,p))
            {
                if(isSeparator(document[p])) continue;
                TextStyle style=getCharacterStyleAt(p);
                style.size=size;
                characterStyles[p]=style;
            }
            markModified();
        }
        sliderLastAppliedSize=size;
        preferredVerticalColumn=-1;
        // Fully styled RTF characters do not inherit the current typing size.
        // Empty visual lines use live cursor metrics, so updateScroll is still needed.
        if(hasSelection || layoutUsesTypingStyle || visualLines.empty())
            rebuildSliderLayout(true);
        else if(document.find('\v')!=std::string::npos)
            // A leading soft break can use the typing style for its printed height.
            documentPagesDirty=true;
        updateScroll();
        cursorLastMoved=osGetTime();
    }

    void process3DSlider(u64 now)
    {
        const float position=std::max(0.0f,std::min(1.0f,osGet3DSliderState()));
        if(!sliderCalibrated)
        {
            sliderLastPosition=position;
            sliderLastAppliedSize=hasSelection?getCursorStyle().size:typingFontSize;
            sliderCalibrated=true;
            return;
        }

        if(sliderLastPosition<0.0f) sliderLastPosition=position;
        const float previousPosition=sliderLastPosition;
        const float movement=std::fabs(position-previousPosition);
        sliderLastPosition=position;

        if(movement>0.0005f)
        {
            // Una pausa breve separa dos gestos del slider. Durante un mismo
            // gesto se conserva un único punto de Deshacer.
            if(!sliderMovementActive || now-sliderLastMovementTime>250)
                sliderUndoPushed=false;
            sliderMovementActive=true;
            sliderLastMovementTime=now;
            if(!sizeIndicatorVisible || now>=sizeIndicatorUntil+SIZE_INDICATOR_SLIDE_MS)
                sizeIndicatorStart=now;
            else if(now>=sizeIndicatorUntil)
                sizeIndicatorStart=now-(SIZE_INDICATOR_SLIDE_MS-std::min(SIZE_INDICATOR_SLIDE_MS,now-sizeIndicatorUntil));
            sizeIndicatorVisible=true;
            sizeIndicatorUntil=now+2000;
        }

        if(sliderMovementActive)
        {
            // El recorrido físico completo representa siempre 8–48 pt;
            // no depende del tamaño ni de la posición al iniciar el editor.
            const std::size_t count=sizeof(FONT_SIZE_STEPS)/sizeof(FONT_SIZE_STEPS[0]);
            const std::size_t stop=static_cast<std::size_t>(std::floor(position*(count-1)+0.5f));
            applySliderFontSize(FONT_SIZE_STEPS[std::min(stop,count-1)]);
        }

        if(sizeIndicatorVisible && now>=sizeIndicatorUntil+SIZE_INDICATOR_SLIDE_MS)
            sizeIndicatorVisible=false;
    }

    void drawClipboardFeedback(u64 now)
    {
        if(clipboardFeedback==ClipboardFeedback::None) return;
        const bool screenshotSaved=clipboardFeedback==ClipboardFeedback::CameraSaved;
        const bool cameraPreview=clipboardFeedback==ClipboardFeedback::Camera;
        const u64 hold=clipboardFeedback==ClipboardFeedback::DocumentSaved?SAVE_SUCCESS_HOLD_MS:(cameraPreview || clipboardFeedback==ClipboardFeedback::Locked)?CAPTURE_ICON_HOLD:screenshotSaved?1100:0;
        const u64 fade=(cameraPreview || clipboardFeedback==ClipboardFeedback::Locked)?CAPTURE_ICON_FADE:clipboardFeedback==ClipboardFeedback::DocumentSaved?440:650;
        const u64 duration=hold+fade;
        if(clipboardFeedbackFirstFrame)
        {
            clipboardFeedbackStart=now;
            clipboardFeedbackFirstFrame=false;
        }
        const u64 elapsed=now-clipboardFeedbackStart;
        if(elapsed>=duration)
        {
            clipboardFeedback=ClipboardFeedback::None;
            return;
        }
        const u8 alpha=elapsed<hold?255:static_cast<u8>(255u*(duration-elapsed)/fade);
        const u32 ink=withAlpha(themed(C2D_Color32(48,48,48,255),theme().ink),alpha);
        const u32 paper=withAlpha(themed(C2D_Color32(221,221,221,255),theme().key),alpha);
        const u32 frame=(COLOR_LAURA&0x00ffffffu)|(static_cast<u32>(alpha)<<24);
        constexpr int side=26,displaySide=48,innerSide=34,border=2;
        constexpr float inset=(displaySide-innerSide)*0.5f;
        const bool saved=screenshotSaved;
        const bool documentSaved=clipboardFeedback==ClipboardFeedback::DocumentSaved;
        const float top=120.0f-displaySide*0.5f;
        constexpr float labelScale=0.50f,gap=3.0f,padding=9.0f;
        const char* label=mainMenuEnglish?"Screenshot saved":"Captura guardada";
        const float labelWidth=saved?std::ceil(measureTextWidthAtScale(label,labelScale)):0.0f;
        const float panelWidth=saved?displaySide+gap+labelWidth+padding:displaySide;
        const float panelLeft=std::floor(200.0f-panelWidth*0.5f);
        const float left=panelLeft+inset,innerTop=top+inset;

        // Paint disjoint regions so the border, margin and raster mask fade uniformly.
        C2D_DrawRectSolid(panelLeft,top,0.995f,panelWidth,border,frame);
        C2D_DrawRectSolid(panelLeft,top+displaySide-border,0.995f,panelWidth,border,frame);
        C2D_DrawRectSolid(panelLeft,top+border,0.995f,border,displaySide-2*border,frame);
        C2D_DrawRectSolid(panelLeft+panelWidth-border,top+border,0.995f,border,displaySide-2*border,frame);
        if(clipboardFeedback==ClipboardFeedback::PlainText)
        {
            C2D_DrawRectSolid(panelLeft+border,top+border,0.995f,panelWidth-2*border,displaySide-2*border,paper);
            constexpr float scale=0.65f;
            const float width=measureTextWidthAtScale("TXT",scale)+0.55f;
            drawBoldText("TXT",panelLeft+(panelWidth-width)*0.5f,
                centeredLabelY(top,displaySide,scale),scale,ink,0.996f);
            return;
        }
        C2D_DrawRectSolid(panelLeft+border,top+border,0.995f,panelWidth-2*border,inset-border,paper);
        C2D_DrawRectSolid(panelLeft+border,innerTop+innerSide,0.995f,panelWidth-2*border,inset-border,paper);
        C2D_DrawRectSolid(panelLeft+border,innerTop,0.995f,inset-border,innerSide,paper);
        C2D_DrawRectSolid(left+innerSide,innerTop,0.995f,
                          panelWidth-border-inset-innerSide,innerSide,paper);
        if(saved)
            drawText(label,panelLeft+displaySide+gap,centeredLabelY(top,displaySide,labelScale),
                     labelScale,ink,0.996f);
        // Rasterize the compact icon once into non-overlapping horizontal runs.
        // Every pixel belongs to exactly one color, so the fade is uniform.
        using Mask=std::array<std::array<bool,side>,side>;
        static const auto masks=[]()
        {
            std::array<Mask,7> result{};
            for(int type=0;type<7;++type)
                for(int y=0;y<side;++y)
                    for(int x=0;x<side;++x)
                    {
                        const float px=x+0.5f-side*0.5f,py=y+0.5f-side*0.5f;
                        auto line=[&](float ax,float ay,float bx,float by)
                        {
                            const float dx=bx-ax,dy=by-ay;
                            const float t=std::max(0.0f,std::min(1.0f,((px-ax)*dx+(py-ay)*dy)/(dx*dx+dy*dy)));
                            const float ex=px-ax-t*dx,ey=py-ay-t*dy;
                            return ex*ex+ey*ey<=1.0f;
                        };
                        auto rect=[&](float rx,float ry,float w,float h)
                        {
                            return line(rx,ry,rx+w,ry)||line(rx+w,ry,rx+w,ry+h)||
                                   line(rx+w,ry+h,rx,ry+h)||line(rx,ry+h,rx,ry);
                        };
                        bool mark=false;
                        if(type==0)
                        {
                            // Equal rounded squares; the foreground square hides
                            // the overlapping portion of the rear outline.
                            auto distance=[&](float cx,float cy)
                            {
                                constexpr float half=7.0f,radius=2.5f;
                                const float dx=std::fabs(px-cx)-(half-radius);
                                const float dy=std::fabs(py-cy)-(half-radius);
                                const float ax=std::max(0.0f,dx),ay=std::max(0.0f,dy);
                                return std::sqrt(ax*ax+ay*ay)+std::min(0.0f,std::max(dx,dy))-radius;
                            };
                            const float back=distance(-3.0f,-3.0f),front=distance(3.0f,3.0f);
                            mark=std::fabs(front)<=0.95f || (front>0.95f && std::fabs(back)<=0.95f);
                        }
                        else if(type==1)
                        {
                            for(int sign=-1;sign<=1;sign+=2)
                            {
                                const float dx=px+8,dy=py-sign*7;
                                mark=mark||std::fabs(std::sqrt(dx*dx+dy*dy)-3.4f)<=1.0f||
                                    line(-5,sign*5,11,-sign*10);
                            }
                        }
                        else if(type==2)
                            mark=line(-4,-9,-9,-9)||line(-9,-9,-9,11)||line(-9,11,9,11)||
                                 line(9,11,9,-9)||line(9,-9,4,-9)||rect(-4,-11.5f,8,5.5f)||
                                 line(-5,-1,5,-1)||line(-5,4,5,4);
                        else if(type==6)
                        {
                            const bool shackle=py<=0 && std::fabs(std::sqrt(px*px+(py+3)*(py+3))-6.0f)<=1.2f;
                            const bool legs=std::fabs(std::fabs(px)-6.0f)<=1.1f && py>=-3 && py<=1;
                            const bool body=px>=-9 && px<=9 && py>=0 && py<=10;
                            const bool keyhole=std::fabs(px)<=1.1f && py>=3 && py<=7;
                            mark=shackle||legs||(body&&!keyhole);
                        }
                        else if(type==5)
                        {
                            const bool body=px>=-11 && px<=11 && py>=-11 && py<=11 && px+py>=-18;
                            const bool shutter=px>=-5 && px<=7 && py<=-3;
                            const bool labelArea=px>=-7 && px<=7 && py>=2 && py<=9;
                            const bool shutterSlot=px>=2 && px<=4 && py>=-10 && py<=-5;
                            mark=(body && !shutter && !labelArea) || (body && shutterSlot);
                        }
                        else
                        {
                            const float radius=std::sqrt(px*px+(py-1)*(py-1));
                            mark=line(-11,-6,-5,-6)||line(-5,-6,-3,-10)||line(-3,-10,3,-10)||
                                 line(3,-10,5,-6)||line(5,-6,11,-6)||line(11,-6,11,9)||
                                 line(11,9,-11,9)||line(-11,9,-11,-6)||std::fabs(radius-4.5f)<=1.0f;
                            if(type==4) mark=mark||line(-11,-11,11,11);
                        }
                        result[type][y][x]=mark;
                    }
            return result;
        }();
        const int maskIndex=clipboardFeedback==ClipboardFeedback::Locked?6:documentSaved?5:static_cast<int>(saved?ClipboardFeedback::Camera:clipboardFeedback)-1;
        const auto& mask=masks[maskIndex];
        for(int y=0;y<side;++y)
            for(int x=0;x<side;)
            {
                const bool mark=mask[y][x];
                int end=x+1;
                while(end<side && mask[y][end]==mark) ++end;
                const int x0=x*innerSide/side,x1=end*innerSide/side;
                const int y0=y*innerSide/side,y1=(y+1)*innerSide/side;
                C2D_DrawRectSolid(left+x0,innerTop+y0,0.995f,x1-x0,y1-y0,mark?ink:paper);
                x=end;
            }
    }

    bool captureModalVisible()
    {
        return captureStage!=CaptureStage::None && captureStage!=CaptureStage::Preview;
    }
    void discardCapture()
    {
        captureStage=CaptureStage::None;
        capturePixels.clear(); captureName.clear();
        menuTouchLatch=(hidKeysHeld()&KEY_TOUCH)!=0;
    }
    void requestCaptureName()
    {
        if(clipboardFeedback==ClipboardFeedback::Camera)
            clipboardFeedback=ClipboardFeedback::None;
        SwkbdState keyboardState; char input[128]={0};
        swkbdInit(&keyboardState,SWKBD_TYPE_NORMAL,2,48);
        swkbdSetButton(&keyboardState,SWKBD_BUTTON_LEFT,mainMenuEnglish?"Cancel":"Cancelar",false);
        swkbdSetButton(&keyboardState,SWKBD_BUTTON_RIGHT,mainMenuEnglish?"OK":"Aceptar",true);
        swkbdSetHintText(&keyboardState,mainMenuEnglish?"Screenshot name":"Nombre de la captura");
        if(!captureName.empty()) swkbdSetInitialText(&keyboardState,captureName.c_str());
        if(swkbdInputText(&keyboardState,input,sizeof(input))!=SWKBD_BUTTON_CONFIRM)
        { discardCapture(); return; }
        if(!Capture_NormalizeName(input,captureName)) captureStage=CaptureStage::Invalid;
        else if(Capture_NameExists(captureName)) captureStage=CaptureStage::Collision;
        else captureStage=CaptureStage::Confirm;
        captureSelection=1;
        menuTouchLatch=(hidKeysHeld()&KEY_TOUCH)!=0;
    }
    bool captureAllowed(u64 now)
    {
        return captureStage==CaptureStage::None && !mainMenuOpen && !manualOpen && !aboutOpen &&
            !searchReplaceOpen && !fileBrowserOpen && !saveNameConfirmationOpen &&
            !fileOpenConfirmationOpen && confirmationAction==0 && pendingConfirmationChoice==-2 &&
            !formatDropdown && !dropdownSliding(now) &&
            !startSlide.moving(now) && !formatSlide.moving(now) && !searchSlide.moving(now) &&
            !browserSlide.moving(now) && !confirmSlide.moving(now);
    }
    void takeDocumentCapture()
    {
        const ScopedLightRendering lightCapture;
        if(!C3D_FrameBegin(C3D_FRAME_SYNCDRAW))
        { showClipboardFeedback(ClipboardFeedback::CameraDenied); return; }
        C2D_TextBufClear(textBuffer);
        C2D_TargetClear(topScreen,COLOR_CREMA); C2D_SceneBegin(topScreen);
        drawPage(); drawDocument(true);
        C3D_FrameEnd(0);
        if(!Capture_ReadTop(topScreen,capturePixels))
        { showClipboardFeedback(ClipboardFeedback::CameraDenied); return; }
        captureName.clear(); captureStage=CaptureStage::Preview; capturePreviewStart=osGetTime();
        showClipboardFeedback(ClipboardFeedback::Camera);
    }
    void finishCaptureChoice(int choice)
    {
        const auto previous=captureStage;
        if(previous==CaptureStage::Confirm)
        {
            if(choice!=0){discardCapture();return;}
            const auto result=Capture_Save(capturePixels,captureName);
            if(result==CaptureResult::Exists){captureStage=CaptureStage::Collision;return;}
            if(result==CaptureResult::Saved)
            {
                discardCapture();
                showClipboardFeedback(ClipboardFeedback::CameraSaved);
                return;
            }
            captureStage=result==CaptureResult::AlbumError?CaptureStage::AlbumError:CaptureStage::Error;
            showClipboardFeedback(ClipboardFeedback::CameraDenied); return;
        }
        if((previous==CaptureStage::Collision || previous==CaptureStage::Invalid) && choice==0)
        { requestCaptureName(); return; }
        discardCapture();
    }

    void drawSizeIndicator(u64 now)
    {
        if(!sizeIndicatorVisible || now>=sizeIndicatorUntil+SIZE_INDICATOR_SLIDE_MS) return;
        const float in=std::min(1.0f,static_cast<float>(now-sizeIndicatorStart)/SIZE_INDICATOR_SLIDE_MS);
        const float out=now<sizeIndicatorUntil?0.0f:std::min(1.0f,static_cast<float>(now-sizeIndicatorUntil)/SIZE_INDICATOR_SLIDE_MS);
        const float x=400.0f-42.0f*(in*(1.0f-out)),y=138.0f,size=42.0f;
        C2D_DrawRectSolid(x,y,0.985f,size,size,COLOR_LAURA);
        C2D_DrawRectSolid(x,y,0.986f,size,2.0f,COLOR_BLANCO);
        C2D_DrawRectSolid(x,y+size-2.0f,0.986f,size,2.0f,COLOR_BLANCO);
        C2D_DrawRectSolid(x,y,0.986f,2.0f,size,COLOR_BLANCO);
        C2D_DrawRectSolid(x+size-2.0f,y,0.986f,2.0f,size,COLOR_BLANCO);
        char label[8];
        std::snprintf(label,sizeof(label),"%.0f",sliderLastAppliedSize);
        C2D_Text t;
        C2D_TextParse(&t,textBuffer,label);
        C2D_TextOptimize(&t);
        float w=0.0f,h=0.0f;
        C2D_TextGetDimensions(&t,0.52f,0.52f,&w,&h);
        C2D_DrawText(&t,C2D_WithColor,x+(size-w)*0.5f,y+(size-h)*0.5f,
                     0.99f,0.52f,0.52f,COLOR_BLANCO);
    }

    void resetDocumentForNewFile()
    {
        // Preserve the session clipboard, including its rich-text and list metadata.
        persistDocumentView();
        plainTextMode=false; plainListStyle=0; plainViewSize=12.0f; plainViewFamily=FONT_LIBERATION;
        document.clear();
        currentFilePath.clear();
        documentModified=false;
        cursorPosition=firstVisibleLine=0;
        preferredVerticalColumn=-1;
        paragraphIndents.clear();
        paragraphIndents[0]=0;
        paragraphListIds.clear();
        paragraphTextStyles.clear();
        paragraphAlignments.clear();
        paragraphAlignments[0]=0;
        paragraphLineSpacing.clear();
        paragraphLineSpacing[0]=1.0f;
        characterStyles.clear();
        hasSelection=selectionMode=false;
        selectionAnchor=0;
        boldEnabled=italicEnabled=underlineEnabled=false;
        typingFontSize=defaultFontSize;
        typingFamily=defaultFontFamily;
        typingTextColor=COLOR_CARBON;
        typingBackgroundColor=COLOR_BLANCO;
        undoHistory.clear();
        redoHistory.clear();
        pendingDeadKey.clear();
        buildVisualLines();
        markModified();
    }

    // One geometry source for rendering and stylus hit testing.
    constexpr float START_BANNER_Y=0.0f,START_BANNER_H=29.0f;
    constexpr float START_CLOSE_Y=208.0f,START_CLOSE_H=32.0f;
    KeyRect startMenuButtonRect(int index)
    {
        return {2.0f+(index%2)*159.0f,32.0f+(index/2)*44.0f,157.0f,42.0f};
    }

    // Rounded bevel primitives for the native-inspired Start layout.
    // Row strips are used only in the corners; the center is a single gradient.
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

    // Native System Settings reference: approximately 87% of the 320x240 screen
    // width and 85% of its height. The bottom row shares the modal's corners.
    constexpr int NEW_NOTICE_X=22,NEW_NOTICE_Y=18,NEW_NOTICE_W=276,NEW_NOTICE_H=204;
    constexpr int NEW_NOTICE_BUTTON_Y=NEW_NOTICE_Y+NEW_NOTICE_H-41;
    constexpr int EXIT_NOTICE_BUTTON_W=NEW_NOTICE_W/3;
    int nativeNoticeTouchChoice(float x,float y,bool threeChoices=false)
    {
        if(x<NEW_NOTICE_X || x>=NEW_NOTICE_X+NEW_NOTICE_W ||
           y<NEW_NOTICE_BUTTON_Y || y>=NEW_NOTICE_Y+NEW_NOTICE_H) return -1;
        return threeChoices?2-std::min(2,static_cast<int>(x-NEW_NOTICE_X)/EXIT_NOTICE_BUTTON_W):(x<160?1:0);
    }
    void drawWarningHeading(float y,u32 ink)
    {
        // Center the title as a group with its yellow, black-bordered warning triangle.
        const char* title=uiText("AVISO");
        const float titleWidth=measureTextWidthAtScale(title,0.78f);
        const float titleX=(320-titleWidth-31)*0.5f;
        const float cx=titleX+12,ty=y+13;
        const u32 black=C2D_Color32(19,19,19,255),yellow=C2D_Color32(255,220,37,255);
        for(int row=0;row<24;++row)
        {
            const float half=0.7f+row*0.51f;
            C2D_DrawRectSolid(cx-half,ty+row,0.980f,2*half,1,black);
            if(row>=4 && row<21)
            {
                const float inner=std::max(0.0f,half-2.5f);
                if(inner>0) C2D_DrawRectSolid(cx-inner,ty+row,0.981f,2*inner,1,yellow);
            }
        }
        C2D_DrawRectSolid(cx-1.2f,ty+8,0.984f,2.4f,8,black);
        C2D_DrawCircleSolid(cx,ty+19,0.984f,1.4f,black);
        drawInterfaceBold(title,titleX+31,y+7,titleWidth+5,36,0.78f,ink,0.985f,true);
    }
    void drawNativeNotice(int kind,int selection)
    {
        constexpr float x=NEW_NOTICE_X,y=NEW_NOTICE_Y,w=NEW_NOTICE_W,h=NEW_NOTICE_H,radius=15;
        const u32 ink=themed(C2D_Color32(50,50,52,255),C2D_Color32(238,238,235,255));
        const u32 edge=themed(C2D_Color32(177,175,179,255),C2D_Color32(87,88,84,255));
        const u32 top=themed(C2D_Color32(250,248,250,255),C2D_Color32(65,65,63,255));
        const u32 bottom=themed(C2D_Color32(231,229,234,255),C2D_Color32(48,48,47,255));
        drawStartRoundedFace(x,y+2,w,h,radius,C2D_Color32(35,35,35,90),C2D_Color32(35,35,35,90),0.950f);
        drawStartRoundedFace(x,y,w,h,radius,edge,edge,0.960f);
        drawStartRoundedFace(x+1,y+1,w-2,h-2,radius-1,top,bottom,0.970f);

        drawWarningHeading(y,ink);

        if(kind==2 || kind==3)
        {
            if(kind==3)
            {
                drawInterfaceBold(mainMenuEnglish?"Document saved.":"Documento guardado.",x+10,y+73,w-20,70,0.84f,ink,0.985f,true);
                return;
            }
            const bool overwriting=!saveTextWarning && saveNameConfirmed && saveNameExists && !saveOverwriteConfirmed;
            if(!overwriting)
                drawInterfaceBold(pendingSaveName.c_str(),x+9,y+48,w-18,33,0.78f,ink,0.985f,true);
            if(saveTextWarning)
            {
                drawInterfaceBold(mainMenuEnglish?"The saved document will contain":"El documento guardado sólo",x+9,y+85,w-18,44,0.56f,ink,0.985f,true,
                                  mainMenuEnglish?"only the text and lose its formatting.":"contendrá el texto y perderá su formato.");
                drawInterfaceBold(mainMenuEnglish?"Do you want to continue?":"¿Quieres continuar?",x+9,y+132,w-18,24,0.61f,ink,0.985f,true);
            }
            else if(overwriting)
            {
                drawInterfaceBold(mainMenuEnglish?"A file with this name":"Ya existe un archivo",
                    x+12,y+48,w-24,49,0.78f,ink,0.985f,true,
                    mainMenuEnglish?"already exists.":"con este nombre.");
                drawInterfaceBold(mainMenuEnglish?"Its previous contents":"Su contenido anterior",
                    x+12,y+104,w-24,49,0.78f,ink,0.985f,true,
                    mainMenuEnglish?"will be replaced.":"será reemplazado.");
            }
            else drawInterfaceBold(mainMenuEnglish?"Is this correct?":"¿Está correcto?",x+9,y+100,w-18,34,0.75f,ink,0.985f,true);
        }
        else if(kind==5)
        {
            drawInterfaceBold(captureName.c_str(),x+9,y+48,w-18,33,0.78f,ink,0.985f,true);
            drawInterfaceBold(mainMenuEnglish?"Is this correct?":"¿Está correcto?",x+9,y+100,w-18,34,0.75f,ink,0.985f,true);
        }
        else if(kind==6)
        {
            drawInterfaceBold(mainMenuEnglish?"Laura detected an":"Laura detectó un",x+12,y+43,w-24,47,0.70f,ink,0.985f,true,
                              mainMenuEnglish?"unexpected shutdown.":"cierre inesperado.");
            drawInterfaceBold(mainMenuEnglish?"Recover the latest":"¿Quieres recuperar",x+12,y+98,w-24,37,0.69f,ink,0.985f,true,
                              mainMenuEnglish?"autosave?":"el último guardado");
            if(!mainMenuEnglish)
                drawInterfaceBold("automático?",x+12,y+135,w-24,22,0.69f,ink,0.985f,true);
        }
        else if(kind==4 && documentModified)
        {
            drawInterfaceBold(mainMenuEnglish?"There are unsaved changes.":"Hay cambios sin guardar.",
                              x+12,y+57,w-24,48,0.68f,ink,0.985f,true);
            drawInterfaceBold(mainMenuEnglish?"Save before exiting?":"¿Guardar antes de salir?",
                              x+12,y+105,w-24,34,0.70f,ink,0.985f,true);
        }
        else if(kind==0 || kind==4)
        {
            drawInterfaceBold(mainMenuEnglish?"All unsaved changes":"Se perderán todos los",
                              x+12,y+57,w-24,52,0.68f,ink,0.985f,true,
                              mainMenuEnglish?"will be lost.":"cambios no guardados.");
            drawInterfaceBold(uiText("¿Quieres proceder?"),x+12,y+113,w-24,30,0.70f,ink,0.985f,true);
        }
        else if(fileOperation==4)
        {
            drawInterfaceBold(pendingBrowserName.c_str(),x+9,y+49,w-18,25,0.67f,ink,0.985f,true);
            C2D_DrawRectSolid(158,y+77,0.985f,4,9,COLOR_LAURA);
            C2D_DrawTriangle(153,y+85,COLOR_LAURA,167,y+85,COLOR_LAURA,160,y+93,COLOR_LAURA,0.985f);
            drawInterfaceBold(pendingRenameName.c_str(),x+9,y+94,w-18,25,0.67f,ink,0.985f,true);
            drawInterfaceBold(mainMenuEnglish?"Is this correct?":"¿Está correcto?",x+10,y+126,w-20,26,0.63f,ink,0.985f,true);
        }
        else
        {
            const char* question=fileOperation==0?(mainMenuEnglish?"Open the document?":"¿Abrir el documento?"):
                fileOperation==1?(mainMenuEnglish?"Duplicate the document?":"¿Duplicar el documento?"):
                fileOperation==2?(mainMenuEnglish?"Delete the document?":"¿Eliminar el documento?"):
                (mainMenuEnglish?"This process cannot be undone.":"Este proceso no se puede deshacer.");
            drawInterfaceBold(question,x+10,y+48,w-20,34,0.69f,ink,0.985f,true);
            if(fileOperation==0)
                drawInterfaceBold(mainMenuEnglish?"Unsaved changes":"Se perderán los cambios",x+10,y+90,w-20,52,0.66f,ink,0.985f,true,
                                  mainMenuEnglish?"will be lost.":"no guardados.");
            else if(fileOperation==2)
                drawInterfaceBold(mainMenuEnglish?"All information":"Se perderá toda",x+10,y+90,w-20,52,0.66f,ink,0.985f,true,
                                  mainMenuEnglish?"will be lost.":"la información.");
            else if(fileOperation==3)
                drawInterfaceBold(mainMenuEnglish?"Do you wish to continue?":"¿Deseas continuar?",x+10,y+103,w-20,34,0.66f,ink,0.985f,true);
        }

        const float pulse=0.5f+0.5f*std::sin(static_cast<float>(osGetTime()%1200)*6.2831853f/1200.0f);
        const u32 neutralTop=themed(C2D_Color32(245,243,247,255),C2D_Color32(79,79,76,255));
        const u32 neutralBottom=themed(C2D_Color32(213,212,219,255),C2D_Color32(54,54,52,255));
        const bool threeChoices=kind==4 && documentModified;
        const int buttonCount=threeChoices?3:2;
        const float buttonWidth=w/buttonCount;
        for(int side=0;side<buttonCount;++side)
        {
            const int choice=threeChoices?2-side:(side==0?1:0);
            const bool focused=selection==choice;
            const u32 accent=choice==0?COLOR_LAURA:C2D_Color32(190,82,82,255);
            const float amount=focused?(darkVisual()?0.27f+0.22f*pulse:0.17f+0.31f*pulse):0.0f;
            const u32 a=blendRgb(neutralTop,accent,amount);
            const u32 b=blendRgb(neutralBottom,accent,amount);
            for(int row=0;row<39;++row)
            {
                const float yy=NEW_NOTICE_BUTTON_Y+1+row;
                const float dy=std::max(0.0f,yy+0.5f-(y+h-radius));
                const float inset=dy>0?std::ceil(radius-std::sqrt(std::max(0.0f,radius*radius-dy*dy))):1.0f;
                const float left=side==0?x+std::max(1.0f,inset):x+side*buttonWidth+0.5f;
                const float right=side==buttonCount-1?x+w-std::max(1.0f,inset):x+(side+1)*buttonWidth-0.5f;
                if(right>left) C2D_DrawRectSolid(left,yy,0.980f,right-left,1,blendRgb(a,b,row/38.0f));
            }
            const char* label=threeChoices?
                (side==0?(mainMenuEnglish?"Cancel":"Cancelar"):side==1?(mainMenuEnglish?"Discard":"Descartar"):(mainMenuEnglish?"Save":"Guardar")):
                (side==0?(mainMenuEnglish?"Cancel":"Cancelar"):(mainMenuEnglish?"Accept":"Aceptar"));
            const bool showGlyph=!threeChoices || side==0;
            const float diameter=threeChoices?14.0f:16.0f,gap=threeChoices?4.0f:6.0f;
            const float glyphWidth=showGlyph?diameter+gap:0.0f;
            const float maxScale=threeChoices?0.53f:0.58f;
            const float scale=std::min(maxScale,maxScale*(buttonWidth-glyphWidth-8.0f)/
                std::max(1.0f,measureTextWidthAtScale(label,maxScale)));
            const float textW=measureTextWidthAtScale(label,scale);
            const float bx=x+side*buttonWidth+(buttonWidth-glyphWidth-textW)*0.5f;
            const float cy=NEW_NOTICE_BUTTON_Y+20.0f;
            const float ccx=bx+diameter*0.5f,rr=diameter*0.5f-0.65f;
            if(showGlyph)
            {
                for(int n=0;n<24;++n)
                {
                    const float aa=6.2831853f*n/24,bb=6.2831853f*(n+1)/24;
                    C2D_DrawLine(ccx+rr*std::cos(aa),cy+rr*std::sin(aa),ink,
                                 ccx+rr*std::cos(bb),cy+rr*std::sin(bb),ink,1.0f,0.985f);
                }
                drawInterfaceBold(threeChoices || side==0?"B":"A",bx+2,cy-(diameter-4)*0.5f,
                                  diameter-4,diameter-4,0.40f,ink,0.986f,true);
            }
            drawText(label,bx+glyphWidth,centeredLabelY(NEW_NOTICE_BUTTON_Y,41,scale),scale,ink,0.986f);
        }
        C2D_DrawRectSolid(x+1,NEW_NOTICE_BUTTON_Y,0.982f,w-2,1,edge);
        for(int side=1;side<buttonCount;++side)
            C2D_DrawRectSolid(x+side*buttonWidth-0.5f,NEW_NOTICE_BUTTON_Y,0.982f,1,NEW_NOTICE_H-(NEW_NOTICE_BUTTON_Y-NEW_NOTICE_Y)-1,edge);
    }

    void drawNewDocumentNotice() { drawNativeNotice(0,confirmationSelection); }
    void drawExitNotice() { drawNativeNotice(4,confirmationSelection); }
    void drawRecoveryNotice() { drawNativeNotice(6,confirmationSelection); }
    void drawFileOpenConfirmation() { drawNativeNotice(1,fileOpenConfirmationSelection); }
    void drawSaveSuccessNotice() { drawNativeNotice(3,0); }

    void drawStartTile(const KeyRect& r,bool selected)
    {
        const u32 edge=selected?theme().focusBorder:themed(C2D_Color32(128,127,113,255),C2D_Color32(91,91,83,255));
        const u32 top=selected?actionFocusFace():themed(C2D_Color32(253,252,247,255),C2D_Color32(82,82,76,255));
        const u32 bottom=selected?blendRgb(top,themed(C2D_Color32(126,151,90,255),COLOR_LAURA),0.25f):
            themed(C2D_Color32(218,216,203,255),C2D_Color32(57,57,52,255));
        drawStartRoundedFace(r.x,r.y,r.width,r.height,6,edge,edge,0.70f);
        drawStartRoundedFace(r.x+1,r.y+1,r.width-2,r.height-2,5,
                            themed(COLOR_BLANCO,C2D_Color32(127,127,116,255)),edge,0.72f);
        drawStartRoundedFace(r.x+2,r.y+2,r.width-4,r.height-4,4,top,bottom,0.74f);
    }

    void drawStartCloseBar(bool back)
    {
        // The native System Settings close bar extends to the screen's bottom edge.
        // Extend the lower half off-screen to keep only the upper corners rounded.
        constexpr float x=0,w=320,radius=20;
        drawStartRoundedFace(x,START_CLOSE_Y,w,START_CLOSE_H+radius,radius,
                            C2D_Color32(191,188,183,255),C2D_Color32(96,98,102,255),0.75f);
        drawStartRoundedFace(x+1,START_CLOSE_Y+2,w-2,START_CLOSE_H+radius-2,radius-1,
                            C2D_Color32(136,135,140,255),C2D_Color32(103,105,109,255),0.77f);
        const u32 top=C2D_Color32(119,119,124,255),bottom=C2D_Color32(103,105,109,255);
        drawStartRoundedFace(x+2,START_CLOSE_Y+4,w-4,START_CLOSE_H+radius-4,radius-2,
                            top,bottom,0.79f);
        const char* label=back?(mainMenuEnglish?"Back":"Volver"):(mainMenuEnglish?"Close":"Cerrar");
        constexpr float scale=0.65f,diameter=17.0f,gap=7.0f;
        const float textWidth=measureTextWidthAtScale(label,scale);
        const float groupX=(w-diameter-gap-textWidth)*0.5f;
        const float cy=START_CLOSE_Y+START_CLOSE_H*0.5f;
        // White outline only: the native gray button gradient remains visible inside.
        constexpr int circleSegments=32;
        constexpr float tau=6.28318530718f,ringRadius=diameter*0.5f-0.75f;
        const float cx=groupX+diameter*0.5f;
        for(int i=0;i<circleSegments;++i)
        {
            const float a=tau*i/circleSegments,b=tau*(i+1)/circleSegments;
            C2D_DrawLine(cx+ringRadius*std::cos(a),cy+ringRadius*std::sin(a),COLOR_BLANCO,
                         cx+ringRadius*std::cos(b),cy+ringRadius*std::sin(b),COLOR_BLANCO,1.4f,0.90f);
        }
        drawInterfaceBold("B",groupX+2,cy-diameter*0.5f+2,diameter-4,diameter-4,
                          0.43f,COLOR_BLANCO,0.92f,true);
        drawText(label,groupX+diameter+gap,centeredLabelY(START_CLOSE_Y,START_CLOSE_H,scale),
                 scale,COLOR_BLANCO,0.92f);
    }

    // All eight pictograms share a 24x24 pixel box; no additional texture assets.
    void drawStartMenuIcon(int index,float x,float y,u32 ink,float scale=1.0f)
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

    void drawMainMenu()
    {
        C2D_DrawRectSolid(0,0,0.20f,320,240,theme().paper);
        constexpr float bannerMargin=3.0f;
        drawStartRoundedFace(bannerMargin,START_BANNER_Y,320-2*bannerMargin,START_BANNER_H,6,
                             C2D_Color32(140,156,111,255),C2D_Color32(54,72,35,255),0.24f);
        drawStartRoundedFace(bannerMargin+1,START_BANNER_Y+1,318-2*bannerMargin,START_BANNER_H-2,5,
                             COLOR_LAURA,COLOR_LAURA,0.26f);
        drawInterfaceBold(mainMenuEnglish?"Start Menu":"Menú de Inicio",8,START_BANNER_Y,304,
                          START_BANNER_H,0.82f,COLOR_PAPEL,0.92f,true);

        const char* first[]={
            mainMenuEnglish?"New":"Nuevo",
            mainMenuEnglish?"Open":"Abrir",
            mainMenuEnglish?"Save":"Guardar",
            mainMenuEnglish?"Save As":"Guardar Como",
            mainMenuEnglish?"User Manual":"Manual del",
            mainMenuEnglish?"Settings":"Ajustes",
            mainMenuEnglish?"About":"Acerca de",
            mainMenuEnglish?"Exit Program":"Salir del"
        };
        const char* second[]={mainMenuEnglish?"Document":"Documento",mainMenuEnglish?"Document":"Documento",nullptr,nullptr,
                              mainMenuEnglish?nullptr:"Usuario",nullptr,nullptr,
                              mainMenuEnglish?nullptr:"programa"};

        for(int i=0;i<8;++i)
        {
            const auto r=startMenuButtonRect(i);
            drawStartTile(r,i==mainMenuSelection);
            drawStartMenuIcon(i,r.x+7,r.y+(r.height-24)*0.5f,themed(COLOR_LAURA,theme().hint));
            C2D_DrawRectSolid(r.x+37,r.y+7,0.90f,1,r.height-14,themed(C2D_Color32(158,158,142,255),theme().infoBorder));
            drawInterfaceBold(first[i],r.x+43,r.y+2,r.width-48,r.height-4,0.65f,theme().ink,0.92f,false,second[i]);
        }
        drawStartCloseBar();

        // File browser is drawn separately by drawBottomScreen.
    }

    // Settings owns its own panel stack; Start remains underneath it.
    bool persistLanguage(bool english)
    {
        return writeAtomicTextFile(LANGUAGE_PATH,english?"EN":"ES");
    }

    void drawFlagLabel(const char* label,C2D_SpriteSheet flagSheet,float y,float h,float scale)
    {
        C2D_Image flag{};
        const bool hasFlag=getValidFirstSpriteImage(flagSheet,flag);
        const float flagH=14.0f,flagW=20.0f,gap=7.0f;
        const float labelW=measureTextWidthAtScale(label,scale);
        const float groupX=(320.0f-labelW-(hasFlag?flagW+gap:0.0f))*0.5f;
        if(hasFlag)
            C2D_DrawImageAt(flag,groupX,y+(h-flagH)*0.5f,0.91f,nullptr,
                flagW/static_cast<float>(flag.subtex->width),flagH/static_cast<float>(flag.subtex->height));
        drawText(label,groupX+(hasFlag?flagW+gap:0.0f),centeredLabelY(y,h,scale),scale,theme().ink,0.92f);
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
    void drawSettingsIcon(int index,float x,float y,u32 ink,float scale=1.0f)
    {
        constexpr float z=0.92f;
        const auto line=[&](float ax,float ay,float bx,float by,float thick=1.7f)
        { C2D_DrawLine(x+ax*scale,y+ay*scale,ink,x+bx*scale,y+by*scale,ink,thick*scale,z); };
        if(index==0)
        {
            C2D_Image flag{};
            if(getValidFirstSpriteImage(mainMenuEnglish?languageFlagES:languageFlagEN,flag))
                C2D_DrawImageAt(flag,x,y+3*scale,z,nullptr,24.0f*scale/flag.subtex->width,18.0f*scale/flag.subtex->height);
        }
        else if(index==1)
        {
            if(darkMode)
            {
                C2D_DrawCircleSolid(x+12*scale,y+12*scale,z,5.5f*scale,ink);
                for(int i=0;i<8;++i)
                {
                    const float a=i*0.7853981634f;
                    line(12+8*std::cos(a),12+8*std::sin(a),12+11*std::cos(a),12+11*std::sin(a));
                }
            }
            else
            {
                // Draw only the crescent: subtract the inner disk geometrically.
                // The button's gradient and focus color remain untouched.
                const float outerX=x+11*scale,outerY=y+12*scale,outerR=10.5f*scale;
                const float innerX=x+17*scale,innerY=y+7*scale,innerR=9.0f*scale;
                for(int row=static_cast<int>(std::floor(outerY-outerR));
                    row<static_cast<int>(std::ceil(outerY+outerR));++row)
                {
                    const float dy=row+0.5f-outerY;
                    if(std::fabs(dy)>=outerR) continue;
                    const float half=std::sqrt(outerR*outerR-dy*dy);
                    const float left=outerX-half,right=outerX+half;
                    const float cutDy=row+0.5f-innerY;
                    if(std::fabs(cutDy)>=innerR)
                        C2D_DrawRectSolid(left,row,z,right-left,1,ink);
                    else
                    {
                        const float cutHalf=std::sqrt(innerR*innerR-cutDy*cutDy);
                        const float a=std::min(right,innerX-cutHalf),b=std::max(left,innerX+cutHalf);
                        if(a>left) C2D_DrawRectSolid(left,row,z,a-left,1,ink);
                        if(right>b) C2D_DrawRectSolid(b,row,z,right-b,1,ink);
                    }
                }
            }
        }
        else if(index==2)
        {
            const float points[][2]={{7,23},{2,15},{2,12},{5,12},{8,16},{8,4},{10,2},{12,4},{12,11},{12,2},{14,1},{16,3},{16,11},{16,4},{18,3},{20,5},{20,12},{20,7},{22,6},{24,8},{24,16},{21,23},{7,23}};
            for(std::size_t i=1;i<sizeof(points)/sizeof(points[0]);++i)
                line(points[i-1][0],points[i-1][1],points[i][0],points[i][1]);
        }
        else
        {
            const float knobs[]={6,16,10};
            for(int i=0;i<3;++i)
            {
                const float xx=4+i*8.0f;
                line(xx,1,xx,23);
                C2D_DrawRectSolid(x+(xx-3)*scale,y+knobs[i]*scale,z+0.001f,6*scale,5*scale,ink);
            }
        }
    }
    void drawSettingsMenu()
    {
        C2D_DrawRectSolid(0,0,0.20f,320,240,theme().paper);
        drawStartRoundedFace(3,0,314,29,6,C2D_Color32(140,156,111,255),C2D_Color32(54,72,35,255),0.24f);
        drawStartRoundedFace(4,1,312,27,5,COLOR_LAURA,COLOR_LAURA,0.26f);
        drawInterfaceBold(mainMenuEnglish?"Settings":"Ajustes",8,0,304,29,0.82f,COLOR_PAPEL,0.92f,true);
        const char* first[]={mainMenuEnglish?"Cambiar":"Switch",mainMenuEnglish?(darkMode?"Light":"Dark"):"Modo",mainMenuEnglish?"Left-handed":"Modo",mainMenuEnglish?"Editor":"Preferencias"};
        const char* second[]={mainMenuEnglish?"idioma":"Language",mainMenuEnglish?"mode":(darkMode?"claro":"oscuro"),mainMenuEnglish?"mode":"zurdo",mainMenuEnglish?"preferences":"del editor"};
        for(int i=0;i<4;++i)
        {
            const auto r=settingsButtonRect(i);
            const bool focused=settingsFocus==i;
            drawStartTile(r,focused);
            drawSettingsIcon(i,r.x+9,r.y+(r.height-32.4f)*0.5f,themed(COLOR_LAURA,theme().hint),1.35f);
            C2D_DrawRectSolid(r.x+49,r.y+14,0.90f,1,r.height-28,theme().infoBorder);
            drawInterfaceBold(first[i],r.x+54,r.y+2,r.width-58,r.height-4,0.73f,theme().ink,0.92f,true,second[i]);
        }
        drawStartCloseBar(true);
    }
    KeyRect preferencesButtonRect(int index)
    {
        return {8.0f,61.0f+index*86.0f,304.0f,53.0f};
    }
    void drawPreferencesMenu()
    {
        C2D_DrawRectSolid(0,0,0.20f,320,240,theme().paper);
        drawStartRoundedFace(3,0,314,29,6,C2D_Color32(140,156,111,255),C2D_Color32(54,72,35,255),0.24f);
        drawStartRoundedFace(4,1,312,27,5,COLOR_LAURA,COLOR_LAURA,0.26f);
        drawInterfaceBold(mainMenuEnglish?"Editor Preferences":"Preferencias del Editor",8,0,304,29,0.82f,COLOR_PAPEL,0.92f,true);
        const char* labels[]={mainMenuEnglish?"Default font":"Fuente predeterminada",
                             mainMenuEnglish?"Default font size":"Tamaño de fuente predeterminado"};
        char size[24]; std::snprintf(size,sizeof(size),"%g pt",static_cast<double>(defaultFontSize));
        const char* values[]={FONT_NAMES[defaultFontFamily],size};
        for(int i=0;i<2;++i)
        {
            const auto r=preferencesButtonRect(i);
            drawInterfaceBold(labels[i],r.x,r.y-25,r.width,22,0.69f,theme().ink,0.80f,false);
            drawStartTile(r,preferencesFocus==i && preferencesControlFocus==0);
            if(preferencesFocus==i && preferencesControlFocus!=0)
            {
                const float left=preferencesControlFocus<0?r.x+3:r.x+r.width-35;
                drawStartTile({left,r.y+3,32,r.height-6},true);
            }
            if(i==0) drawFontNameInRect(defaultFontFamily,r.x+32,r.y+1,r.width-64,r.height-2,0.85f,theme().ink,0.96f);
            else drawInterfaceBold(values[i],r.x+32,r.y+1,r.width-64,r.height-2,1.05f,theme().ink,0.92f,true);
            const float cy=r.y+r.height*0.5f;
            // Citro2D's supported solid rectangle primitive: rasterized arrowheads.
            const u32 ink=theme().ink;
            for(int row=-7;row<=7;++row)
            {
                const float width=std::max(1.0f,13.0f*(1.0f-std::abs(row)/7.0f));
                C2D_DrawRectSolid(r.x+25-width,cy+row,0.92f,width,1.0f,ink);
                C2D_DrawRectSolid(r.x+r.width-25,cy+row,0.92f,width,1.0f,ink);
            }
        }
        drawStartCloseBar(true);
    }
    constexpr int PREF_FONT_X=32,PREF_FONT_Y=49,PREF_FONT_W=256,PREF_FONT_H=33,PREF_FONT_STEP=36;
    void drawPreferencesFontMenu()
    {
        const u32 ink=theme().ink;
        drawSelectorWindow(SMALL_SELECTOR);
        drawInterfaceBold(mainMenuEnglish?"Default font":"Fuente predeterminada",28,22,264,25,0.72f,ink,0.985f,true);
        for(int family=FONT_LIBERATION;family<FONT_COUNT;++family)
        {
            const float y=PREF_FONT_Y+(family-FONT_LIBERATION)*PREF_FONT_STEP;
            drawSelectorWindowTile(PREF_FONT_X,y,PREF_FONT_W,PREF_FONT_H,false,preferencesFontFocus==family);
            drawFontNameInRect(family,PREF_FONT_X,y,PREF_FONT_W,PREF_FONT_H,0.87f,ink,0.986f);
        }
        drawSelectorWindowBack(SMALL_SELECTOR);
    }
    void drawPreferencesSelector()
    {
        if(!preferencesSizeVisible) { drawPreferencesFontMenu(); return; }
        drawSelectorWindow(SMALL_SELECTOR);
        drawInterfaceBold(mainMenuEnglish?"Default font size":"Tamaño predeterminado",28,22,264,30,0.72f,theme().ink,0.985f,true);
        drawSizeSelectorControls(defaultFontSize,preferencesSizeFocus);
        drawSelectorWindowBack(SMALL_SELECTOR);
    }
    void setPreferencesOpen(bool open)
    {
        preferencesOpen=open;
        if(open) { preferencesFocus=0; preferencesControlFocus=0; }
        preferencesSlide.set(open,osGetTime(),open?240:200);
        menuTouchLatch=(hidKeysHeld()&KEY_TOUCH)!=0;
    }
    void setPreferencesFontOpen(bool open)
    {
        preferencesFontOpen=open;
        if(open) { preferencesSizeVisible=false; preferencesFontFocus=defaultFontFamily;  }
        preferencesFontSlide.set(open,osGetTime(),open?240:200);
        menuTouchLatch=(hidKeysHeld()&KEY_TOUCH)!=0;
    }
    void confirmPreferencesFont()
    {
        defaultFontFamily=preferencesFontFocus;
        persistEditorPreferences();
        setPreferencesFontOpen(false);
    }
    void changePreference(int index,int direction)
    {
        if(index==0)
        {
            const int count=FONT_COUNT-FONT_LIBERATION;
            defaultFontFamily=FONT_LIBERATION+(defaultFontFamily-FONT_LIBERATION+count+direction)%count;
        }
        else if(index==1) defaultFontSize=std::max(MIN_FONT_SIZE,std::min(MAX_FONT_SIZE,defaultFontSize+direction));
        persistEditorPreferences();
    }
    void setPreferencesSizeOpen(bool open)
    {
        preferencesSizeOpen=open;
        if(open) { preferencesSizeVisible=true; preferencesSizeFocus=208; }
        preferencesFontSlide.set(open,osGetTime(),open?240:200);
        menuTouchLatch=(hidKeysHeld()&KEY_TOUCH)!=0;
    }
    void activatePreferencesSize(int action)
    {
        preferencesSizeFocus=action;
        if(action==201 || action==202) changePreference(1,action==201?-1:1);
        else if(action==208)
        {
            editFontSizeManually(true);
            persistEditorPreferences();
            menuTouchLatch=(hidKeysHeld()&KEY_TOUCH)!=0;
        }
    }
    void activatePreference(int index)
    {
        if(index==0) setPreferencesFontOpen(true);
        else setPreferencesSizeOpen(true);
    }

    // Common 300x39 segmented selector, with separate selected and focused states.
    void drawTwoOptionSelector(float y,int selected,int focus)
    {
        const u32 edge=themed(C2D_Color32(177,175,179,255),C2D_Color32(87,88,84,255));
        const u32 top=themed(C2D_Color32(245,243,247,255),C2D_Color32(79,79,76,255));
        const u32 bottom=themed(C2D_Color32(213,212,219,255),C2D_Color32(54,54,52,255));
        drawStartRoundedFace(10,y,300,39,9,edge,edge,0.70f);
        const float pulse=0.5f+0.5f*std::sin(static_cast<float>(osGetTime()%1200)*6.2831853f/1200.0f);
        for(int i=0;i<2;++i)
        {
            const float amount=i==focus?0.26f+0.28f*pulse:i==selected?0.20f:0.0f;
            const u32 a=blendRgb(top,COLOR_LAURA,amount),b=blendRgb(bottom,COLOR_LAURA,amount);
            for(int row=0;row<37;++row)
            {
                const float dy=std::max({0.0f,8.0f-row-0.5f,row+0.5f-29.0f});
                const float inset=std::ceil(8.0f-std::sqrt(std::max(0.0f,64.0f-dy*dy)));
                const float x=i?160.5f:11+inset,right=i?309-inset:159.5f;
                C2D_DrawRectSolid(x,y+1+row,0.74f,right-x,1,blendRgb(a,b,row/36.0f));
            }
        }
    }

    void drawHandednessMenu()
    {
        C2D_DrawRectSolid(0,0,0.20f,320,240,theme().paper);
        drawStartRoundedFace(3,0,314,29,6,C2D_Color32(140,156,111,255),C2D_Color32(54,72,35,255),0.24f);
        drawStartRoundedFace(4,1,312,27,5,COLOR_LAURA,COLOR_LAURA,0.26f);
        drawInterfaceBold(mainMenuEnglish?"Left-handed mode":"Modo Zurdo",8,0,304,29,0.82f,COLOR_PAPEL,0.92f,true);
        constexpr float scale=0.60f;
        const u32 orange=themed(C2D_Color32(184,94,47,255),C2D_Color32(239,169,108,255)),ink=theme().ink;
        struct Part { const char* text; u32 color; bool bold; };
        const auto line=[&](float y,std::initializer_list<Part> parts)
        {
            float w=0; for(const auto& p:parts) w+=measureTextWidthAtScale(p.text,scale)+(p.bold?0.55f:0);
            const float fit=scale*std::min(1.0f,306.0f/std::max(1.0f,w));
            float x=(320-w*fit/scale)*0.5f;
            for(const auto& p:parts)
            {
                if(p.bold) drawBoldText(p.text,x,y,fit,p.color,0.92f);
                else drawText(p.text,x,y,fit,p.color,0.92f);
                x+=measureTextWidthAtScale(p.text,fit)+(p.bold?0.55f:0);
            }
        };
        if(mainMenuEnglish)
        {
            line(38,{{"Left-handed mode moves the",ink,false}});
            line(60,{{"modifiers",orange,true},{" to the ",ink,false},{"R",orange,false},{" and ",ink,false},{"ZR",orange,false}});
            line(82,{{"buttons.",ink,false}});
            line(111,{{"ENTER and BACKSPACE become",ink,false}});
            line(133,{{"L",ink,true},{" and ",ink,false},{"ZL",ink,true},{", respectively.",ink,false}});
        }
        else
        {
            line(38,{{"El modo zurdo permite mover",ink,false}});
            line(60,{{"los ",ink,false},{"modificadores",orange,true},{" hacia los",ink,false}});
            line(82,{{"botones ",ink,false},{"R",orange,false},{" y ",ink,false},{"ZR",orange,false},{".",ink,false}});
            line(111,{{"ENTER y RETROCEDER pasan",ink,false}});
            line(133,{{"a ser ",ink,false},{"L",ink,true},{" y ",ink,false},{"ZL",ink,true},{", respectivamente.",ink,false}});
        }
        drawTwoOptionSelector(163,leftHanded?0:1,handednessFocus);
        for(int i=0;i<2;++i)
            drawInterfaceBold(i==0?(mainMenuEnglish?"Left-handed":"Zurdo"):(mainMenuEnglish?"Right-handed":"Diestro"),10+i*150,164,150,37,0.68f,ink,0.92f,true);
        drawStartCloseBar(true);
    }

    void drawHandednessImage(bool left,float x)
    {
        C2D_Image image{};
        C2D_SpriteSheet sheet=(mainMenuEnglish?handednessEN:handednessES)[left?1:0];
        if(getValidFirstSpriteImage(sheet,image))
            C2D_DrawImageAt(image,x,0,1.0f,nullptr,400.0f/image.subtex->width,240.0f/image.subtex->height);
        else
        {
            C2D_DrawRectSolid(x,0,0.9999f,400,240,COLOR_BLANCO);
            drawCenteredText(mainMenuEnglish?"Diagram unavailable":"Gráfica no disponible",x+200,110,0.48f,COLOR_CARBON,1.0f);
        }
    }

    void drawHandednessTop(u64 now)
    {
        const float open=handednessSlide.value(now);
        if(open<=0.0f) return;
        if(open<1.0f || !handednessSwitch.moving(now))
        {
            // Entry and exit follow the submenu to/from the right, regardless of mode.
            drawHandednessImage(leftHanded,400.0f*(1.0f-open));
            return;
        }
        const float t=handednessSwitch.value(now);
        const float sign=leftHanded?-1.0f:1.0f;
        drawHandednessImage(previousHandedness,-sign*400.0f*t);
        drawHandednessImage(leftHanded,sign*400.0f*(1.0f-t));
    }

    void setSettingsOpen(bool open)
    {
        settingsOpen=open;
        if(open) { settingsFocus=0;  }
        settingsSlide.set(open,osGetTime(),open?240:200);
        menuTouchLatch=(hidKeysHeld()&KEY_TOUCH)!=0;
    }
    void setHandednessOpen(bool open)
    {
        handednessOpen=open;
        if(open) { handednessFocus=leftHanded?0:1; handednessSwitch.snap(true); }
        handednessSlide.set(open,osGetTime(),open?240:200);
        menuTouchLatch=(hidKeysHeld()&KEY_TOUCH)!=0;
    }
    void chooseHandedness(bool left,u64 now)
    {
        handednessFocus=left?0:1;
        if(left==leftHanded) return;
        previousHandedness=leftHanded; leftHanded=left;
        writeAtomicTextFile(HANDEDNESS_PATH,leftHanded?"LEFT":"RIGHT");
        handednessSwitch.snap(false); handednessSwitch.set(true,now,240);
        virtualShift=virtualAltGr=false;
        lastLPress=lastTouchShiftPress=0;
        nextEnterRepeat=nextPhysicalRepeat=0;
    }
    void activateSettings(int selection)
    {
        if(selection==0)
        {
            mainMenuEnglish=!mainMenuEnglish;
            persistLanguage(mainMenuEnglish);

        }
        else if(selection==1)
        {
            darkMode=!darkMode;
            writeAtomicTextFile(THEME_PATH,darkMode?"DARK":"LIGHT");

        }
        else if(selection==2) setHandednessOpen(true);
        else if(selection==3) setPreferencesOpen(true);
    }

    // Initial installation: upper LCD stays white; the names are endonyms.
    bool runInitialLanguageSelection()
    {
        int focus=0;
        while(aptMainLoop())
        {
            hidScanInput();
            const u32 pressed=hidKeysDown();
            if(pressed&(KEY_UP|KEY_DOWN)) focus=(pressed&KEY_UP)?0:1;
            bool chosen=(pressed&KEY_A)!=0;
            if(pressed&KEY_TOUCH)
            {
                touchPosition t; hidTouchRead(&t);
                if(t.px>=35 && t.px<=285)
                {
                    if(t.py>=87 && t.py<=129) { focus=0; chosen=true; }
                    else if(t.py>=142 && t.py<=184) { focus=1; chosen=true; }
                }
            }
            if(chosen)
            {
                mainMenuEnglish=focus==1;
                persistLanguage(mainMenuEnglish);
                // Consume the selecting key/touch before the welcome screen.
                while(aptMainLoop())
                {
                    hidScanInput();
                    if(!(hidKeysHeld()&(KEY_A|KEY_TOUCH))) break;
                    gspWaitForVBlank();
                }
                return true;
            }
            C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
            C2D_TextBufClear(textBuffer);
            C2D_TargetClear(topScreen,COLOR_BLANCO);
            C2D_SceneBegin(topScreen);
            C2D_TargetClear(bottomScreen,COLOR_CREMA);
            C2D_SceneBegin(bottomScreen);
            drawFullScreenPanel();
            drawCenteredText("Selecciona tu idioma",160,40,0.52f,COLOR_LAURA);
            drawCenteredText("Select your language",160,60,0.52f,COLOR_LAURA);
            for(int i=0;i<2;++i)
            {
                const float y=87.0f+i*55.0f;
                drawActionButton(35,y,250,42,i==focus);
                drawFlagLabel(i==0?"Español":"English",i==0?languageFlagES:languageFlagEN,y,42,0.64f);
            }
            drawCenteredText("A: seleccionar   /   A: select",160,222,NAVIGATION_HINT_SCALE,COLOR_LAURA);
            C3D_FrameEnd(0);
        }
        return false;
    }

    struct ManualRun { const char* text; u32 color; bool bold; bool italic; bool underline; };

    void drawManualToken(const std::string& token,float x,float y,float scale,const ManualRun& run)
    {
        const u32 ink=run.color==COLOR_CARBON?theme().ink:run.color==COLOR_LAURA?theme().hint:
            run.color==COLOR_NARANJA?themed(COLOR_NARANJA,C2D_Color32(239,169,108,255)):run.color;
        if(run.italic) drawItalicText(token.c_str(),x,y,scale,ink,0.88f);
        else drawText(token.c_str(),x,y,scale,ink,0.88f);
        if(run.bold)
        {
            if(run.italic) drawItalicText(token.c_str(),x+0.38f,y,scale,ink,0.89f);
            else drawText(token.c_str(),x+0.38f,y,scale,ink,0.89f);
        }
        if(run.underline)
        {
            const float width=measureTextWidthAtScale(token,scale);
            C2D_DrawRectSolid(x,y+11.5f*scale/0.44f,0.90f,std::max(1.0f,width),std::max(1.0f,1.2f*scale/0.44f),ink);
        }
    }

    using ManualParagraph=std::vector<ManualRun>;
    using ManualPageContent=std::vector<ManualParagraph>;
    using ManualSectionContent=std::vector<ManualPageContent>;
    const std::array<ManualSectionContent,4>& manualContents()
    {
        static const std::array<ManualSectionContent,4> spanish={{

            {
                {{{"«",COLOR_CARBON,false,false,false},{"Laura",COLOR_LAURA,true,false,false},{"» es un procesador de textos diseñado para Nintendo 3DS. Posee herramientas esenciales para la edición básica de texto:",COLOR_CARBON,false,false,false}},
                 {{"Formato de texto",COLOR_CARBON,true,false,false},{": ",COLOR_CARBON,false,false,false},{"negrita",COLOR_CARBON,true,false,false},{", ",COLOR_CARBON,false,false,false},{"cursiva",COLOR_CARBON,false,true,false},{", ",COLOR_CARBON,false,false,false},{"subrayado",COLOR_CARBON,false,false,true},{", tamaño de texto, color y tipo de fuente.",COLOR_CARBON,false,false,false}}},
                {{{"Disposición de texto",COLOR_CARBON,true,false,false},{": alineación, interlineado, estilos de texto y lista, marcas de formato (¶).",COLOR_CARBON,false,false,false}},
                 {{"Navegación avanzada",COLOR_CARBON,true,false,false},{": por carácter, palabra, línea o párrafo; selección de texto, modo para zurdos (menú de ajustes), buscar y reemplazar.",COLOR_CARBON,false,false,false}}},
                {{{"Portapapeles",COLOR_CARBON,true,false,false},{": copiar, cortar, pegar, pegar sin formato, deshacer y rehacer.",COLOR_CARBON,false,false,false}},
                 {{"Este software ha sido diseñado ergonómicamente en torno a la consola, contando con un teclado táctil de tres capas y funciones de acceso rápido mediante botones físicos.",COLOR_CARBON,false,false,false}}},
                {{{"Cuenta con un ",COLOR_CARBON,false,false,false},{"modo oscuro",COLOR_CARBON,true,false,false},{" para mejor visualización en entornos de poca luz (menú de ajustes).",COLOR_CARBON,false,false,false}},
                 {{"Los botones ",COLOR_CARBON,false,false,false},{"L",COLOR_NARANJA,true,false,false},{" y ",COLOR_CARBON,false,false,false},{"ZL",COLOR_NARANJA,true,false,false},{" sirven como modificadores, tanto para el teclado como para los botones. El diagrama superior muestra las funciones disponibles.",COLOR_CARBON,false,false,false}}}
            },
            {
                {{{"L",COLOR_NARANJA,true,false,false},{" y ",COLOR_CARBON,false,false,false},{"ZL",COLOR_NARANJA,true,false,false},{" actúan como los modificadores SHIFT y ALT GR, dando acceso a todas las capas del teclado, como también a las funciones alternativas de los botones físicos de la consola.",COLOR_CARBON,false,false,false}}},
                {{{"El D-PAD y el CIRCLE PAD sirven para navegar a lo largo del documento. Puedes navegar por porciones mayores de texto (palabra, línea, párrafo) utilizando los modificadores ",COLOR_CARBON,false,false,false},{"L",COLOR_NARANJA,true,false,false},{" y ",COLOR_CARBON,false,false,false},{"ZL",COLOR_NARANJA,true,false,false},{" más cualquier dirección.",COLOR_CARBON,false,false,false}}},
                {{{"Los botones de acciones rápidas contienen las funciones básicas del portapapeles (copiar, cortar, pegar, deshacer y rehacer).",COLOR_CARBON,false,false,false}},
                 {{"El botón X muestra o esconde las barras de información de la pantalla superior. ",COLOR_CARBON,false,false,false},{"L",COLOR_NARANJA,true,false,false},{" + X",COLOR_CARBON,true,false,false},{" permite Buscar y Reemplazar.",COLOR_CARBON,false,false,false}}},
                {{{"R y ZR funcionan como Enter y Retroceso, respectivamente. Estos botones amplían su función mediante los modificadores ",COLOR_CARBON,false,false,false},{"L",COLOR_NARANJA,true,false,false},{" y ",COLOR_CARBON,false,false,false},{"ZL",COLOR_NARANJA,true,false,false},{". De este modo, R permite saltar párrafos y páginas, y ZR permite borrar palabras y líneas de una sola vez.",COLOR_CARBON,false,false,false}}},
                {{{"El botón START accede al Menú de Inicio, y permite capturar pantalla al utilizarse con el modificador ",COLOR_CARBON,false,false,false},{"L",COLOR_NARANJA,true,false,false},{".",COLOR_CARBON,false,false,false}},
                 {{"Pulsa SELECT para activar o cancelar la selección. Dos pulsaciones seleccionan todo.",COLOR_CARBON,false,false,false}}},
                {{{"El 3D Slider permite cambiar el tamaño del texto o de una selección.",COLOR_CARBON,false,false,false}},
                 {{"El C STICK permite navegar a lo largo de documentos largos sin mover la posición del cursor.",COLOR_CARBON,false,false,false}}}
            },
            {
                {{{"Laura cuenta con las funciones esenciales para la edición de texto en formato plano o enriquecido:",COLOR_CARBON,false,false,false}},
                 {{"La ",COLOR_CARBON,false,false,false},{"barra de formato",COLOR_CARBON,true,false,false},{" permite aplicar estilos de ",COLOR_CARBON,false,false,false},{"negrita",COLOR_CARBON,true,false,false},{", ",COLOR_CARBON,false,false,false},{"cursiva",COLOR_CARBON,false,true,false},{", ",COLOR_CARBON,false,false,false},{"subrayado",COLOR_CARBON,false,false,true},{", alineación e interlineado.",COLOR_CARBON,false,false,false}}},
                {{{"El ",COLOR_CARBON,false,false,false},{"menú de formato",COLOR_CARBON,true,false,false},{" te permite cambiar el tamaño de fuente, insertar listas, seleccionar fuente y estilo, como también el color del texto y su fondo.",COLOR_CARBON,false,false,false}},
                 {{"Puedes aplicar modificaciones de formato sobre el texto seleccionado. No olvides utilizar saltos de párrafo (",COLOR_CARBON,false,false,false},{"L",COLOR_NARANJA,true,false,false},{" + ENTER",COLOR_CARBON,true,false,false},{") para separar el formato entre un párrafo y otro.",COLOR_CARBON,false,false,false}}},
                {{{"Al trabajar con archivos (.TXT), el ",COLOR_CARBON,false,false,false},{"menú de formato",COLOR_CARBON,true,false,false},{" se limita a ofrecer opciones de visualización del texto (tamaño y fuente), y a insertar listas en formato de texto plano.",COLOR_CARBON,false,false,false}}}
            },
            {
                {{{"Laura permite exportar archivos en formato RTF y TXT mediante las opciones GUARDAR y GUARDAR COMO en el Menú de Inicio (START).",COLOR_CARBON,false,false,false}}},
                {{{"También puedes realizar capturas de la pantalla superior utilizando ",COLOR_CARBON,false,false,false},{"L",COLOR_NARANJA,true,false,false},{" + START",COLOR_CARBON,true,false,false},{". La captura será guardada en formato JPG en la carpeta 3ds/Laura/Capturas, como también en el carrete de la cámara de Nintendo 3DS, ¡para que puedas compartir tus creaciones vía StreetPass!",COLOR_CARBON,false,false,false}}},
                {{{"Abrir Documento permite además duplicar, renombrar y eliminar documentos de la carpeta 3ds/Laura.",COLOR_CARBON,false,false,false}},
                 {{"Laura permite recuperar el contenido de un documento tras un cierre inesperado del programa.",COLOR_CARBON,false,false,false}}}
            }

        }};
        static const std::array<ManualSectionContent,4> english={{

            {
                {{{"«",COLOR_CARBON,false,false,false},{"Laura",COLOR_LAURA,true,false,false},{"» is a word processor designed for Nintendo 3DS. It includes essential tools for basic text editing:",COLOR_CARBON,false,false,false}},
                 {{"Text formatting",COLOR_CARBON,true,false,false},{": ",COLOR_CARBON,false,false,false},{"bold",COLOR_CARBON,true,false,false},{", ",COLOR_CARBON,false,false,false},{"italic",COLOR_CARBON,false,true,false},{", ",COLOR_CARBON,false,false,false},{"underline",COLOR_CARBON,false,false,true},{", text size, font color and typeface.",COLOR_CARBON,false,false,false}}},
                {{{"Text layout",COLOR_CARBON,true,false,false},{": alignment, line spacing, text and list styles, formatting marks (¶).",COLOR_CARBON,false,false,false}},
                 {{"Advanced navigation",COLOR_CARBON,true,false,false},{": by character, word, line or paragraph; text selection, left-handed mode (Settings menu), find and replace.",COLOR_CARBON,false,false,false}}},
                {{{"Clipboard",COLOR_CARBON,true,false,false},{": copy, cut, paste, paste without formatting, undo and redo.",COLOR_CARBON,false,false,false}},
                 {{"This software has been ergonomically designed around the console, featuring a three-layer touch keyboard and quick-access functions through physical buttons.",COLOR_CARBON,false,false,false}}},
                {{{"It includes a ",COLOR_CARBON,false,false,false},{"dark mode",COLOR_CARBON,true,false,false},{" for better visibility in low-light environments (Settings menu).",COLOR_CARBON,false,false,false}},
                 {{"The ",COLOR_CARBON,false,false,false},{"L",COLOR_NARANJA,true,false,false},{" and ",COLOR_CARBON,false,false,false},{"ZL",COLOR_NARANJA,true,false,false},{" buttons act as modifiers for both the keyboard and physical buttons. The upper diagram shows the available functions.",COLOR_CARBON,false,false,false}}}
            },
            {
                {{{"L",COLOR_NARANJA,true,false,false},{" and ",COLOR_CARBON,false,false,false},{"ZL",COLOR_NARANJA,true,false,false},{" act as the SHIFT and ALT GR modifiers, providing access to all keyboard layers as well as the alternative functions of the console's physical buttons.",COLOR_CARBON,false,false,false}}},
                {{{"The D-PAD and CIRCLE PAD are used to navigate throughout the document. You can navigate larger portions of text (word, line, paragraph) using the ",COLOR_CARBON,false,false,false},{"L",COLOR_NARANJA,true,false,false},{" and ",COLOR_CARBON,false,false,false},{"ZL",COLOR_NARANJA,true,false,false},{" modifiers together with any direction.",COLOR_CARBON,false,false,false}}},
                {{{"The quick-action buttons provide basic clipboard functions (copy, cut, paste, undo and redo).",COLOR_CARBON,false,false,false}},
                 {{"The X button shows or hides the information bars on the upper screen. ",COLOR_CARBON,false,false,false},{"L",COLOR_NARANJA,true,false,false},{" + X",COLOR_CARBON,true,false,false},{" opens Find and Replace.",COLOR_CARBON,false,false,false}}},
                {{{"R and ZR act as Enter and Backspace, respectively. These buttons extend their functions through the ",COLOR_CARBON,false,false,false},{"L",COLOR_NARANJA,true,false,false},{" and ",COLOR_CARBON,false,false,false},{"ZL",COLOR_NARANJA,true,false,false},{" modifiers. Thus, R allows paragraph and page breaks, and ZR allows entire words and lines to be deleted at once.",COLOR_CARBON,false,false,false}}},
                {{{"The START button opens the Start Menu and allows screenshots to be taken when used with the ",COLOR_CARBON,false,false,false},{"L",COLOR_NARANJA,true,false,false},{" modifier.",COLOR_CARBON,false,false,false}},
                 {{"Press SELECT to start or cancel selection. Press twice to select all.",COLOR_CARBON,false,false,false}}},
                {{{"The 3D Slider allows you to change the size of text or a selection.",COLOR_CARBON,false,false,false}},
                 {{"The C STICK allows you to scroll through long documents without moving the cursor.",COLOR_CARBON,false,false,false}}}
            },
            {
                {{{"Laura includes essential tools for editing plain or rich text:",COLOR_CARBON,false,false,false}},
                 {{"The ",COLOR_CARBON,false,false,false},{"format bar",COLOR_CARBON,true,false,false},{" allows you to apply ",COLOR_CARBON,false,false,false},{"bold",COLOR_CARBON,true,false,false},{", ",COLOR_CARBON,false,false,false},{"italic",COLOR_CARBON,false,true,false},{", ",COLOR_CARBON,false,false,false},{"underline",COLOR_CARBON,false,false,true},{", alignment and line spacing.",COLOR_CARBON,false,false,false}}},
                {{{"The ",COLOR_CARBON,false,false,false},{"Format menu",COLOR_CARBON,true,false,false},{" allows you to change the font size, insert lists, select a typeface and style, and change the text and background colors.",COLOR_CARBON,false,false,false}},
                 {{"You can apply formatting changes to selected text. Remember to use paragraph breaks (",COLOR_CARBON,false,false,false},{"L",COLOR_NARANJA,true,false,false},{" + ENTER",COLOR_CARBON,true,false,false},{") to separate formatting between paragraphs.",COLOR_CARBON,false,false,false}}},
                {{{"When working with (.TXT) files, the ",COLOR_CARBON,false,false,false},{"Format menu",COLOR_CARBON,true,false,false},{" is limited to text display options (size and typeface) and inserting plain-text lists.",COLOR_CARBON,false,false,false}}}
            },
            {
                {{{"Laura allows you to export RTF and TXT files using the SAVE and SAVE AS options in the Start Menu (START).",COLOR_CARBON,false,false,false}}},
                {{{"You can also take screenshots of the upper screen using ",COLOR_CARBON,false,false,false},{"L",COLOR_NARANJA,true,false,false},{" + START",COLOR_CARBON,true,false,false},{". The screenshot is saved as a JPG in the 3ds/Laura/Capturas folder and in the Nintendo 3DS camera album, so you can share your creations via StreetPass!",COLOR_CARBON,false,false,false}}},
                {{{"Open Document also allows you to duplicate, rename and delete documents in the 3ds/Laura folder.",COLOR_CARBON,false,false,false}},
                 {{"Laura allows you to recover the contents of a document after an unexpected shutdown of the program.",COLOR_CARBON,false,false,false}}}
            }

        }};
        return mainMenuEnglish?english:spanish;
    }

    // Lay out whole words, even across color/style boundaries, before drawing.
    // Only a page that would overflow is reduced slightly in size.
    struct ManualPiece { std::string text; ManualRun style; float x,y; };
    float layoutManualContent(const ManualPageContent& paragraphs,float scale,std::vector<ManualPiece>& pieces)
    {
        pieces.clear();
        constexpr float left=9,right=311,top=35;
        const float lineHeight=scale*32.0f;
        float x=left,y=top;
        for(std::size_t p=0;p<paragraphs.size();++p)
        {
            if(p) { x=left; y+=lineHeight*1.55f; }
            struct Fragment { std::string text; ManualRun style; };
            std::vector<Fragment> word;
            float wordWidth=0;
            bool pendingSpace=false;
            auto flushWord=[&]()
            {
                if(word.empty()) return;
                float gap=pendingSpace && x>left?measureTextWidthAtScale(" ",scale):0;
                if(x>left && x+gap+wordWidth>right) { x=left; y+=lineHeight; gap=0; }
                x+=gap;
                for(const auto& f:word)
                {
                    pieces.push_back({f.text,f.style,x,y});
                    x+=measureTextWidthAtScale(f.text,scale);
                }
                word.clear(); wordWidth=0; pendingSpace=false;
            };
            for(const auto& run:paragraphs[p])
            {
                const std::string text=run.text;
                for(std::size_t pos=0;pos<text.size();)
                {
                    if(text[pos]==' ') { flushWord(); pendingSpace=true; ++pos; continue; }
                    const auto found=text.find(' ',pos);
                    const std::size_t end=found==std::string::npos?text.size():found;
                    const std::string fragment=text.substr(pos,end-pos);
                    wordWidth+=measureTextWidthAtScale(fragment,scale);
                    word.push_back({fragment,run}); pos=end;
                }
            }
            flushWord();
        }
        return y+30.0f*scale;
    }
    void drawManualContent(const ManualPageContent& paragraphs)
    {
        struct Layout { float scale=0.62f; std::vector<ManualPiece> pieces; };
        static std::map<const ManualPageContent*,Layout> layouts;
        auto entry=layouts.try_emplace(&paragraphs);
        auto& layout=entry.first->second;
        if(entry.second)
        {
            // Fit the original page content in the expanded body; never drop text.
            while(layoutManualContent(paragraphs,layout.scale,layout.pieces)>204.0f && layout.scale>0.25f)
                layout.scale-=0.01f;
            layoutManualContent(paragraphs,layout.scale,layout.pieces);
        }
        for(const auto& piece:layout.pieces)
            drawManualToken(piece.text,piece.x,piece.y,layout.scale,piece.style);
    }

    void drawSpecialTextInRect(const char* label,float x,float y,float w,float h,float scale,u32 color,float depth=0.90f)
    {
        TextStyle style; style.family=FONT_SPECIAL;
        C2D_Font font=getDocumentFont(style);
        C2D_Text text;
        if(font) C2D_TextFontParse(&text,font,textBuffer,label);
        else C2D_TextParse(&text,textBuffer,label);
        C2D_TextOptimize(&text);
        float tw=0;
        C2D_TextGetDimensions(&text,scale,scale,&tw,nullptr);
        const float fit=std::min({1.0f,(w-4.0f)/std::max(1.0f,tw),(h-2.0f)/std::max(1.0f,30.0f*scale)});
        scale*=fit;
        C2D_DrawText(&text,C2D_WithColor,x,centeredLabelY(y,h,scale),depth,scale,scale,color);
    }
    void clearBottomClip();
    void clipBottomRegion(int left,int top,int right,int bottom);

    // Shared, clipped, bidirectional page transition for Manual and About.
    template<class DrawOld,class DrawNew>
    void drawPageSlide(PageSlide& slide,u64 now,DrawOld oldPage,DrawNew newPage)
    {
        if(!slide.moving(now)) { slide.active=false; newPage(); return; }
        const int distance=static_cast<int>(std::round(320.0f*slide.progress(now)));
        auto render=[&](int x,int left,int right,auto draw)
        {
            if(right<=left) return;
            clipBottomRegion(left,0,right,240);
            C3D_Mtx saved; C2D_ViewSave(&saved);
            C2D_ViewTranslate(static_cast<float>(x),0);
            draw(); C2D_Flush(); C2D_ViewRestore(&saved);
        };
        if(slide.direction>0)
        {
            render(-distance,0,320-distance,oldPage);
            render(320-distance,320-distance,320,newPage);
        }
        else
        {
            render(distance,distance,320,oldPage);
            render(distance-320,0,distance,newPage);
        }
        clearBottomClip();
    }

    int normalizePageFocus(int page,int total,int focus)
    {
        if(page==0) return 1;
        if(page+1>=total) return 0;
        return focus;
    }
    constexpr int MANUAL_NAV_Y=208,MANUAL_NAV_W=121;
    int pageNavigationInput(u32 pressed,int page,int total,int& focus)
    {
        focus=normalizePageFocus(page,total,focus);
        if((pressed&(KEY_LEFT|KEY_UP)) && page>0) focus=0;
        else if((pressed&(KEY_RIGHT|KEY_DOWN)) && page+1<total) focus=1;
        else if(pressed&KEY_A) return focus==0?(page>0?-1:0):(page+1<total?1:0);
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

    struct DiagramRect { float x,y,w,h; };
    struct DiagramFocus { float panX,panY; int count; DiagramRect rects[2]; };
    // Coordinates normalized to the original 2762x1504 diagrams, not the
    // screen. Both localized diagrams share the same hardware geometry.
    constexpr DiagramFocus diagramFocuses[]={
        {0,0,1,{{.245f,.043f,.132f,.086f},{}}},
        {0,1,1,{{.274f,.554f,.074f,.250f},{}}},
        {1,1,1,{{.641f,.586f,.090f,.166f},{}}},
        {1,0,1,{{.620f,.043f,.132f,.078f},{}}},
        {.87f,1,1,{{.650f,.781f,.069f,.096f},{}}},
        {.68f,.62f,2,{{.719f,.314f,.023f,.102f},{.647f,.550f,.026f,.047f}}},
        {.50f,.73f,1,{{.352f,.544f,.291f,.090f},{}}},
        {.50f,.73f,1,{{.550f,.567f,.037f,.043f},{}}},
        {.87f,1,1,{{.650f,.786f,.047f,.035f},{}}}
    };
    constexpr float MANUAL_DIAGRAM_SCALE=1.0f;
    bool getManualDiagram(C2D_Image& image)
    {
        return getValidFirstSpriteImage(mainMenuEnglish?manualDiagramEN:manualDiagramES,image) ||
               getValidFirstSpriteImage(mainMenuEnglish?manualDiagramES:manualDiagramEN,image);
    }
    int manualFocusFor(int section,int page)
    {
        if(section==1) return page;
        if(section==2) return page==0?6:7;
        if(section==3) return 8;
        return -1;
    }
    float manualPanProgress(u64 now)
    {
        return manualPanDuration?std::min(1.0f,static_cast<float>(now-manualPanStart)/manualPanDuration):1.0f;
    }
    void updateManualPan(u64 now)
    {
        if(!manualPanDuration) return;
        const float t=manualPanProgress(now),eased=t*t*(3.0f-2.0f*t);
        manualPanX=manualPanStartX+(manualPanTargetX-manualPanStartX)*eased;
        manualPanY=manualPanStartY+(manualPanTargetY-manualPanStartY)*eased;
    }
    void aimManualDiagram(int target,u64 now)
    {
        updateManualPan(now);
        const float progress=manualPanProgress(now);
        if(target!=manualDiagramTarget)
        {
            // If the user changes pages during a pan, preserve only the
            // currently visible highlight and its actual opacity.
            if(progress<0.4f && manualDiagramPrevious>=0)
                manualPreviousHighlightOpacity*=1.0f-progress/0.4f;
            else
            {
                manualDiagramPrevious=manualDiagramTarget;
                manualPreviousHighlightOpacity=std::max(0.0f,(progress-0.60f)/0.40f);
            }
        }
        else
        {
            manualDiagramPrevious=target;
            manualPreviousHighlightOpacity=1.0f;
        }
        manualDiagramTarget=target;
        manualPanStartX=manualPanX; manualPanStartY=manualPanY;
        manualPanTargetX=manualPanTargetY=0;
        C2D_Image image{};
        if(getManualDiagram(image) && target>=0)
        {
            const auto& focus=diagramFocuses[target];
            manualPanTargetX=std::max(0.0f,image.subtex->width*MANUAL_DIAGRAM_SCALE-400.0f)*focus.panX;
            manualPanTargetY=std::max(0.0f,image.subtex->height*MANUAL_DIAGRAM_SCALE-240.0f)*focus.panY;
        }
        const float dx=manualPanTargetX-manualPanStartX,dy=manualPanTargetY-manualPanStartY;
        const float distance=std::sqrt(dx*dx+dy*dy);
        manualPanStart=now;
        manualPanDuration=distance<0.5f && manualDiagramPrevious==manualDiagramTarget?0:
            static_cast<u64>(std::max(400.0f,std::min(850.0f,400.0f+distance*1.15f)));
    }
    void drawManualHighlight(int index,float x,float y,float w,float h,float opacity)
    {
        if(index<0 || opacity<=0) return;
        const auto& focus=diagramFocuses[index];
        const float phase=static_cast<float>(osGetTime()%1200)*6.2831853f/1200.0f;
        const float breath=0.35f+0.20f*std::sin(phase);
        const u32 red=C2D_Color32(190,82,82,static_cast<u8>(std::round(255.0f*breath*opacity)));
        for(int i=0;i<focus.count;++i)
        {
            const auto& a=focus.rects[i];
            const float rx=x+a.x*w,ry=y+a.y*h,rw=a.w*w,rh=a.h*h;
            const float radius=std::min(7.0f,std::min(rw,rh)*0.5f);
            // Non-overlapping horizontal strips: no alpha accumulation at corners.
            const int rows=std::max(1,static_cast<int>(std::ceil(rh)));
            for(int row=0;row<rows;++row)
            {
                const float dy=std::max(0.0f,std::fabs(row+0.5f-rh*0.5f)-(rh*0.5f-radius));
                const float inset=radius-std::sqrt(std::max(0.0f,radius*radius-dy*dy));
                const float height=std::min(1.0f,rh-row);
                if(height>0) C2D_DrawRectSolid(rx+inset,ry+row,0.92f,rw-2*inset,height,red);
            }
        }
    }
    void drawManualTop(u64 now)
    {
        C2D_DrawRectSolid(0,0,0.10f,400,240,COLOR_CREMA);
        C2D_Image image{};
        if(getManualDiagram(image))
        {
            updateManualPan(now);
            const float w=image.subtex->width*MANUAL_DIAGRAM_SCALE,h=image.subtex->height*MANUAL_DIAGRAM_SCALE;
            // Draw at whole LCD pixels; highlights share the identical origin.
            const float x=std::round(w>400?-manualPanX:(400-w)*0.5f),
                        y=std::round(h>240?-manualPanY:(240-h)*0.5f);
            C2D_DrawImageAt(image,x,y,0.90f,nullptr,MANUAL_DIAGRAM_SCALE,MANUAL_DIAGRAM_SCALE);
            const float t=manualPanProgress(now);
            if(manualDiagramPrevious==manualDiagramTarget)
                drawManualHighlight(manualDiagramTarget,x,y,w,h,manualPreviousHighlightOpacity+
                    (1.0f-manualPreviousHighlightOpacity)*t);
            else
            {
                if(t<0.4f) drawManualHighlight(manualDiagramPrevious,x,y,w,h,manualPreviousHighlightOpacity*(1.0f-t/0.4f));
                drawManualHighlight(manualDiagramTarget,x,y,w,h,std::max(0.0f,(t-0.60f)/0.40f));
            }
        }
        else
            drawCenteredText(uiText("No se pudo cargar el diagrama del manual."),200,110,0.36f,COLOR_CARBON,0.90f);
        if(manualNavigationHintVisible && manualSection<=0)
        {
            // La tarjeta inicial ocupa la pantalla superior: la imagen ya contiene
            // las instrucciones, por lo que no se superpone texto adicional.
            C2D_SpriteSheet controls=mainMenuEnglish?manualControlsEN:manualControlsES;
            C2D_Image controlsImage{};
            bool controlsReady=getValidFirstSpriteImage(controls,controlsImage);
            if(!controlsReady)
            {
                controls=mainMenuEnglish?manualControlsES:manualControlsEN;
                controlsReady=getValidFirstSpriteImage(controls,controlsImage);
            }
            if(controlsReady)
            {
                const float phase=static_cast<float>(osGetTime()%1800)*6.2831853f/1800.0f;
                const u8 edge=static_cast<u8>(65.0f+190.0f*(0.5f+0.5f*std::sin(phase*1.35f)));
                // The card is prefiltered to its original on-screen size.
                const float w=static_cast<float>(controlsImage.subtex->width);
                const float h=static_cast<float>(controlsImage.subtex->height);
                const float x=std::round((400.0f-w)*0.5f),y=std::round((240.0f-h)*0.5f);
                const float bx=10.0f,by=10.0f,bw=380.0f,bh=220.0f;
                C2D_DrawRectSolid(bx,by,0.94f,bw,bh,COLOR_BLANCO);
                C2D_DrawRectSolid(bx,by,0.95f,bw,3.0f,C2D_Color32(83,107,54,edge));
                C2D_DrawRectSolid(bx,by+bh-3.0f,0.95f,bw,3.0f,C2D_Color32(83,107,54,edge));
                C2D_DrawRectSolid(bx,by,0.95f,3.0f,bh,C2D_Color32(83,107,54,edge));
                C2D_DrawRectSolid(bx+bw-3.0f,by,0.95f,3.0f,bh,C2D_Color32(83,107,54,edge));
                C2D_DrawImageAt(controlsImage,x,y,0.97f,nullptr,1.0f,1.0f);
            }
        }

    }
    const char* manualSectionTitle(int section)
    {
        static const char* es[]={"General","Botones","Formato","Archivos"};
        static const char* en[]={"Overview","Buttons","Formatting","Files"};
        return section<0?(mainMenuEnglish?"User Manual":"Manual del Usuario"):(mainMenuEnglish?en[section]:es[section]);
    }
    KeyRect manualSectionRect(int index)
    {
        return {1.0f+(index%2)*160.0f,31.0f+(index/2)*88.0f,158.0f,87.0f};
    }
    void drawManualSectionIcon(int index,float x,float y)
    {
        const u32 ink=themed(COLOR_LAURA,theme().hint);
        constexpr float scale=1.35f;
        if(index==0) drawStartMenuIcon(6,x,y,ink,scale);
        else if(index==3) drawStartMenuIcon(1,x,y,ink,scale);
        else if(index==2) drawInterfaceBold("Aa",x-2,y-1,36,35,0.98f,ink,0.92f,true);
        else
        {
            constexpr float z=0.92f;
            // Console outline, hinge, D-pad and face buttons.
            const auto rect=[&](float a,float b,float w,float h){C2D_DrawRectSolid(x+a*scale,y+b*scale,z,w*scale,h*scale,ink);};
            rect(2,1,20,2); rect(2,3,2,9); rect(20,3,2,9); rect(2,11,20,2);
            rect(1,13,22,2); rect(1,15,2,7); rect(21,15,2,7); rect(1,22,22,2);
            rect(5,17,7,2); rect(7.5f,14.5f,2,7);
            C2D_DrawCircleSolid(x+16*scale,y+17*scale,z,1.2f*scale,ink);
            C2D_DrawCircleSolid(x+19*scale,y+19*scale,z,1.2f*scale,ink);
        }
    }
    // Native-style edge tabs: only the upper inside corner is rounded.
    // They terminate flush with the outer edge and the bottom of the LCD.
    void drawManualNavigationTab(bool next,bool selected)
    {
        constexpr float w=MANUAL_NAV_W,h=240-MANUAL_NAV_Y,r=27;
        const float x=next?320-w:0,y=MANUAL_NAV_Y;
        const float pulse=0.5f+0.5f*std::sin(static_cast<float>(osGetTime()%1200)*6.2831853f/1200.0f);
        const u32 edge=C2D_Color32(104,106,117,255);
        const u32 top=selected?blendRgb(C2D_Color32(161,164,177,255),COLOR_LAURA,0.35f+0.25f*pulse):C2D_Color32(161,164,177,255);
        const u32 bottom=selected?blendRgb(C2D_Color32(88,91,103,255),COLOR_LAURA,0.35f+0.25f*pulse):C2D_Color32(88,91,103,255);
        for(int row=0;row<static_cast<int>(h);++row)
        {
            const float dy=std::max(0.0f,r-row-0.5f);
            const float inset=std::ceil(r-std::sqrt(std::max(0.0f,r*r-dy*dy)));
            const float left=next?x+inset:x;
            C2D_DrawRectSolid(left,y+row,0.75f,w-inset,1,edge);
            if(row>0)
            {
                const float inner=std::max(0.0f,r-1-row+0.5f);
                const float inset2=std::ceil(r-std::sqrt(std::max(0.0f,(r-1)*(r-1)-inner*inner)));
                const float shift=std::max(inset+1.0f,inset2);
                const u32 face=row==1?C2D_Color32(205,207,216,255):blendRgb(top,bottom,row/(h-1));
                C2D_DrawRectSolid(next?x+shift:x,y+row,0.76f,w-shift,1,face);
            }
        }
        const char* label=next?(mainMenuEnglish?"Next":"Siguiente"):(mainMenuEnglish?"Previous":"Anterior");
        drawInterfaceBold(label,x+(next?12:2),y+2,w-14,h-2,0.65f,COLOR_BLANCO,0.92f,true);
    }
    void drawManualPanel(int section,int page,int focus)
    {
        C2D_DrawRectSolid(0,0,0.20f,320,240,theme().paper);
        drawStartRoundedFace(3,0,314,29,6,C2D_Color32(140,156,111,255),C2D_Color32(54,72,35,255),0.24f);
        drawStartRoundedFace(4,1,312,27,5,COLOR_LAURA,COLOR_LAURA,0.26f);
        drawInterfaceBold(manualSectionTitle(section),8,0,section<0?304:276,29,0.82f,COLOR_PAPEL,0.92f,true);
        if(section<0)
        {
            for(int i=0;i<4;++i)
            {
                const auto r=manualSectionRect(i);
                drawStartTile(r,i==manualSectionFocus);
                drawManualSectionIcon(i,r.x+9,r.y+(r.height-32.4f)*0.5f);
                C2D_DrawRectSolid(r.x+49,r.y+14,0.90f,1,r.height-28,theme().infoBorder);
                drawInterfaceBold(manualSectionTitle(i),r.x+55,r.y+2,r.width-59,r.height-4,0.78f,theme().ink,0.92f,true);
            }
            drawStartCloseBar(true);
        }
        else
        {
            drawCloseButton(290,3,0.93f,23);
            const auto& pages=manualContents()[section];
            const int count=static_cast<int>(pages.size());
            drawManualContent(pages[page]);
            if(count>1)
            {
                const int selected=normalizePageFocus(page,count,focus);
                if(page>0) drawManualNavigationTab(false,selected==0);
                if(page+1<count) drawManualNavigationTab(true,selected==1);
                char label[32]; std::snprintf(label,sizeof(label),"%d/%d",page+1,count);
                drawCenteredTextInRect(label,121,208,78,32,0.48f,
                    themed(C2D_Color32(164,164,160,255),C2D_Color32(139,140,135,255)),0.90f);
            }
        }
    }
    void changeManualPage(int section,int page,int direction,u64 now)
    {
        manualPreviousSection=manualSection; manualPreviousPage=manualPage;
        manualPreviousFocus=manualPageActionSelection;
        manualSection=section; manualPage=page;
        if(section>0) manualNavigationHintVisible=false;
        manualTotalPages=section<0?1:static_cast<int>(manualContents()[section].size());
        manualPageActionSelection=normalizePageFocus(page,manualTotalPages,direction>0?1:0);
        manualPageSlide.begin(direction,now);
        // Overview and the index have no automatic focus: preserve free panning.
        const int target=manualFocusFor(section,page);
        if(target>=0 || manualDiagramTarget>=0) aimManualDiagram(target,now);
    }
    void resetManualNavigation()
    {
        manualSection=manualPreviousSection=-1; manualSectionFocus=0;
        manualPage=manualPreviousPage=0; manualTotalPages=1;
        manualPageActionSelection=manualPreviousFocus=1;
        manualPageSlide.active=false; manualPanDuration=0;
        manualPanX=manualPanY=0; manualDiagramPrevious=manualDiagramTarget=-1;
        manualPreviousHighlightOpacity=0;
        manualNavigationHintVisible=true;
        manualEntrySlide.snap(false);
    }
    void drawManualPage(u64 now)
    {
        C2D_TargetClear(topScreen,COLOR_CREMA);
        C2D_SceneBegin(topScreen);
        drawManualTop(now);
        drawClipboardFeedback(now);
        C2D_TargetClear(bottomScreen,theme().canvas);
        C2D_SceneBegin(bottomScreen);
        drawPageSlide(manualPageSlide,now,
            [](){drawManualPanel(manualPreviousSection,manualPreviousPage,manualPreviousFocus);},
            [](){drawManualPanel(manualSection,manualPage,manualPageActionSelection);});
    }

    constexpr float SAVE_FIELD_X=10,SAVE_FIELD_Y=58,SAVE_FIELD_W=300,SAVE_FIELD_H=34;
    constexpr float SAVE_FORMAT_Y=105;
    KeyRect saveFormatRect(int action)
    {
        if(action==1) return {10,SAVE_FORMAT_Y,150,39};
        if(action==2) return {160,SAVE_FORMAT_Y,150,39};
        return {10,157,300,43};
    }
    void drawSavePanel()
    {
        C2D_DrawRectSolid(0,0,0.20f,320,240,theme().paper);
        drawStartRoundedFace(3,0,314,29,6,C2D_Color32(140,156,111,255),C2D_Color32(54,72,35,255),0.24f);
        drawStartRoundedFace(4,1,312,27,5,COLOR_LAURA,COLOR_LAURA,0.26f);
        drawInterfaceBold(saveAsTitle?(mainMenuEnglish?"Save As":"Guardar Como"):(mainMenuEnglish?"Save":"Guardar"),8,0,304,29,0.90f,COLOR_PAPEL,0.92f,true);
        drawInterfaceBold(mainMenuEnglish?"File name":"Nombre del archivo",10,34,300,21,0.65f,theme().ink,0.92f,false);
        drawFocusableTextField(SAVE_FIELD_X,SAVE_FIELD_Y,SAVE_FIELD_W,SAVE_FIELD_H,savePanelFocus==0);
        const std::string field=saveStem.empty()?(mainMenuEnglish?"Tap to enter file name":"Toca para escribir el nombre"):saveStem;
        const float fieldScale=0.62f*std::min(1.0f,284.0f/std::max(1.0f,measureTextWidthAtScale(field,0.62f)));
        drawLeftCenteredTextInRect(field.c_str(),SAVE_FIELD_X,SAVE_FIELD_Y,SAVE_FIELD_W,SAVE_FIELD_H,fieldScale,saveStem.empty()?theme().hint:theme().ink,8,0.92f);

        drawTwoOptionSelector(SAVE_FORMAT_Y,saveAsText?1:0,savePanelFocus==1||savePanelFocus==2?savePanelFocus-1:-1);
        const u32 ink=theme().ink;
        TextStyle st; st.family=FONT_LIBERATION; st.bold=true; st.italic=true;
        C2D_Text rtf; C2D_TextFontParse(&rtf,getDocumentFont(st),textBuffer,"RTF"); C2D_TextOptimize(&rtf);
        constexpr float formatScale=0.82f;
        float tw=0,th=0; C2D_TextGetDimensions(&rtf,formatScale,formatScale,&tw,&th);
        C2D_DrawText(&rtf,C2D_WithColor,85-tw*0.5f,SAVE_FORMAT_Y+(39-th)*0.5f,0.92f,formatScale,formatScale,ink);
        drawInterfaceBold("TXT",160,SAVE_FORMAT_Y+1,150,37,formatScale,ink,0.92f,true);

        const auto r=saveFormatRect(4);
        drawStartTile(r,savePanelFocus==4);
        drawStartMenuIcon(2,r.x+64,r.y+(r.height-24)*0.5f,themed(COLOR_LAURA,theme().hint));
        C2D_DrawRectSolid(r.x+110,r.y+8,0.90f,1,r.height-16,theme().infoBorder);
        drawInterfaceBold(mainMenuEnglish?"Save":"Guardar",r.x+116,r.y+1,r.width-122,r.height-2,0.87f,ink,0.92f,true);
        drawStartCloseBar(true);
    }

    void drawSaveNameConfirmation() { drawNativeNotice(2,saveNameSelection); }

    float aboutTextWidth(const std::string& text,const TextStyle& style,float scale)
    {
        float width=0;
        for(std::size_t p=0;p<text.size();p=nextUTF8(text,p))
        {
            float w=0; measureDocumentGlyph(style,text.substr(p,nextUTF8(text,p)-p),scale,&w,nullptr);
            width+=w;
        }
        return width;
    }

    void drawAboutText(const std::string& text,float x,float baseline,float scale,const TextStyle& style)
    {
        for(std::size_t p=0;p<text.size();p=nextUTF8(text,p))
        {
            const auto glyph=text.substr(p,nextUTF8(text,p)-p);
            float w=0; measureDocumentGlyph(style,glyph,scale,&w,nullptr);
            drawDocumentGlyph(style,glyph,x,baseline,scale,0.88f);
            x+=w;
        }
    }

    void stopAboutAudio()
    {
        if(aboutAudioReady) ndspChnWaveBufClear(0);
        aboutAudioPlaying=false;
    }
    void releaseAboutAudio()
    {
        stopAboutAudio();
        if(aboutAudioReady) { ndspExit(); aboutAudioReady=false; }
        if(aboutAudioPCM) { linearFree(aboutAudioPCM); aboutAudioPCM=nullptr; }
        aboutAudioWave={};
        aboutAudioAttempted=false;
    }
    void beginAboutIntro()
    {
        stopAboutAudio();
        if(!aboutAudioAttempted)
        {
            aboutAudioAttempted=true;
            constexpr std::size_t bytes=ABOUT_AUDIO_SAMPLES*2u*sizeof(s16);
            FILE* file=std::fopen("romfs:/about_audio.pcm","rb");
            if(file)
            {
                aboutAudioPCM=static_cast<s16*>(linearAlloc(bytes));
                const bool loaded=aboutAudioPCM && std::fread(aboutAudioPCM,1,bytes,file)==bytes && std::fgetc(file)==EOF;
                std::fclose(file);
                if(loaded && R_SUCCEEDED(ndspInit()))
                {
                    aboutAudioReady=true;
                    DSP_FlushDataCache(aboutAudioPCM,bytes);
                    ndspChnReset(0);
                    ndspChnSetInterp(0,NDSP_INTERP_LINEAR);
                    ndspChnSetRate(0,ABOUT_AUDIO_RATE);
                    ndspChnSetFormat(0,NDSP_FORMAT_STEREO_PCM16);
                    float mix[12]={1.0f,1.0f};
                    ndspChnSetMix(0,mix);
                }
                else if(aboutAudioPCM) { linearFree(aboutAudioPCM); aboutAudioPCM=nullptr; }
            }
        }
        aboutIntroStart=osGetTime();
        aboutIntroElapsed=0;
        if(aboutAudioReady)
        {
            aboutAudioWave={};
            aboutAudioWave.data_pcm16=aboutAudioPCM;
            aboutAudioWave.nsamples=ABOUT_AUDIO_SAMPLES;
            aboutAudioWave.looping=false;
            ndspChnWaveBufAdd(0,&aboutAudioWave);
            aboutAudioPlaying=true;
        }
    }
    u64 aboutIntroTime(u64 now)
    {
        if(!aboutIntroStart) return 3000;
        const u64 wall=now>=aboutIntroStart?now-aboutIntroStart:0;
        u64 elapsed=wall;
        if(aboutAudioPlaying)
        {
            if(aboutAudioWave.status==NDSP_WBUF_PLAYING)
                elapsed=static_cast<u64>(ndspChnGetSamplePos(0))*1000u/ABOUT_AUDIO_RATE;
            else if(aboutAudioWave.status==NDSP_WBUF_DONE)
            {
                aboutAudioPlaying=false;
                elapsed=std::max<u64>(wall,ABOUT_RETURN_MS+ABOUT_REVEAL_MS);
            }
            else if(wall<250) elapsed=0;
        }
        // The DSP clock is authoritative during playback; never rewind the visual.
        aboutIntroElapsed=std::max(aboutIntroElapsed,elapsed);
        return aboutIntroElapsed;
    }
    void drawAboutCentered(const std::string& text,float center,float y,float scale,u8 alpha=255)
    {
        TextStyle style; style.family=FONT_SPECIAL; style.color=withAlpha(theme().ink,alpha);
        const float width=aboutTextWidth(text,style,scale);
        scale*=std::min(1.0f,376.0f/std::max(1.0f,width));
        const auto metrics=documentGlyphMetrics(style,"M",scale);
        drawAboutText(text,center-aboutTextWidth(text,style,scale)*0.5f,y+metrics.ascent,scale,style);
    }

    void drawAboutFlow(const std::vector<std::vector<ManualRun>>& paragraphs)
    {
        constexpr float left=12,right=308,top=35,bottom=204,scale=0.66f;
        TextStyle style; style.family=FONT_SPECIAL; style.color=theme().ink;
        struct Line { std::string text; float ascent,descent; bool paragraphStart; };
        std::vector<Line> lines;
        for(const auto& paragraph:paragraphs)
        {
            std::string content;
            for(const auto& run:paragraph) content+=run.text;
            std::string line; float width=0; bool first=true;
            auto finish=[&]()
            {
                if(line.empty()) return;
                GlyphMetrics metrics{0,0};
                for(std::size_t p=0;p<line.size();p=nextUTF8(line,p))
                {
                    const auto m=documentGlyphMetrics(style,line.substr(p,nextUTF8(line,p)-p),scale);
                    metrics.ascent=std::max(metrics.ascent,m.ascent);
                    metrics.descent=std::max(metrics.descent,m.descent);
                }
                lines.push_back({line,metrics.ascent,metrics.descent,first});
                line.clear(); width=0; first=false;
            };
            for(std::size_t p=0;p<content.size();)
            {
                if(content[p]==' ') { ++p; continue; }
                const auto end=content.find(' ',p);
                const auto stop=end==std::string::npos?content.size():end;
                const auto word=content.substr(p,stop-p);
                const float wordWidth=aboutTextWidth(word,style,scale);
                const float spaceWidth=line.empty()?0:aboutTextWidth(" ",style,scale);
                if(!line.empty() && width+spaceWidth+wordWidth>right-left) finish();
                if(!line.empty()) { line+=" "; width+=aboutTextWidth(" ",style,scale); }
                for(std::size_t q=0;q<word.size();q=nextUTF8(word,q))
                {
                    const auto glyph=word.substr(q,nextUTF8(word,q)-q);
                    const float w=aboutTextWidth(glyph,style,scale);
                    if(!line.empty() && width+w>right-left) finish();
                    line+=glyph; width+=w;
                }
                p=stop;
            }
            finish();
        }
        struct PlacedLine { std::size_t index; float baseline; };
        std::vector<std::vector<PlacedLine>> pages(1);
        float y=top;
        for(std::size_t i=0;i<lines.size();++i)
        {
            const auto& line=lines[i];
            float gap=(!pages.back().empty() && line.paragraphStart)?7.0f:0.0f;
            const float height=std::max(25.0f,line.ascent+line.descent+2.0f);
            if(!pages.back().empty() && y+gap+height>bottom)
            {
                pages.emplace_back(); y=top; gap=0;
            }
            y+=gap;
            pages.back().push_back({i,y+line.ascent});
            y+=height;
        }
        aboutTotalPages=static_cast<int>(pages.size());
        aboutPage=std::max(0,std::min(aboutPage,aboutTotalPages-1));
        for(const auto& line:pages[aboutPage])
            drawAboutText(lines[line.index].text,left,line.baseline,scale,style);
    }

    void drawAboutTop(u64 now)
    {
        C2D_DrawRectSolid(0,0,0.10f,400,240,theme().canvas);
        if(aboutLogoSheet)
        {
            const C2D_Image logo=C2D_SpriteSheetGetImage(aboutLogoSheet,0);
            if(logo.subtex && logo.subtex->width>0 && logo.subtex->height>0)
            {
                const float originalWidth=static_cast<float>(logo.subtex->width);
                const float originalHeight=static_cast<float>(logo.subtex->height);
                constexpr float MAX_LOGO_WIDTH=260.0f,MAX_LOGO_HEIGHT=78.0f;
                float scale=MAX_LOGO_WIDTH/originalWidth;
                if(originalHeight*scale>MAX_LOGO_HEIGHT) scale=MAX_LOGO_HEIGHT/originalHeight;
                const float width=originalWidth*scale;
                C2D_DrawImageAt(logo,(400.0f-width)/2.0f,28.0f,0.80f,nullptr,scale,scale);
            }
        }
        const u64 elapsed=aboutIntroTime(now);
        TextStyle style; style.family=FONT_SPECIAL; style.color=theme().ink;
        constexpr float titleScale=1.02f;
        const float fullWidth=aboutTextWidth("Laura v1.0",style,titleScale);
        const float scale=titleScale*std::min(1.0f,376.0f/std::max(1.0f,fullWidth));
        const float left=200.0f-aboutTextWidth("Laura v1.0",style,scale)*0.5f;
        const float baseline=118.0f+documentGlyphMetrics(style,"M",scale).ascent;
        std::size_t letters=0;
        for(u64 attack:ABOUT_KEY_MS)
            if(elapsed>=attack+ABOUT_VISUAL_DELAY_MS) ++letters;
        if(letters) drawAboutText(std::string("Laura",letters),left,baseline,scale,style);
        const u64 revealStart=ABOUT_RETURN_MS;
        if(elapsed>=revealStart)
        {
            const float t=std::min(1.0f,static_cast<float>(elapsed-revealStart)/ABOUT_REVEAL_MS);
            const float ease=t*t*(3.0f-2.0f*t);
            const float versionX=left+aboutTextWidth("Laura ",style,scale);
            // Version stays fully opaque and slides from beyond the right edge.
            drawAboutText("v1.0",versionX+(400.0f-versionX)*(1.0f-ease),baseline,scale,style);
            drawAboutCentered(mainMenuEnglish?"Word processor for Nintendo 3DS.":"Procesador de textos para Nintendo 3DS",
                200.0f,177.0f,0.58f,static_cast<u8>(255.0f*ease));
        }
    }

    void drawAboutPanel(int page,int focus)
    {
        std::vector<std::vector<ManualRun>> paragraphs;
        if(!mainMenuEnglish)
        {
            paragraphs={
                {{"Laura nace de la fascinación por las máquinas de escribir: instrumentos mecánicos que hicieron de la escritura una experiencia tangible, íntima y llena de carácter.",COLOR_CARBON,false,false,false}},
                {{"Su nombre también evoca una tradición presente en la historia de estas máquinas: dedicar algunos modelos a hijas y descendientes, llevando sus nombres a objetos destinados a acompañar la escritura.",COLOR_CARBON,false,false,false}},
                {{"Laura recoge ese gesto como homenaje familiar y lo reinterpreta en una pequeña máquina de escribir digital para Nintendo 3DS.",COLOR_CARBON,false,false,false}},
                {{"Laura es un proyecto independiente y sin fines de lucro.",COLOR_CARBON,false,false,false}},
                {{"Creado por Fabián Contreras Abara, artista y docente, Chile.",COLOR_CARBON,false,false,false}},
                {{"Desarrollado con la ayuda de ChatGPT.",COLOR_CARBON,false,false,false}},
                {{"Se permite descargar, utilizar y redistribuir copias íntegras de Laura, sin modificaciones y conservando los avisos de autoría y la licencia.",COLOR_CARBON,false,false,false}},
                {{"El código puede estudiarse y modificarse exclusivamente para uso personal y privado. Las versiones modificadas no pueden compartirse ni distribuirse.",COLOR_CARBON,false,false,false}},
                {{"Se prohíbe todo uso comercial: vender el programa, cobrar por su acceso o distribución, integrarlo en productos o servicios comerciales o explotarlo con fines de lucro.",COLOR_CARBON,false,false,false}},
                {{"Los componentes de terceros conservan sus propias licencias. Consulta el archivo LICENSE para conocer las condiciones completas.",COLOR_CARBON,false,false,false}},
                {{"Tipografías: Liberation Sans y Liberation Mono (Liberation Fonts) y Lora (The Lora Project Authors), bajo SIL Open Font License 1.1. Special Elite (Brian J. Bonislawsky / Astigmatic), bajo Apache 2.0. Las conversiones BCFNT conservan estas licencias, independientes de la licencia de Laura.",COLOR_CARBON,false,false,false}}
            };
        }
        else
        {
            paragraphs={
                {{"Laura was born from a fascination with typewriters: mechanical instruments that made writing a tangible, intimate experience full of character.",COLOR_CARBON,false,false,false}},
                {{"Its name also evokes a tradition in typewriter history: dedicating certain models to daughters and descendants, carrying their names into objects made to accompany writing.",COLOR_CARBON,false,false,false}},
                {{"Laura carries that gesture forward as a family tribute, reimagined as a small digital typewriter for Nintendo 3DS.",COLOR_CARBON,false,false,false}},
                {{"Laura is an independent, non-profit project.",COLOR_CARBON,false,false,false}},
                {{"Created by Fabián Contreras Abara, artist and educator, Chile.",COLOR_CARBON,false,false,false}},
                {{"Developed with the help of ChatGPT.",COLOR_CARBON,false,false,false}},
                {{"You may download, use and redistribute complete, unmodified copies of Laura, provided that copyright and license notices are preserved.",COLOR_CARBON,false,false,false}},
                {{"You may study and modify the source code exclusively for your own personal and private use. Modified versions may not be shared or distributed.",COLOR_CARBON,false,false,false}},
                {{"All commercial use is prohibited: selling the program, charging for access or distribution, including it in commercial products or services, or exploiting it for profit.",COLOR_CARBON,false,false,false}},
                {{"Third-party components remain subject to their own licenses. See the LICENSE file for the complete terms.",COLOR_CARBON,false,false,false}},
                {{"Typefaces: Liberation Sans and Liberation Mono (Liberation Fonts) and Lora (The Lora Project Authors), under the SIL Open Font License 1.1. Special Elite (Brian J. Bonislawsky / Astigmatic), under Apache 2.0. BCFNT conversions retain these licenses, independently of Laura's license.",COLOR_CARBON,false,false,false}}
            };
        }

        aboutPage=page;
        C2D_DrawRectSolid(0,0,0.20f,320,240,theme().paper);
        drawStartRoundedFace(3,0,314,29,6,C2D_Color32(140,156,111,255),C2D_Color32(54,72,35,255),0.24f);
        drawStartRoundedFace(4,1,312,27,5,COLOR_LAURA,COLOR_LAURA,0.26f);
        drawSpecialTextInRect(mainMenuEnglish?"ABOUT LAURA":"ACERCA DE LAURA",8,0,276,29,0.78f,COLOR_PAPEL,0.92f);
        drawCloseButton(290,3,0.93f,23);
        drawAboutFlow(paragraphs);
        aboutPageActionSelection=normalizePageFocus(aboutPage,aboutTotalPages,focus);
        if(aboutTotalPages>1)
        {
            if(aboutPage>0) drawManualNavigationTab(false,aboutPageActionSelection==0);
            if(aboutPage+1<aboutTotalPages) drawManualNavigationTab(true,aboutPageActionSelection==1);
            char label[32]; std::snprintf(label,sizeof(label),"%d/%d",aboutPage+1,aboutTotalPages);
            drawCenteredTextInRect(label,121,208,78,32,0.48f,
                themed(C2D_Color32(164,164,160,255),C2D_Color32(139,140,135,255)),0.90f);
        }
    }

    bool ensureAboutTurnTexture()
    {
        if(aboutTurnTarget) return true;
        if(!C3D_TexInitVRAM(&aboutTurnTexture,512,256,GPU_RGBA8)) return false;
        C3D_TexSetFilter(&aboutTurnTexture,GPU_LINEAR,GPU_LINEAR);
        C3D_TexSetWrap(&aboutTurnTexture,GPU_CLAMP_TO_EDGE,GPU_CLAMP_TO_EDGE);
        aboutTurnTarget=C3D_RenderTargetCreateFromTex(&aboutTurnTexture,GPU_TEXFACE_2D,0,GPU_RB_DEPTH16);
        if(!aboutTurnTarget) { C3D_TexDelete(&aboutTurnTexture); return false; }
        return true;
    }
    void captureAboutTurn(int targetPage,int targetFocus)
    {
        clearBottomClip();
        C2D_TargetClear(aboutTurnTarget,theme().paper);
        C2D_SceneBegin(aboutTurnTarget);
        drawAboutPanel(aboutPreviousPage,aboutPreviousFocus);
        C2D_Flush();
        aboutPage=targetPage; aboutPageActionSelection=targetFocus;
        aboutTurnCaptured=true;
    }
    void drawAboutPaperStrip(float sourceLeft,float sourceRight,float destLeft,float destRight,
                             float inset,float shade,bool forward)
    {
        constexpr float top=35,bottom=204,height=bottom-top;
        if(sourceRight<=sourceLeft || destRight<=destLeft) return;
        if(!forward)
        {
            const float sl=320-sourceRight,sr=320-sourceLeft;
            const float dl=320-destRight,dr=320-destLeft;
            sourceLeft=sl; sourceRight=sr; destLeft=dl; destRight=dr;
        }
        Tex3DS_SubTexture region{};
        region.width=static_cast<u16>(std::max(1.0f,std::ceil(sourceRight-sourceLeft)));
        region.height=static_cast<u16>(height);
        region.left=sourceLeft/512.0f; region.right=sourceRight/512.0f;
        region.top=1.0f-top/256.0f; region.bottom=1.0f-bottom/256.0f;
        C2D_Image image{&aboutTurnTexture,&region};
        C2D_ImageTint tint;
        C2D_PlainImageTint(&tint,C2D_Color32(26,24,20,255),shade);
        C2D_DrawImageAt(image,destLeft,top+inset,0.94f,&tint,
            (destRight-destLeft)/region.width,(height-2*inset)/height);
    }
    void drawAboutTurn(float t,bool forward)
    {
        constexpr float pi=3.14159265f,top=35,bottom=204;
        const float fold=320.0f*(1.0f-t);
        const float band=std::min(320.0f-fold,72.0f*std::sin(pi*t));
        const float tip=fold+band*0.60f;
        const float shadow=std::min(28.0f,band*0.50f);
        // Shadow lies on the newly revealed page, not over the outgoing text.
        for(int i=0;i<12;++i)
        {
            const float a=tip+shadow*i/12.0f,b=std::min(320.0f,tip+shadow*(i+1)/12.0f);
            if(b>a)
                C2D_DrawRectSolid(forward?a:320-b,top,0.91f,b-a,bottom-top,
                    C2D_Color32(0,0,0,static_cast<u8>(90.0f*(1.0f-i/12.0f))));
        }
        drawAboutPaperStrip(0,fold,0,fold,0,0,forward);
        // Each texture strip carries the actual printed glyphs around the bend.
        constexpr int strips=24;
        for(int i=0;i<strips;++i)
        {
            const float a=static_cast<float>(i)/strips,b=static_cast<float>(i+1)/strips;
            const float left=fold+band*0.60f*std::sin(a*pi*0.5f);
            const float right=fold+band*0.60f*std::sin(b*pi*0.5f);
            const float inset=std::min(8.0f,band*0.10f)*a*a;
            drawAboutPaperStrip(fold+band*a,fold+band*b,left,right,inset,0.30f*a,forward);
        }
        // The unprinted reverse of the folded sheet curves back toward its crease.
        // A tapered back, shaded with vertex colors, follows the same moving tip.
        if(band>0.5f)
        {
            const auto xx=[&](float v){return forward?v:320.0f-v;};
            const float back=std::max(0.0f,tip-band*0.44f);
            const u32 pale=blendRgb(theme().paper,theme().ink,0.08f);
            const u32 edge=blendRgb(theme().paper,theme().ink,0.32f);
            const float inset=std::min(8.0f,band*0.10f);
            C2D_DrawTriangle(xx(tip),top+inset,edge,xx(tip),bottom-inset,edge,
                xx(back),bottom-2.0f,pale,0.955f);
            C2D_DrawTriangle(xx(tip),top+inset,edge,xx(back),bottom-2.0f,pale,
                xx(back+band*0.18f),top+inset+band*0.22f,pale,0.955f);
        }
    }
    void drawAboutScreen(u64 now)
    {
        C2D_TargetClear(topScreen,theme().canvas);
        C2D_SceneBegin(topScreen);
        drawAboutTop(now);
        drawClipboardFeedback(now);
        const int targetPage=aboutPage,targetFocus=aboutPageActionSelection;
        const bool turning=aboutPageSlide.moving(now);
        const bool textured=turning && aboutTurnTarget;
        if(textured && !aboutTurnCaptured) captureAboutTurn(targetPage,targetFocus);
        C2D_TargetClear(bottomScreen,theme().canvas);
        C2D_SceneBegin(bottomScreen);
        if(textured)
        {
            drawAboutPanel(targetPage,targetFocus);
            drawAboutTurn(aboutPageSlide.progress(now),aboutPageSlide.direction>0);
        }
        else if(turning)
            drawPageSlide(aboutPageSlide,now,
                [](){drawAboutPanel(aboutPreviousPage,aboutPreviousFocus);},
                [targetPage,targetFocus](){drawAboutPanel(targetPage,targetFocus);});
        else
        {
            aboutPageSlide.active=false;
            aboutTurnCaptured=false;
            drawAboutPanel(targetPage,targetFocus);
        }
        aboutPage=std::max(0,std::min(targetPage,aboutTotalPages-1));
        aboutPageActionSelection=normalizePageFocus(aboutPage,aboutTotalPages,targetFocus);
    }

    void editSearchField(bool searching)
    {
        std::string& target=searching?searchText:replaceText;
        char input[256]={0};
        SwkbdState keyboardState;
        swkbdInit(&keyboardState,SWKBD_TYPE_NORMAL,2,255);
        swkbdSetButton(&keyboardState,SWKBD_BUTTON_LEFT,mainMenuEnglish?"Cancel":"Cancelar",false);
        swkbdSetButton(&keyboardState,SWKBD_BUTTON_RIGHT,mainMenuEnglish?"OK":"Aceptar",true);
        swkbdSetValidation(&keyboardState,SWKBD_ANYTHING,0,0);
        swkbdSetHintText(&keyboardState,uiText(searching?"Texto que deseas buscar":"Texto de reemplazo"));
        if(!target.empty()) swkbdSetInitialText(&keyboardState,target.c_str());
        const SwkbdButton result=swkbdInputText(&keyboardState,input,sizeof(input));
        menuTouchLatch=(hidKeysHeld()&KEY_TOUCH)!=0;
        activeTouchKey=-1; nextRepeatTime=0;
        if(result==SWKBD_BUTTON_CONFIRM)
        {
            target=input;
            if(searching) resetSearchResults();
        }
    }

    // C2D's tilted projection maps logical (x,y) to GPU (240-y,320-x).
    // Flush before changing scissor or the view matrix, so queued objects use
    // the correct clip. Draw disjoint regions to avoid depth conflicts.
    void clearBottomClip()
    {
        C2D_Flush();
        C3D_SetScissor(GPU_SCISSOR_DISABLE,0,0,0,0);
    }
    void clipBottomRegion(int left,int top,int right,int bottom)
    {
        C2D_Flush();
        C3D_SetScissor(GPU_SCISSOR_NORMAL,240-bottom,320-right,240-top,320-left);
    }
    // One rigid translated panel, with the same easing and flush discipline as Start.
    void drawSlidingPanel(void (*draw)(),int x,int y)
    {
        C3D_Mtx saved; C2D_ViewSave(&saved);
        C2D_ViewTranslate(static_cast<float>(x),static_cast<float>(y));
        draw(); C2D_Flush(); C2D_ViewRestore(&saved);
    }
    bool confirmationVisible()
    {
        return noticeOpen || captureModalVisible() || saveNameConfirmationOpen || fileOpenConfirmationOpen || confirmationAction!=0;
    }
    bool floatingNoticeOverlayVisible()
    {
        return (noticeOpen && !saveSuccessNotice) || captureModalVisible();
    }
    bool warningBackHit(float x,float y)
    {
        return x>=SMALL_SELECTOR.x && x<SMALL_SELECTOR.x+SMALL_SELECTOR.w && y>=SMALL_SELECTOR.footer && y<SMALL_SELECTOR.y+SMALL_SELECTOR.h;
    }
    void drawErrorWindow(const std::string& message)
    {
        drawSelectorWindow(SMALL_SELECTOR);
        drawWarningHeading(SMALL_SELECTOR.y,theme().ink);
        std::vector<std::string> lines;
        std::string line,word;
        constexpr float scale=0.72f,maxWidth=250.0f;
        const auto addWord=[&]()
        {
            if(word.empty()) return;
            const std::string candidate=line.empty()?word:line+" "+word;
            if(!line.empty() && measureTextWidthAtScale(candidate,scale)>maxWidth)
            { lines.push_back(line); line=word; }
            else line=candidate;
            word.clear();
        };
        for(char ch:message) { if(ch==' ') addWord(); else word+=ch; }
        addWord(); if(!line.empty()) lines.push_back(line);
        const float step=std::min(28.0f,121.0f/std::max(1.0f,static_cast<float>(lines.size())));
        const float top=126.0f-step*lines.size()*0.5f;
        for(std::size_t i=0;i<lines.size();++i)
            drawInterfaceBold(lines[i].c_str(),35,top+i*step,250,step,scale,theme().ink,0.985f,true);
        drawSelectorWindowBack(SMALL_SELECTOR);
    }
    void drawCaptureConfirmation()
    {
        if(captureStage==CaptureStage::Confirm)
            drawNativeNotice(5,captureSelection);
        else
        {
            const char* line1;const char* line2;const char* line3="";
            if(captureStage==CaptureStage::Collision)
            {
                line1=mainMenuEnglish?"The file name already exists.":"El nombre de archivo ya existe.";
                line2=mainMenuEnglish?"Enter a new name for":"Introduce un nuevo nombre";
                line3=mainMenuEnglish?"your screenshot.":"para tu captura de pantalla.";
            }
            else if(captureStage==CaptureStage::Invalid)
            {
                line1=mainMenuEnglish?"Invalid file name.":"Nombre de archivo no válido.";
                line2=mainMenuEnglish?"Enter a new name.":"Introduce un nuevo nombre.";
            }
            else if(captureStage==CaptureStage::AlbumError)
            {
                line1=mainMenuEnglish?"Screenshot saved in Laura.":"Captura guardada en Laura.";
                line2=mainMenuEnglish?"Could not export to the album.":"No se pudo exportar al álbum.";
            }
            else
            {
                line1=mainMenuEnglish?"Could not save screenshot.":"No se pudo guardar la captura.";
                line2=mainMenuEnglish?"Check the SD card.":"Comprueba la tarjeta SD.";
            }
            drawErrorWindow(std::string(line1)+" "+line2+(line3[0]?std::string(" ")+line3:""));
        }
    }
    void drawNotice()
    {
        drawErrorWindow(uiText(noticeMessage.c_str()));
    }
    void drawFloatingNoticeOverlay(u64 now)
    {
        if(!floatingNoticeOverlayVisible()) return;
        const float progress=confirmSlide.value(now);
        if(progress<=0.0f) return;
        clearBottomClip();
        C2D_DrawRectSolid(0,0,0.949f,320,240,C2D_Color32(0,0,0,static_cast<u8>(65.0f*progress)));
        drawSlidingPanel(noticeOpen?drawNotice:drawCaptureConfirmation,
            static_cast<int>(std::round(320.0f*(progress-1.0f))),0);
    }

    void syncConfirmationSlide(u64 now)
    {
        if(noticeOpen) return;
        if(confirmationVisible() && pendingConfirmationChoice==-2 && confirmSlide.to==0.0f)
            confirmSlide.set(true,now,240);
        else if(!confirmationVisible() && pendingConfirmationChoice==-2)
            confirmSlide.snap(false);
    }
    void drawBottomScreen(bool shift,bool alt)
    {
        const u64 now=osGetTime();
        syncMenuTransitions(now);
        syncConfirmationSlide(now);
        const int confirmRight=floatingNoticeOverlayVisible()?0:static_cast<int>(std::round(320.0f*confirmSlide.value(now)));
        const int mainTop=static_cast<int>(std::round(240.0f*(1.0f-startSlide.value(now))));
        const int formatOffset=-static_cast<int>(std::round(214.0f*(1.0f-formatSlide.value(now))));
        const int formatBottom=std::max(26,std::min(240,240+formatOffset));
        const int formatTop=26;
        const int searchLeft=static_cast<int>(std::round(320.0f*(1.0f-searchSlide.value(now))));
        const int browserLeft=static_cast<int>(std::round(320.0f*(1.0f-browserSlide.value(now))));
        const int saveLeft=static_cast<int>(std::round(320.0f*(1.0f-savePanelSlide.value(now))));
        const int settingsLeft=static_cast<int>(std::round(320.0f*(1.0f-settingsSlide.value(now))));
        const int handednessLeft=static_cast<int>(std::round(320.0f*(1.0f-handednessSlide.value(now))));
        const int preferencesLeft=static_cast<int>(std::round(320.0f*(1.0f-preferencesSlide.value(now))));
        const int preferencesFontLeft=static_cast<int>(std::round(320.0f*(1.0f-preferencesFontSlide.value(now))));
        // All Start confirmations share the same floating window and backdrop.
        if((confirmationAction!=0 || fileOpenConfirmationOpen || saveNameConfirmationOpen || saveSuccessNotice) && (!noticeOpen || saveSuccessNotice))
        {
            clearBottomClip();
            drawSlidingPanel(saveNameConfirmationOpen?drawSavePanel:fileOpenConfirmationOpen?drawFileBrowser:drawMainMenu,0,0);
            const u8 shade=static_cast<u8>(65.0f*confirmSlide.value(now));
            if(shade) C2D_DrawRectSolid(0,0,0.94f,320,240,C2D_Color32(0,0,0,shade));
            if(confirmRight>0)
                drawSlidingPanel(saveSuccessNotice?drawSaveSuccessNotice:saveNameConfirmationOpen?drawSaveNameConfirmation:fileOpenConfirmationOpen?drawFileOpenConfirmation:confirmationAction==4?drawRecoveryNotice:confirmationAction==3?drawExitNotice:drawNewDocumentNotice,confirmRight-320,0);
            clearBottomClip(); return;
        }
        if(settingsLeft<320 || handednessLeft<320 || preferencesLeft<320 || preferencesFontLeft<320)
        {
            if(settingsLeft>0) { clipBottomRegion(0,0,settingsLeft,240); drawSlidingPanel(drawMainMenu,0,0); }
            const int childLeft=std::min(handednessLeft,preferencesLeft);
            if(childLeft>settingsLeft)
            { clipBottomRegion(settingsLeft,0,childLeft,240); drawSlidingPanel(drawSettingsMenu,settingsLeft,0); }
            if(childLeft<320)
            { clipBottomRegion(childLeft,0,320,240); drawSlidingPanel(preferencesLeft<handednessLeft?drawPreferencesMenu:drawHandednessMenu,childLeft,0); }
            if(preferencesFontLeft<320)
            {
                clearBottomClip();
                const u8 shade=static_cast<u8>(70.0f*preferencesFontSlide.value(now));
                C2D_DrawRectSolid(0,0,0.95f,320,240,C2D_Color32(0,0,0,shade));
                drawSlidingPanel(drawPreferencesSelector,preferencesFontLeft,0);
            }
            clearBottomClip(); return;
        }
        if(saveLeft<320)
        {
            if(saveLeft>confirmRight)
            {
                clipBottomRegion(confirmRight,0,saveLeft,240);
                drawSlidingPanel(drawMainMenu,0,0);
            }
        }
        else
        {
        if(mainTop>0)
        {
            if(searchLeft>confirmRight)
            {
                // Paint the exposed regions of the editor only.
                clipBottomRegion(confirmRight,0,searchLeft,std::min(mainTop,formatTop)); drawToolbar();
                if(mainTop>formatTop)
                {
                    if(formatBottom>formatTop)
                    {
                        clipBottomRegion(confirmRight,formatTop,searchLeft,std::min(mainTop,formatBottom));
                        drawSlidingPanel(drawFormatMenu,0,formatOffset);
                    }
                    if(mainTop>formatBottom)
                    {
                        clipBottomRegion(confirmRight,formatBottom,searchLeft,mainTop);
                        // Skip the preview only when the entire band, including
                        // its text and cursor, is outside the visible editor strip.
                        if(mainTop>25 && formatBottom<85) drawWordViewer();
                        else previewCursorStops.clear();
                        drawKeyboard(shift,alt,formatBottom,mainTop);
                        if(capsLock && mainTop>56 && formatBottom<82)
                            drawText(uiText("MAY"),283,64,0.30f,theme().hint);
                    }
                }
            }
        }
        const float modalProgress=formatModalSlide.value(now);
        if(modalProgress>0.0f && formatModalKind && formatMenuOpen && mainTop==240 && searchLeft==320 && confirmRight==0)
        {
            clearBottomClip();
            const u8 shade=static_cast<u8>(70.0f*modalProgress);
            C2D_DrawRectSolid(0,0,0.95f,320,240,C2D_Color32(0,0,0,shade));
            drawSlidingPanel(drawFormatSelectorWindow,static_cast<int>(std::round(320.0f*(1.0f-modalProgress))),0);
        }
        if(mainTop>0)
        {
            if(searchLeft<320 && confirmRight<320)
            {
                const int resultLeft=searchLeft+static_cast<int>(std::round((320-searchLeft)*(1.0f-searchResultSlide.value(now))));
                if(resultLeft>std::max(searchLeft,confirmRight))
                {
                    clipBottomRegion(std::max(searchLeft,confirmRight),0,resultLeft,mainTop);
                    drawSlidingPanel(drawSearchReplace,searchLeft,0);
                }
                if(resultLeft<320)
                {
                    clipBottomRegion(std::max(resultLeft,confirmRight),0,320,mainTop);
                    drawSlidingPanel(drawSearchResultsPanel,resultLeft,0);
                }
            }
        }
        if(mainTop<240 && confirmRight<320)
        {
            if(browserLeft>confirmRight)
            {
                clipBottomRegion(confirmRight,mainTop,browserLeft,240);
                drawSlidingPanel(drawMainMenu,0,mainTop);
            }
        }
        if(browserLeft<320 && confirmRight<320)
        {
            clipBottomRegion(std::max(browserLeft,confirmRight),0,320,240);
            drawSlidingPanel(drawFileBrowser,browserLeft,0);
        }
        }
        if(saveLeft<320 && confirmRight<320)
        {
            clipBottomRegion(std::max(saveLeft,confirmRight),0,320,240);
            drawSlidingPanel(drawSavePanel,saveLeft,0);
        }
        clearBottomClip();
    }

    void drawEditor(bool shift,bool alt)
    {
        if(aptShouldClose() || !C3D_FrameBegin(C3D_FRAME_SYNCDRAW)) return;

        C2D_TextBufClear(textBuffer);

        const u64 manualNow=osGetTime();
        cursorVisibleThisFrame=manualNow-cursorLastMoved<700 || (manualNow/CURSOR_BLINK_INTERVAL)%2==0;
        float manualProgress=manualOpen?manualEntrySlide.value(manualNow):0.0f;
        if(manualOpen && !manualEntrySlide.moving(manualNow))
        {
            if(manualEntrySlide.to==0.0f)
            {
                manualOpen=false; mainMenuOpen=true;
                startSlide.snap(true);
                manualProgress=0.0f;
            }
            else
            {
                drawManualPage(manualNow);
                C3D_FrameEnd(0);
                return;
            }
        }
        const bool manualTransition=manualOpen;
        if(aboutOpen && !aboutEntrySlide.moving(manualNow))
        {
            if(aboutEntrySlide.to==0.0f)
            {
                aboutOpen=false; mainMenuOpen=true;
                startSlide.snap(true);
            }
            else
            {
                drawAboutScreen(manualNow);
                C3D_FrameEnd(0);
                return;
            }
        }
        const bool sectionTransition=manualTransition || aboutOpen;
        const float sectionProgress=aboutOpen?aboutEntrySlide.value(manualNow):manualProgress;
        const int sectionTopLeft=static_cast<int>(std::round(400.0f*(1.0f-sectionProgress)));
        const int sectionBottomLeft=static_cast<int>(std::round(320.0f*(1.0f-sectionProgress)));

        const int browserTopLeft=static_cast<int>(std::round(400.0f*(1.0f-browserSlide.value(manualNow))));
        C2D_TargetClear(topScreen,theme().canvas);
        C2D_SceneBegin(topScreen);
        if(sectionTransition)
        {
            C2D_Flush();
            C3D_SetScissor(GPU_SCISSOR_NORMAL,0,400-sectionTopLeft,240,400);
        }

        if(browserTopLeft>0)
        {
            if(browserTopLeft<400)
            {
                C2D_Flush();
                C3D_SetScissor(GPU_SCISSOR_NORMAL,0,400-browserTopLeft,240,400);
            }
            drawPage();
            if(!viewportDetached) updateScroll();
            else { ensureVisualLines(); if(visualLines.empty()) firstVisibleLine=0; else firstVisibleLine=std::min(firstVisibleLine,visualLines.size()-1); }
            drawDocument();
            if(hudFadeActive)
            {
                constexpr u64 INFO_FADE_DURATION=180;
                const u64 infoFadeElapsed=osGetTime()-hudFadeStart;
                if(infoFadeElapsed>=INFO_FADE_DURATION)
                {
                    hudFadeActive=false;
                    if(hudFadeOut) hudVisible=false;
                    else if(hudVisible) drawInfoBars();
                    hudFadeOut=false;
                }
                else if(hudFadeOut)
                {
                    // El velo cubre progresivamente las barras; el último
                    // fotograma no debe dibujarlas antes de ocultarlas.
                    if(hudVisible) drawInfoBars();
                    const u8 coverAlpha=static_cast<u8>((infoFadeElapsed*255)/INFO_FADE_DURATION);
                    const u32 veil=withAlpha(theme().canvas,coverAlpha);
                    C2D_DrawRectSolid(0,0,1.0f,400,20,veil);
                    C2D_DrawRectSolid(0,224,1.0f,400,16,veil);
                }
                else
                {
                    if(hudVisible) drawInfoBars();
                    const u8 coverAlpha=static_cast<u8>(255-(infoFadeElapsed*255)/INFO_FADE_DURATION);
                    const u32 veil=withAlpha(theme().canvas,coverAlpha);
                    C2D_DrawRectSolid(0,0,1.0f,400,20,veil);
                    C2D_DrawRectSolid(0,224,1.0f,400,16,veil);
                }
            }
            else if(hudVisible)
            {
                drawInfoBars();
            }
            drawSizeIndicator(osGetTime());
            const float searchProgress=searchSlide.value(manualNow),formatProgress=formatSlide.value(manualNow);
            const float bannerProgress=std::max(searchProgress,formatProgress);
            if(bannerProgress>0.0f)
            {
                const bool searching=searchProgress>=formatProgress;
                const float modalProgress=formatModalSlide.value(manualNow);
                const int sub=modalProgress>=0.5f?formatModalKind:0;
                const char* title=searching?(mainMenuEnglish?"Search and Replace":"Buscar y reemplazar"):
                    sub==1?(mainMenuEnglish?"FORMAT - LISTS":"FORMATO - LISTAS"):
                    sub==2?(mainMenuEnglish?"FORMAT - FONTS":"FORMATO - FUENTES"):
                    sub==3?(mainMenuEnglish?"FORMAT - STYLE":"FORMATO - ESTILO"):
                    sub==4?(mainMenuEnglish?"FORMAT - TEXT SIZE":"FORMATO - TAMAÑO DE TEXTO"):
                    (mainMenuEnglish?"FORMAT":"FORMATO");
                float progress=bannerProgress;
                if(!searching && dropdownSliding(manualNow))
                {
                    progress*=std::fabs(2.0f*modalProgress-1.0f);
                }
                const float y=240.0f-32.0f*progress;
                if(progress>0.0f)
                {
                    drawStartRoundedFace(0,y,400,52,18,C2D_Color32(140,156,111,255),C2D_Color32(54,72,35,255),0.999f);
                    drawStartRoundedFace(2,y+2,396,50,16,COLOR_LAURA,COLOR_LAURA,1.0f);
                    drawInterfaceBold(title,8,y+1,384,30,0.80f,COLOR_BLANCO,1.0f,true);
                }
            }
        }
        if(browserTopLeft<400)
        {
            C2D_Flush();
            C3D_SetScissor(GPU_SCISSOR_NORMAL,0,0,240,400-browserTopLeft);
            drawSlidingPanel(drawFileBrowserTop,browserTopLeft,0);
            clearBottomClip();
        }
        drawClipboardFeedback(osGetTime());
        drawHandednessTop(osGetTime());

        if(sectionTransition)
        {
            C2D_Flush();
            if(sectionTopLeft<400)
            {
                C3D_SetScissor(GPU_SCISSOR_NORMAL,0,0,240,400-sectionTopLeft);
                C3D_Mtx saved; C2D_ViewSave(&saved);
                C2D_ViewTranslate(static_cast<float>(sectionTopLeft),0);
                if(aboutOpen) drawAboutTop(manualNow);
                else drawManualTop(manualNow);
                C2D_Flush(); C2D_ViewRestore(&saved);
            }
            clearBottomClip();
        }

        C2D_TargetClear(bottomScreen,fileBrowserOpen?theme().paper:theme().canvas);
        C2D_SceneBegin(bottomScreen);

        if(sectionTransition)
        {
            if(sectionBottomLeft>0)
            {
                clipBottomRegion(0,0,sectionBottomLeft,240);
                drawSlidingPanel(drawMainMenu,0,0);
            }
            if(sectionBottomLeft<320)
            {
                clipBottomRegion(sectionBottomLeft,0,320,240);
                C3D_Mtx saved; C2D_ViewSave(&saved);
                C2D_ViewTranslate(static_cast<float>(sectionBottomLeft),0);
                if(aboutOpen) drawAboutPanel(aboutPage,aboutPageActionSelection);
                else drawManualPanel(manualSection,manualPage,manualPageActionSelection);
                C2D_Flush(); C2D_ViewRestore(&saved);
            }
            clearBottomClip();
        }
        else drawBottomScreen(shift,alt);
        drawFloatingNoticeOverlay(manualNow);

        C3D_FrameEnd(0);
    }

    int getTouchedKey(float x,float y)
    {
        const u64 now=osGetTime();
        if(startSlide.moving(now) || searchSlide.moving(now) || browserSlide.moving(now)) return -1;
        if(mainMenuOpen)
        {
            if(fileBrowserOpen)
            {
                if(!fileOpenConfirmationOpen && x>=0 && x<320 && y>=BROWSER_CLOSE_Y && y<240)
                    return 310;
                if(!fileOpenConfirmationOpen)
                {
                    for(int i=0;i<4;++i)
                    {
                        const float bx=BROWSER_ACTION_X+(i%2)*BROWSER_ACTION_STEP_X,by=BROWSER_ACTION_Y+(i/2)*BROWSER_ACTION_STEP_Y;
                        if(x>=bx && x<bx+BROWSER_ACTION_W && y>=by && y<by+BROWSER_ACTION_H) return 330+i;
                    }
                    const float rowTop=BROWSER_LIST_Y+1.0f;
                    if(x>=BROWSER_LIST_X+1 && x<BROWSER_SCROLL_X &&
                       y>=rowTop && y<rowTop+BROWSER_VISIBLE_ROWS*BROWSER_ROW_H)
                    {
                        const int row=static_cast<int>((y-rowTop)/BROWSER_ROW_H);
                        if(fileBrowserFirstVisible+row<static_cast<int>(fileBrowserEntries.size()))
                            return 400+fileBrowserFirstVisible+row;
                    }
                }
                return -1;
            }
            if(confirmationAction!=0) return -1;
            if(x>=0 && x<320 && y>=START_CLOSE_Y && y<START_CLOSE_Y+START_CLOSE_H) return 310;
            for(int i=0;i<8;++i)
            {
                const auto r=startMenuButtonRect(i);
                if(x>=r.x && x<r.x+r.width && y>=r.y && y<r.y+r.height) return 300+i;
            }
            return -1;
        }

        if(searchReplaceOpen)
        {
            if(searchResultSlide.moving(now)) return -1;
            if(y>=208 && y<240) return 325;
            if(x>=7 && x<313 && y>=(searchResultsOpen?53:37) && y<(searchResultsOpen?89:73)) return searchResultsOpen?321:320;
            if(!searchResultsOpen)
            {
                if(x>=7 && x<194 && y>=84 && y<137) return 327;
                if(x>=7 && x<194 && y>=141 && y<194) return 328;
                if(x>=201 && x<313 && y>=84 && y<194) return 329;
            }
            else for(int i=0;i<4;++i)
            {
                const float bx=4+(i%2)*157.0f,by=95+(i/2)*54.0f;
                if(x>=bx && x<bx+155 && y>=by && y<by+51) return i==3?326:322+i;
            }
            return -1;
        }

        if(formatMenuOpen && (formatDropdown || dropdownSliding(now))) return getFormatMenuAction(x,y);

        // El menú de inicio sí es modal y ya retornó arriba.
        // En Aa, la barra conserva prioridad táctil: sus siete botones
        // siguen activos mientras el panel de formato permanece desplegado.
        if(y>=3.0f && y<26.0f)
        {
            for(int i=0;i<7;++i)
            {
                const float left=4.0f+static_cast<float>(i)*45.0f;
                if(x>=left && x<=left+43.0f)
                    return 110+i;
            }
            return -1;
        }

        if(formatSlide.moving(now)) return -1;
        if(formatMenuOpen)
        {
            // Sólo las áreas del propio panel reciben toques mientras Aa
            // está abierto; el teclado virtual queda bloqueado.
            return getFormatMenuAction(x,y);
        }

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

    void activateToolbar(int n)
    {
        if(plainTextMode && n>=110 && n<=114)
        {
            plainRejectedButton=n-110; plainRejectedAt=osGetTime();
            showClipboardFeedback(ClipboardFeedback::PlainText); return;
        }
        switch(n)
        {
            case 110:
                toggleStyle(&TextStyle::bold,boldEnabled);
                break;

            case 111:
                toggleStyle(&TextStyle::italic,italicEnabled);
                break;

            case 112:
                toggleStyle(&TextStyle::underline,underlineEnabled);
                break;

            case 113:
                changeAlignment();
                break;

            case 114:
                changeLineSpacing();
                break;

            case 115:
                setFormatMenu(!formatMenuOpen);
                break;

            case 116:
                showParagraphMarks=!showParagraphMarks;
                persistEditorPreferences();
                break;
        }
    }

    // The input paths only select/confirm; this function owns every Start action.
    void activateMainMenuAction(int selected)
    {

        if(selected==1) openFileBrowser();
        else if(selected==0 || selected==7)
        {
            confirmationAction=selected==0 ? 1 : 3;
            confirmationSelection=(selected==7 && documentModified)?2:1;


        }
        else if(selected==2)
        {
            if(currentFilePath.empty()) beginSaveAs(false);
            else if(saveDocumentToPath(currentFilePath))
            {

                removeRecoveryFiles();
                showSaveSuccess();
            }

        }
        else if(selected==3)
        {
            beginSaveAs();
        }
        else if(selected==4)
        {
            manualOpen=true;
            resetManualNavigation();
            manualEntrySlide.set(true,osGetTime(),240);
            mainMenuOpen=false;

            activeTouchKey=-1;
            nextRepeatTime=0;
        }
        else if(selected==5)
        {

            setSettingsOpen(true);
        }
        else if(selected==6)
        {
            aboutOpen=true;
            aboutPage=0; aboutPageSlide.active=false;
            aboutPageActionSelection=1;
            beginAboutIntro();
            aboutEntrySlide.snap(false); aboutEntrySlide.set(true,osGetTime(),240);
            mainMenuOpen=false;
            activeTouchKey=-1; nextRepeatTime=0;
        }
        else
            showNotice("Accion no disponible");
    }

    void activateKeyboardKey(int key,bool shift,bool alt)
    {
        if(mainMenuOpen && fileBrowserOpen && !fileOpenConfirmationOpen && key>=330 && key<=333)
        {
            const int action=key-330;
            fileBrowserAction=action;
            beginBrowserAction(action);
            return;
        }
        if(mainMenuOpen && fileBrowserOpen && !fileOpenConfirmationOpen && key>=400 && key<400+static_cast<int>(fileBrowserEntries.size()))
        {
            const int row=key-400;
            selectBrowserEntry(row); fileBrowserAction=-1;
            fileBrowserMessage="Selecciona un documento";
            return;
        }
        if(mainMenuOpen && key>=300 && key<=307)
        {
            const int selected=key-300;
            mainMenuSelection=selected;
            activateMainMenuAction(selected);
            return;
        }
        if(mainMenuOpen && key==310)
        {
            if(fileBrowserOpen) { closeFileBrowser(); return; }
            setStartMenu(false);


            return;
        }
        if(searchReplaceOpen && key>=320 && key<=329)
        {
            if(key!=325) searchFocus=key>=326?key-321:key-320;
            if(key==320) editSearchField(true);
            else if(key==321) editSearchField(false);
            else if(key==322) findPreviousSearchMatch();
            else if(key==323) findNextSearchMatch();
            else if(key==324) replaceCurrentSearchMatch();
            else if(key==326) replaceAllSearchMatches();
            else if(key==327 || key==328) { if(key==327) searchCaseSensitive=!searchCaseSensitive; else searchWholeWord=!searchWholeWord; resetSearchResults(); }
            else if(key==329)
            {
                if(searchText.empty()) { editSearchField(true); if(searchText.empty()) return; }
                resetSearchResults();
                findNextSearchMatch();
                setSearchResults(true);
            }
            else if(searchResultsOpen) { setSearchResults(false); searchMatchStart=std::string::npos; clearSelection(); }
            else { setSearchMenu(false); searchMatchStart=std::string::npos; clearSelection(); }
            return;
        }
        if(searchReplaceOpen) return;
        if(key>=201 && key<=280)
        {
            if(!formatDropdown && key<250 && key!=204)
            {
                formatFocus=key;

            }
            activateFormatMenu(key);
            return;
        }

        if(key>=110 && key<=116)
        {
            activateToolbar(key);
            return;
        }

        if(key==103)
        {
            if(alt)
                deleteLine();
            else if(shift)
                deleteWord();
            else
                backspace();

            return;
        }

        if(key==104)
        {
            if(alt)
                insertPageBreak();
            else if(shift)
                insertParagraphBreak(false);
            else
                insertLineBreak();

            return;
        }

        if(key==105)
        {
            const u64 now=osGetTime();
            if(capsLock)
            {
                capsLock=false; virtualShift=false; lastTouchShiftPress=0;
            }
            else if(lastTouchShiftPress && now-lastTouchShiftPress<=CAPS_DOUBLE_PRESS_MS)
            {
                capsLock=true; virtualShift=false; lastTouchShiftPress=0;
            }
            else
            {
                virtualShift=!virtualShift;
                lastTouchShiftPress=now;
            }
            lastLPress=0;
            return;
        }
        if(key==106) { virtualAltGr=!virtualAltGr; return; }
        if(key==101)
        {
            if(shift && alt)
                resetIndent();
            else if(alt)
                increaseIndent();
            else if(shift)
                insertTab();
            else
                insertCharacter(" ");

            return;
        }

        if(key<0 || key>=50)
            return;

        const int r=key/10;
        const int c=key%10;

        const KeyDefinition& k=keyboard[r][c];

        if(key==37 && shift)
        {
            insertCharacter(";");
            return;
        }

        if(key==38 && alt)
        {
            insertCharacter("…");
            return;
        }

        if(key==38 && shift)
        {
            insertCharacter(":");
            return;
        }

        if(r==3 && c==9)
        {
            activateDeadKey(alt?"`":(shift?"¨":"´"));
            return;
        }

        if(r==0 && c==8 && alt)
        {
            activateDeadKey("^");
            return;
        }

        if(r==3 && c==2 && alt)
        {
            insertCharacter(shift?"Ç":"ç");
            return;
        }

        const char* v=getKeyLabel(k,shift,alt,capsLock);

        if(v && v[0])
            insertCharacter(v);
    }

    void processTouch(bool shift,bool alt)
    {
        const u32 held=hidKeysHeld();

        if(!(held&KEY_TOUCH))
        {
            browserScrollDragging=false;
            menuTouchLatch=false;
            activeTouchKey=-1;
            nextRepeatTime=0;
            return;
        }

        if(menuTouchLatch)
        {
            if(!(hidKeysDown()&KEY_TOUCH)) return;
            menuTouchLatch=false;
        }
        touchPosition t;

        hidTouchRead(&t);

        if(mainMenuOpen && fileBrowserOpen && !fileOpenConfirmationOpen && !browserSlide.moving(osGetTime()))
        {
            if((hidKeysDown()&KEY_TOUCH) && t.px>=BROWSER_SCROLL_X && t.px<BROWSER_LIST_X+BROWSER_LIST_W &&
               t.py>=BROWSER_SCROLL_Y && t.py<BROWSER_SCROLL_Y+BROWSER_SCROLL_H && browserMaxFirst()>0)
            {
                browserScrollDragging=true;
                const float y=browserThumbY(),h=browserThumbHeight();
                browserScrollGrab=t.py>=y && t.py<y+h?t.py-y:h*0.5f;
            }
            if(browserScrollDragging)
            {
                const float range=std::max(1.0f,BROWSER_SCROLL_H-browserThumbHeight());
                const float fraction=std::max(0.0f,std::min(1.0f,(t.py-BROWSER_SCROLL_Y-browserScrollGrab)/range));
                fileBrowserFirstVisible=static_cast<int>(std::round(fraction*browserMaxFirst()));
                fileBrowserSelection=std::max(fileBrowserFirstVisible,std::min(fileBrowserFirstVisible+BROWSER_VISIBLE_ROWS-1,fileBrowserSelection));
                fileBrowserAction=-1;
                fileBrowserMessage="Selecciona un documento";
                activeTouchKey=-1; nextRepeatTime=0; return;
            }
        }
        if(!mainMenuOpen && !searchReplaceOpen && !formatMenuOpen && !formatSlide.moving(osGetTime()) &&
           (hidKeysDown()&KEY_TOUCH) && t.py>=34 && t.py<78 && t.px>=6 && t.px<314 &&
           !previewCursorStops.empty())
        {
            const auto nearest=std::min_element(previewCursorStops.begin(),previewCursorStops.end(),
                [&](const auto& a,const auto& b){ return std::fabs(a.first-t.px)<std::fabs(b.first-t.px); });
            clearSelection(); cursorPosition=std::min(nearest->second,document.size()); selectionAnchor=cursorPosition;
            preferredVerticalColumn=-1; pendingDeadKey.clear(); finishCursorMovement();
            activeTouchKey=-1; nextRepeatTime=0; return;
        }
        const int key=getTouchedKey(
            static_cast<float>(t.px),
            static_cast<float>(t.py)
        );

        if(key<0)
        {
            activeTouchKey=-1;
            nextRepeatTime=0;
            return;
        }

        const u64 now=osGetTime();

        const bool freshTouch=(hidKeysDown()&KEY_TOUCH)!=0;
        if(key!=activeTouchKey || freshTouch)
        {
            if((key==105 || key==106 || key>=110) && !freshTouch) return;
            activeTouchKey=key;
            if(key!=105) lastTouchShiftPress=0;

            if(viewportDetached && !mainMenuOpen && (key<100 || key==101 || key==103 || key==104)) updateScroll();
            activateKeyboardKey(key,shift,alt);
            if(key>=0 && key<100) { virtualShift=false; virtualAltGr=false; }
            else if(key==101 || key==103 || key==104) { virtualShift=false; virtualAltGr=false; }

            nextRepeatTime=now+KEY_REPEAT_DELAY;
        }
        else if(now>=nextRepeatTime)
        {
            if(key<100 || key==103 || key==104)
                activateKeyboardKey(key,shift,alt);

            nextRepeatTime=now+KEY_REPEAT_INTERVAL;
        }
    }

    void performNavigation(u32 key,u32 modifier,bool selecting)
    {
        if(viewportDetached) updateScroll();
        if(key==KEY_LEFT)
        { if(modifier==KEY_ZL) moveCursorToLineBoundary(false,selecting); else if(modifier==KEY_L) moveCursorWord(-1,selecting); else moveCursorHorizontal(-1,selecting); }
        else if(key==KEY_RIGHT)
        { if(modifier==KEY_ZL) moveCursorToLineBoundary(true,selecting); else if(modifier==KEY_L) moveCursorWord(1,selecting); else moveCursorHorizontal(1,selecting); }
        else if(key==KEY_UP)
        { if(modifier==KEY_ZL) moveCursorToPageBoundary(false,selecting); else if(modifier==KEY_L) moveCursorToParagraphBoundary(false,selecting); else moveCursorVertical(-1,selecting); }
        else if(key==KEY_DOWN)
        { if(modifier==KEY_ZL) moveCursorToPageBoundary(true,selecting); else if(modifier==KEY_L) moveCursorToParagraphBoundary(true,selecting); else moveCursorVertical(1,selecting); }
    }

    u32 navigationModifier=0;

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
    void processPhysicalNavigation(u32 pressed,u32 held,bool shift,bool alt,u64 now)
    {
        const u32 dirs[]={KEY_UP,KEY_DOWN,KEY_LEFT,KEY_RIGHT};
        u32 down=0,active=0;
        for(u32 key:dirs) if(pressed&key) { down=key; break; }
        for(u32 key:dirs) if(held&key) { active=key; break; }
        const u32 modifier=alt?static_cast<u32>(KEY_ZL):
            (shift?static_cast<u32>(KEY_L):u32{0});
        // ZL + izquierda/derecha son acciones de una sola ejecución.
        if(modifier==KEY_ZL && (active==KEY_LEFT || active==KEY_RIGHT))
        {
            if(down==KEY_LEFT || down==KEY_RIGHT) performNavigation(down,modifier,selectionMode);
            navigationKey=0; navigationModifier=modifier; nextNavigationRepeat=0;
            return;
        }
        if(down)
        {
            performNavigation(down,modifier,selectionMode);
            navigationKey=down; navigationModifier=modifier; nextNavigationRepeat=now+PHYSICAL_REPEAT_DELAY;
            return;
        }
        if(!active)
        {
            navigationKey=0; navigationModifier=modifier; nextNavigationRepeat=0;
            return;
        }
        if(navigationKey!=active || navigationModifier!=modifier)
        {
            navigationKey=active; navigationModifier=modifier; nextNavigationRepeat=now+PHYSICAL_REPEAT_DELAY;
            return;
        }
        if(now>=nextNavigationRepeat)
        {
            performNavigation(active,modifier,selectionMode);
            nextNavigationRepeat=now+PHYSICAL_REPEAT_INTERVAL;
        }
    }

    void processCstickScroll(u64 now,bool enabled)
    {
        circlePosition stick{}; hidCstickRead(&stick);
        const int dy=stick.dy,dx=stick.dx;
        const int direction=enabled && std::abs(dy)>18 && std::abs(dy)>=std::abs(dx)?(dy>0?-1:1):0;
        if(!direction) { cstickScrollDirection=0; nextCstickScroll=0; return; }
        if(direction==cstickScrollDirection && now<nextCstickScroll) return;
        const bool first=direction!=cstickScrollDirection;
        cstickScrollDirection=direction;
        nextCstickScroll=now+(first?PHYSICAL_REPEAT_DELAY:PHYSICAL_REPEAT_INTERVAL);
        ensureVisualLines();
        if(visualLines.empty()) return;
        std::size_t lastFirst=visualLines.size()-1;
        float height=getVisualLineHeight(lastFirst);
        while(lastFirst>0)
        {
            const float previousHeight=getVisualLineHeight(lastFirst-1);
            if(!(height+previousHeight<=TEXT_BOTTOM-TEXT_Y)) break;
            --lastFirst;
            height+=previousHeight;
        }
        if(direction<0 && firstVisibleLine>0) --firstVisibleLine;
        else if(direction>0 && firstVisibleLine<lastFirst) ++firstVisibleLine;
        viewportDetached=true;
    }

    u32 logicalShoulderKeys(u32 keys)
    {
        if(!leftHanded) return keys;
        u32 mapped=keys&~static_cast<u32>(KEY_L|KEY_R|KEY_ZL|KEY_ZR);
        if(keys&KEY_L) mapped|=KEY_R;
        if(keys&KEY_R) mapped|=KEY_L;
        if(keys&KEY_ZL) mapped|=KEY_ZR;
        if(keys&KEY_ZR) mapped|=KEY_ZL;
        return mapped;
    }

    void releaseAboutTurn()
    {
        if(aboutTurnTarget)
        {
            // Citro3D waits for the GPU queue here. FrameSync additionally waits
            // for VBlank events, which may be disabled after an APT suspension.
            C3D_RenderTargetDelete(aboutTurnTarget); aboutTurnTarget=nullptr;
            C3D_TexDelete(&aboutTurnTexture);
        }
        aboutPageSlide.active=false;
        aboutTurnCaptured=false;
    }

    void checkpointSystemSession()
    {
        // Never overwrite a recovery file while its recovery prompt is pending.
        if(confirmationAction!=4) performAutomaticSave();
        systemCheckpointTaken=true;
    }

    void editorAptEvent(APT_HookType type,void*)
    {
        if(type==APTHOOK_ONSUSPEND)
        {
            // APT still owns GPU and DSP access here, before jumping to HOME
            // or launching a system applet. Finish the transient About effects.
            releaseAboutAudio();
            releaseAboutTurn();
            aboutIntroStart=0;
            checkpointSystemSession();
        }
        // Citro3D restores its own GPU state on APTHOOK_ONRESTORE.
        // The next editor frame will recreate a page-turn target if needed.
    }

    void finishSystemSession()
    {
        if(!systemCheckpointTaken) checkpointSystemSession();
        // A system close has no Save/Discard dialog: leave unsaved work and
        // pending recovery intact for the next launch.
        if(!documentModified && confirmationAction!=4)
            finishNormalSession();
    }

    // Shared teardown for normal exit and partial initialization failure.
    void releaseEditorResources()
    {
        if(editorAptHookInstalled)
        {
            aptUnhook(&editorAptHookCookie);
            editorAptHookInstalled=false;
        }
        releaseAboutAudio();
        releaseAboutTurn();
        releaseDocumentFonts();
        if(fontMeasureBuffer) C2D_TextBufDelete(fontMeasureBuffer);
        if(textBuffer) C2D_TextBufDelete(textBuffer);
        textBuffer=fontMeasureBuffer=nullptr;

        C2D_SpriteSheet* const sheets[]={
            &aboutLogoSheet,&manualDiagramES,&manualDiagramEN,
            &manualControlsES,&manualControlsEN,&languageFlagES,&languageFlagEN,
            &handednessES[0],&handednessES[1],&handednessEN[0],&handednessEN[1]
        };
        for(auto* sheet:sheets)
        {
            if(*sheet) C2D_SpriteSheetFree(*sheet);
            *sheet=nullptr;
        }

        if(ptmuAvailable)
        {
            ptmuExit();
            ptmuAvailable=false;
        }
    }
}

bool Editor_Init(C3D_RenderTarget* topTarget,C3D_RenderTarget* bottomTarget)
{
    if(!topTarget || !bottomTarget)
        return false;

    topScreen=topTarget;
    bottomScreen=bottomTarget;

    ptmuAvailable=R_SUCCEEDED(ptmuInit());
    // Mantiene una copia legible de la licencia en la carpeta de documentos.
    // Si ya existe, se conserva para no sobrescribir archivos del usuario.
    ensureLicenseFile();
    aboutLogoSheet=C2D_SpriteSheetLoad("romfs:/splash.t3x");
    manualDiagramES=C2D_SpriteSheetLoad("romfs:/diagram_es.t3x");
    manualDiagramEN=C2D_SpriteSheetLoad("romfs:/diagram_en.t3x");
    manualControlsES=C2D_SpriteSheetLoad("romfs:/manual_controls_es.t3x");
    manualControlsEN=C2D_SpriteSheetLoad("romfs:/manual_controls_en.t3x");
    for(C2D_SpriteSheet sheet:{manualDiagramES,manualDiagramEN,manualControlsES,manualControlsEN})
    {
        C2D_Image image{};
        if(getValidFirstSpriteImage(sheet,image))
            C3D_TexSetFilter(image.tex,GPU_LINEAR,GPU_LINEAR);
    }
    languageFlagES=C2D_SpriteSheetLoad("romfs:/flag_es.t3x");
    languageFlagEN=C2D_SpriteSheetLoad("romfs:/flag_en.t3x");
    handednessES[0]=C2D_SpriteSheetLoad("romfs:/diestro_es.t3x");
    handednessES[1]=C2D_SpriteSheetLoad("romfs:/zurdo_es.t3x");
    handednessEN[0]=C2D_SpriteSheetLoad("romfs:/diestro_en.t3x");
    handednessEN[1]=C2D_SpriteSheetLoad("romfs:/zurdo_en.t3x");

    textBuffer=C2D_TextBufNew(32768);
    fontMeasureBuffer=C2D_TextBufNew(64);

    if(!textBuffer || !fontMeasureBuffer)
    {
        releaseEditorResources();

        return false;
    }

    document.clear();
    currentFilePath.clear();
    documentModified=false;

    cursorPosition=firstVisibleLine=0;
    viewportDetached=false; cstickScrollDirection=0; nextCstickScroll=0;
    preferredVerticalColumn=-1;

    paragraphIndents.clear();
    paragraphIndents[0]=0;
    paragraphListIds.clear();
    paragraphTextStyles.clear();

    paragraphAlignments.clear();
    paragraphAlignments[0]=0;

    paragraphLineSpacing.clear();
    paragraphLineSpacing[0]=1.0f;

    characterStyles.clear();

    capsLock=false;
    virtualShift=false; virtualAltGr=false;
    previousAnalogDirections=0;
    pendingDeadKey.clear();

    hasSelection=selectionMode=false;
    selectionAnchor=0;

    // Initialize once per editor session, not on file open/new/recovery.
    clipboard=ClipboardData{};
    clipboardFeedback=ClipboardFeedback::None;
    clipboardFeedbackFirstFrame=false;
    clipboardFeedbackStart=0;
    captureStage=CaptureStage::None; capturePixels.clear(); captureName.clear();

    boldEnabled=italicEnabled=underlineEnabled=false;

    showParagraphMarks=false;
    hudVisible=true;
    hudFadeActive=false;
    hudFadeOut=false;
    hudFadeStart=0;

    lastModified=std::time(nullptr);

    undoHistory.clear();
    redoHistory.clear();

    lastLPress=lastTouchShiftPress=nextRepeatTime=nextPhysicalRepeat=nextUndoRepeat=0;
    nextEnterRepeat=0;
    nextMenuNavigationRepeat=0;

    nextNavigationRepeat=0;
    navigationKey=0;

    activeTouchKey=-1;
    formatMenuOpen=false;
    mainMenuOpen=false;
    startSlide.snap(false); formatSlide.snap(false); searchSlide.snap(false); searchResultSlide.snap(false); confirmSlide.snap(false); browserSlide.snap(false); savePanelSlide.snap(false);
    settingsSlide.snap(false); handednessSlide.snap(false); handednessSwitch.snap(true); preferencesSlide.snap(false); preferencesFontSlide.snap(false); preferencesOpen=preferencesFontOpen=preferencesSizeOpen=preferencesSizeVisible=false;
    settingsOpen=handednessOpen=false; settingsFocus=0;
    savePanelOpen=false; saveTextWarning=false; saveStem.clear(); plainTextMode=false; plainViewSize=12.0f; plainViewFamily=FONT_LIBERATION; plainListStyle=0; pendingConfirmationChoice=-2; searchReplaceOpen=searchResultsOpen=false; menuTouchLatch=false;
    formatModalKind=0; formatModalSlide.snap(false);
    aboutOpen=false;
    aboutPage=0;
    mainMenuSelection=0;
    mainMenuEnglish=false;
    leftHanded=false;
    ensureDocumentDirectory();
    if(FILE* hand=std::fopen(HANDEDNESS_PATH,"rb"))
    {
        char value[8]={0};
        const std::size_t n=std::fread(value,1,sizeof(value)-1,hand);
        std::fclose(hand);
        leftHanded=std::string(value,n)=="LEFT";
    }
    handednessFocus=leftHanded?0:1;
    bool validLanguage=false;
    if(FILE* language=std::fopen(LANGUAGE_PATH,"rb"))
    {
        char value[3]={0};
        const std::size_t n=std::fread(value,1,2,language);
        std::fclose(language);
        const std::string selected(value,n);
        validLanguage=selected=="ES" || selected=="EN";
        mainMenuEnglish=selected=="EN";
    }
    // Existing installations keep their valid language preference; only
    // missing/invalid configuration starts the first-run language selector.
    darkMode=false;
    if(!validLanguage && !runInitialLanguageSelection())
    { releaseEditorResources(); return false; }
    if(FILE* savedTheme=std::fopen(THEME_PATH,"rb"))
    {
        char value[8]={0};
        const std::size_t n=std::fread(value,1,sizeof(value)-1,savedTheme);
        std::fclose(savedTheme);
        darkMode=std::string(value,n)=="DARK";
    }

    confirmationAction=0;
    confirmationSelection=1;

    fileBrowserOpen=false;
    fileOpenConfirmationOpen=false;
    fileOpenConfirmationSelection=1;

    fileBrowserEntries.clear();
    fileBrowserSelection=0;
    fileBrowserFirstVisible=0;


    fileBrowserMessage.clear();
    currentFilePath.clear();
    documentModified=false;
    manualOpen=false;
    resetManualNavigation();
    aboutPageSlide.active=false;
    saveNameConfirmationOpen=false;
    noticeOpen=false; saveSuccessNotice=false; noticeStart=0; noticeMessage.clear();
    saveNameConfirmed=false; saveOverwriteConfirmed=false;
    sdMissing=false; lastSdProbe=lastSdPulse=0; automaticSaveInProgress=false;
    saveNameJustOpened=false;
    pendingSaveName.clear();
    saveNameSelection=1;
    aboutEntrySlide.snap(false);
    formatDropdown=0;
    loadEditorPreferences();
    typingFontSize=defaultFontSize;
    typingFamily=defaultFontFamily;
    typingTextColor=COLOR_CARBON;
    typingBackgroundColor=COLOR_BLANCO;
    sliderCalibrated=false;
    sliderMovementActive=false;
    sliderUndoPushed=false;
    sizeIndicatorVisible=false;
    sliderLastPosition=-1.0f;

    buildVisualLines();
    initializeRecoverySession();
    editorExitRequested=false;
    systemCheckpointTaken=false;
    aptHook(&editorAptHookCookie,editorAptEvent,nullptr);
    editorAptHookInstalled=true;

    return true;
}

void Editor_RejectCapture() { showClipboardFeedback(ClipboardFeedback::CameraDenied); }
void Editor_DrawCaptureFeedback() { drawClipboardFeedback(osGetTime()); }

bool Editor_IsEnglish()
{
    return mainMenuEnglish;
}
u32 Editor_ThemeCanvas() { return theme().canvas; }
u32 Editor_ThemeInk() { return theme().ink; }
u32 Editor_ThemeHint() { return theme().hint; }

void Editor_Run()
{
    // Evita que mantener B tras cerrar un menú active Deshacer en el editor.
    bool suppressBUndoUntilRelease=false;
    u64 lastSelectPress=0;
    while(!editorExitRequested && !aptShouldClose() && aptMainLoop())
    {
        systemCheckpointTaken=false;
        hidScanInput();

        const u32 pressed=logicalShoulderKeys(hidKeysDown());
        const u32 held=logicalShoulderKeys(hidKeysHeld());

        if(!(held&KEY_B)) suppressBUndoUntilRelease=false;

        const bool shift=(held&KEY_L)!=0 || virtualShift;
        const bool alt=(held&KEY_ZL)!=0 || virtualAltGr;

        const u64 now=osGetTime();
        // Only two isolated SELECT presses qualify. Navigation, modifiers,
        // touch input and modal transitions cancel a pending double press.
        const bool selectTapEligible=!formatMenuOpen && !noticeOpen && captureAllowed(now) &&
            !(held&~static_cast<u32>(KEY_SELECT)) &&
            (!(lastSelectPress || (pressed&KEY_SELECT)) || readAnalogDirections()==0);
        if(!selectTapEligible || (lastSelectPress && now-lastSelectPress>SELECT_DOUBLE_PRESS_MS))
            lastSelectPress=0;
        pollSdCard(now);

        if((pressed&KEY_START) && (held&KEY_L) && !noticeOpen)
        {
            if(captureAllowed(now)) takeDocumentCapture();
            else showClipboardFeedback(ClipboardFeedback::CameraDenied);
            drawEditor(shift,alt); continue;
        }

        if(noticeOpen)
        {
            const u64 elapsed=now-noticeStart;
            const u64 duration=saveSuccessNotice?SAVE_SUCCESS_DURATION_MS:NOTICE_DURATION_MS;
            bool dismiss=false;
            if(!saveSuccessNotice && !confirmSlide.moving(now))
            {
                dismiss=(pressed&(KEY_A|KEY_B))!=0;
                if(pressed&KEY_TOUCH)
                {
                    touchPosition t; hidTouchRead(&t);
                    dismiss=warningBackHit(t.px,t.py);
                }
                if(dismiss) { suppressBUndoUntilRelease=(held&KEY_B)!=0; menuTouchLatch=(held&KEY_TOUCH)!=0; }
            }
            if(elapsed>=duration || (confirmSlide.to==0.0f && !confirmSlide.moving(now)))
            {
                noticeOpen=false; saveSuccessNotice=false;
                noticeMessage.clear();
                confirmSlide.snap(false);
            }
            else if((dismiss || elapsed>=duration-NOTICE_SLIDE_OUT_MS) && confirmSlide.to!=0.0f)
                confirmSlide.set(false,now,NOTICE_SLIDE_OUT_MS);
            drawEditor(shift,alt); continue;
        }

        syncConfirmationSlide(now);
        if(pendingConfirmationChoice!=-2)
        {
            if(confirmSlide.moving(now)) { drawEditor(shift,alt); continue; }
            const int choice=pendingConfirmationChoice;
            pendingConfirmationChoice=-2;
            if(captureModalVisible()) finishCaptureChoice(choice);
            else if(saveNameConfirmationOpen)
                finishSaveName(choice==0);
            else if(fileOpenConfirmationOpen)
            {
                finishBrowserAction(choice);
            }
            else if(confirmationAction!=0)
            {
                const int action=confirmationAction;
                confirmationAction=0;
                if(action==3 && documentModified)
                {
                    if(choice==0)
                    {
                        if(currentFilePath.empty()) { exitAfterSave=beginSaveAs(false); }
                        else if(saveDocumentToPath(currentFilePath))
                        {
                            removeRecoveryFiles(); showClipboardFeedback(ClipboardFeedback::DocumentSaved); editorExitRequested=true;
                        }

                    }
                    else if(choice==1) editorExitRequested=true;
                }
                else if(choice>=0 && (choice==0 || action==4))
                {
                    confirmationSelection=choice;
                    performConfirmedAction(action);
                }

            }
            suppressBUndoUntilRelease=(held&KEY_B)!=0;
            menuTouchLatch=(held&KEY_TOUCH)!=0;
            if(editorExitRequested) break;
            drawEditor(shift,alt); continue;
        }
        if(confirmationVisible() && confirmSlide.moving(now))
        {
            drawEditor(shift,alt); continue;
        }

        if(captureStage==CaptureStage::Preview)
        {
            if(now-capturePreviewStart>=CAPTURE_ICON_HOLD+CAPTURE_ICON_FADE &&
               (clipboardFeedback!=ClipboardFeedback::Camera || (!clipboardFeedbackFirstFrame && now-clipboardFeedbackStart>=CAPTURE_ICON_HOLD+CAPTURE_ICON_FADE))) requestCaptureName();
            drawEditor(shift,alt); continue;
        }
        if(captureModalVisible())
        {
            if(captureStage==CaptureStage::Confirm)
            {
                if(pressed&KEY_LEFT) captureSelection=1;
                else if(pressed&KEY_RIGHT) captureSelection=0;
                else if(pressed&(KEY_UP|KEY_DOWN)) captureSelection=1-captureSelection;
                if(pressed&KEY_B)beginConfirmationClose(-1);
                else if(pressed&KEY_A)beginConfirmationClose(captureSelection);
                else if(pressed&KEY_TOUCH)
                {
                    touchPosition touch;hidTouchRead(&touch);
                    const int target=nativeNoticeTouchChoice(touch.px,touch.py);
                    if(target>=0)
                    {
                        captureSelection=target;
                        beginConfirmationClose(target);
                    }
                }
            }
            else if(pressed&(KEY_A|KEY_B))beginConfirmationClose(0);
            else if(pressed&KEY_TOUCH)
            {
                touchPosition touch;hidTouchRead(&touch);
                if(warningBackHit(touch.px,touch.py))beginConfirmationClose(0);
            }
            drawEditor(shift,alt);continue;
        }
        if(browserSlide.moving(now))
        {
            drawEditor(shift,alt); continue;
        }
        if(browserReturnToEditor)
        {
            browserReturnToEditor=false; setStartMenu(false);
            drawEditor(shift,alt); continue;
        }

        if(settingsOpen || handednessOpen || preferencesOpen || preferencesFontOpen || preferencesSizeOpen || settingsSlide.moving(now) || handednessSlide.moving(now) || preferencesSlide.moving(now) || preferencesFontSlide.moving(now))
        {
            if(!(held&KEY_TOUCH)) menuTouchLatch=false;
            cstickScrollDirection=0; nextCstickScroll=0;
            if(!settingsSlide.moving(now) && !handednessSlide.moving(now) && !handednessSwitch.moving(now) && !preferencesSlide.moving(now) && !preferencesFontSlide.moving(now))
            {
                if(preferencesSizeOpen)
                {
                    if(pressed&KEY_B) { setPreferencesSizeOpen(false); suppressBUndoUntilRelease=true; }
                    else if(pressed&(KEY_UP|KEY_DOWN|KEY_LEFT|KEY_RIGHT)) moveSizeSelectorFocus(preferencesSizeFocus,pressed);
                    else if(pressed&KEY_A) activatePreferencesSize(preferencesSizeFocus);
                    else if((pressed&KEY_TOUCH) && !menuTouchLatch)
                    {
                        touchPosition t; hidTouchRead(&t);
                        if(t.px>=SMALL_SELECTOR.x && t.px<SMALL_SELECTOR.x+SMALL_SELECTOR.w && t.py>=SMALL_SELECTOR.footer && t.py<SMALL_SELECTOR.y+SMALL_SELECTOR.h) setPreferencesSizeOpen(false);
                        else if(const int action=sizeSelectorAction(t.px,t.py); action>=0) activatePreferencesSize(action);
                    }
                }
                else if(preferencesFontOpen)
                {
                    if(pressed&KEY_B) { setPreferencesFontOpen(false); suppressBUndoUntilRelease=true; }
                    else if(pressed&(KEY_UP|KEY_DOWN))
                    {
                        preferencesFontFocus=std::max(static_cast<int>(FONT_LIBERATION),std::min(static_cast<int>(FONT_COUNT)-1,preferencesFontFocus+((pressed&KEY_UP)?-1:1)));

                    }
                    else if(pressed&KEY_A) confirmPreferencesFont();
                    else if(pressed&KEY_TOUCH)
                    {
                        touchPosition t; hidTouchRead(&t);
                        if(t.px>=SMALL_SELECTOR.x && t.px<SMALL_SELECTOR.x+SMALL_SELECTOR.w && t.py>=SMALL_SELECTOR.footer && t.py<SMALL_SELECTOR.y+SMALL_SELECTOR.h) setPreferencesFontOpen(false);
                        else if(t.px>=PREF_FONT_X && t.px<PREF_FONT_X+PREF_FONT_W)
                            for(int i=FONT_LIBERATION;i<FONT_COUNT;++i)
                            {
                                const float y=PREF_FONT_Y+(i-FONT_LIBERATION)*PREF_FONT_STEP;
                                if(t.py>=y && t.py<y+PREF_FONT_H)
                                {
                                    preferencesFontFocus=i;
                                    confirmPreferencesFont();
                                    break;
                                }
                            }
                    }
                }
                else if(preferencesOpen)
                {
                    if(pressed&KEY_B) { setPreferencesOpen(false); suppressBUndoUntilRelease=true; }
                    else if(pressed&(KEY_UP|KEY_DOWN))
                    { preferencesFocus=(pressed&KEY_UP)?0:1; preferencesControlFocus=0; }
                    else if(pressed&(KEY_LEFT|KEY_RIGHT))
                        preferencesControlFocus=std::max(-1,std::min(1,preferencesControlFocus+((pressed&KEY_LEFT)?-1:1)));
                    else if(pressed&KEY_A)
                    {
                        if(preferencesControlFocus) changePreference(preferencesFocus,preferencesControlFocus);
                        else activatePreference(preferencesFocus);
                    }
                    else if((pressed&KEY_TOUCH) && !menuTouchLatch)
                    {
                        touchPosition t; hidTouchRead(&t);
                        if(t.py>=208) setPreferencesOpen(false);
                        else for(int i=0;i<2;++i)
                        {
                            const auto r=preferencesButtonRect(i);
                            if(t.px>=r.x && t.px<r.x+r.width && t.py>=r.y && t.py<r.y+r.height)
                            {
                                preferencesFocus=i;
                                preferencesControlFocus=t.px<r.x+32?-1:t.px>=r.x+r.width-32?1:0;
                                if(preferencesControlFocus) changePreference(i,preferencesControlFocus);
                                else activatePreference(i);
                                break;
                            }
                        }
                    }
                }
                else if(handednessOpen)
                {
                    if(pressed&KEY_B) { setHandednessOpen(false); suppressBUndoUntilRelease=true; }
                    else if(pressed&KEY_LEFT) handednessFocus=0;
                    else if(pressed&KEY_RIGHT) handednessFocus=1;
                    else if(pressed&KEY_A) chooseHandedness(handednessFocus==0,now);
                    else if(pressed&KEY_TOUCH)
                    {
                        touchPosition t; hidTouchRead(&t);
                        if(t.py>=208) setHandednessOpen(false);
                        else if(t.py>=163 && t.py<202)
                        {
                            if(t.px>=10 && t.px<160) chooseHandedness(true,now);
                            else if(t.px>=160 && t.px<310) chooseHandedness(false,now);
                        }
                    }
                }
                else if(settingsOpen)
                {
                    if(pressed&KEY_B) { setSettingsOpen(false); suppressBUndoUntilRelease=true; }
                    else if(pressed&(KEY_UP|KEY_DOWN|KEY_LEFT|KEY_RIGHT))
                    {
                        if((pressed&KEY_UP) && settingsFocus>=2) settingsFocus-=2;
                        else if((pressed&KEY_DOWN) && settingsFocus<2) settingsFocus+=2;
                        else if((pressed&KEY_LEFT) && settingsFocus%2) --settingsFocus;
                        else if((pressed&KEY_RIGHT) && !(settingsFocus%2)) ++settingsFocus;

                    }
                    else if(pressed&KEY_A) activateSettings(settingsFocus);
                    else if(pressed&KEY_TOUCH)
                    {
                        touchPosition t; hidTouchRead(&t);
                        if(t.py>=208) setSettingsOpen(false);
                        else
                        {
                            const int target=hitSettingsButton(t.px,t.py);
                            if(target>=0)
                            {
                                settingsFocus=target;
                                activateSettings(target);
                            }
                        }
                    }
                }
            }
            activeTouchKey=-1; nextRepeatTime=0;
            drawEditor(shift,alt); continue;
        }
        if(!fileBrowserOpen && !browserSlide.moving(now) && now-lastAutoSaveTime>=30000)
        {
            performAutomaticSave();
            lastAutoSaveTime=now;
        }

        if(!manualOpen && !aboutOpen && !mainMenuOpen && confirmationAction==0)
            process3DSlider(now);
        else
            reset3DSliderAnchor();

        if(aboutOpen)
        {
            if(aboutEntrySlide.to==1.0f && !aboutEntrySlide.moving(now) && !aboutPageSlide.moving(now))
            {
                touchPosition t{}; if(pressed&KEY_TOUCH) hidTouchRead(&t);
                if((pressed&KEY_B) || ((pressed&KEY_TOUCH) && t.px>=288 && t.px<315 && t.py<29))
                {
                    releaseAboutAudio();
                    aboutEntrySlide.set(false,now,240);
                    suppressBUndoUntilRelease=true;
                    activeTouchKey=-1; navigationKey=0; nextNavigationRepeat=0;
                }
                else
                {
                    const int delta=pageNavigationInput(pressed,aboutPage,aboutTotalPages,aboutPageActionSelection);
                    if(delta)
                    {
                        aboutPreviousPage=aboutPage; aboutPreviousFocus=aboutPageActionSelection;
                        aboutPage+=delta;
                        aboutPageActionSelection=normalizePageFocus(aboutPage,aboutTotalPages,aboutPageActionSelection);
                        aboutTurnCaptured=false;
                        ensureAboutTurnTexture();
                        aboutPageSlide.duration=560;
                        aboutPageSlide.begin(delta,osGetTime());
                    }
                }
            }
            drawEditor(false,false); continue;
        }

        if(manualOpen)
        {
            if(manualEntrySlide.to==1.0f && !manualEntrySlide.moving(now) && !manualPageSlide.moving(now))
            {
                const u32 manualPressed=pressed & ~static_cast<u32>(KEY_CPAD_UP|KEY_CPAD_DOWN|KEY_CPAD_LEFT|KEY_CPAD_RIGHT|KEY_CSTICK_UP|KEY_CSTICK_DOWN|KEY_CSTICK_LEFT|KEY_CSTICK_RIGHT);
                touchPosition t{}; if(manualPressed&KEY_TOUCH) hidTouchRead(&t);
                const bool closeTouch=(manualPressed&KEY_TOUCH) &&
                    (manualSection<0?t.py>=START_CLOSE_Y:(t.px>=288 && t.px<315 && t.py<29));
                const bool back=(manualPressed&KEY_B) || closeTouch;
                if(back)
                {
                    if(manualSection>=0) changeManualPage(-1,0,-1,now);
                    else { manualEntrySlide.set(false,now,240); suppressBUndoUntilRelease=true; }
                    activeTouchKey=-1; navigationKey=0; nextNavigationRepeat=0;
                }
                else if(manualSection<0)
                {
                    if((manualPressed&KEY_LEFT) && manualSectionFocus%2) --manualSectionFocus;
                    else if((manualPressed&KEY_RIGHT) && !(manualSectionFocus%2)) ++manualSectionFocus;
                    else if((manualPressed&KEY_UP) && manualSectionFocus>=2) manualSectionFocus-=2;
                    else if((manualPressed&KEY_DOWN) && manualSectionFocus<2) manualSectionFocus+=2;
                    else if(manualPressed&KEY_A) changeManualPage(manualSectionFocus,0,1,now);
                    else if(manualPressed&KEY_TOUCH)
                    {
                        for(int i=0;i<4;++i)
                        {
                            const auto r=manualSectionRect(i);
                            if(t.px>=r.x && t.px<r.x+r.width && t.py>=r.y && t.py<r.y+r.height)
                            {
                                manualSectionFocus=i;
                                changeManualPage(i,0,1,now);
                                break;
                            }
                        }
                    }
                }
                else
                {
                    const int delta=pageNavigationInput(manualPressed,manualPage,manualTotalPages,manualPageActionSelection);
                    if(delta) changeManualPage(manualSection,manualPage+delta,delta,now);
                }
                // Manual analog panning remains available after automatic motion.
                C2D_Image image{};
                if(manualPanProgress(now)>=1.0f && getManualDiagram(image))
                {
                    updateManualPan(now); manualPanDuration=0;
                    circlePosition pad{},stick{}; hidCircleRead(&pad); hidCstickRead(&stick);
                    if(std::abs(static_cast<int>(pad.dx))>16 || std::abs(static_cast<int>(pad.dy))>16 ||
                       std::abs(static_cast<int>(stick.dx))>16 || std::abs(static_cast<int>(stick.dy))>16)
                        manualNavigationHintVisible=false;
                    if(std::abs(static_cast<int>(pad.dx))>16) manualPanX+=pad.dx*0.035f;
                    if(std::abs(static_cast<int>(pad.dy))>16) manualPanY-=pad.dy*0.035f;
                    if(std::abs(static_cast<int>(stick.dx))>16) manualPanX+=stick.dx*0.035f;
                    if(std::abs(static_cast<int>(stick.dy))>16) manualPanY-=stick.dy*0.035f;
                    manualPanX=std::max(0.0f,std::min(std::max(0.0f,image.subtex->width*MANUAL_DIAGRAM_SCALE-400),manualPanX));
                    manualPanY=std::max(0.0f,std::min(std::max(0.0f,image.subtex->height*MANUAL_DIAGRAM_SCALE-240),manualPanY));
                }
            }
            drawEditor(false,false); continue;
        }

        bool closedMenuWithB=false;

        if((held&KEY_L) && (pressed&KEY_X) && !mainMenuOpen && !startSlide.moving(now) && !formatMenuOpen && !manualOpen && !aboutOpen)
        {
            const bool opening=!searchReplaceOpen;
            setSearchMenu(opening);
            if(opening) searchCursor=cursorPosition;
            else clearSelection();
            searchMatchStart=std::string::npos;
            activeTouchKey=-1; nextRepeatTime=0; lastLPress=0;
        }
        if(searchReplaceOpen || searchSlide.moving(now))
        {
            if(!searchReplaceOpen || searchSlide.moving(osGetTime()) || searchResultSlide.moving(osGetTime())) { drawEditor(shift,alt); continue; }
            if(pressed&KEY_B)
            {
                activateKeyboardKey(325,shift,alt);
                suppressBUndoUntilRelease=true;
                drawEditor(shift,alt); continue;
            }
            if(pressed&(KEY_UP|KEY_DOWN|KEY_LEFT|KEY_RIGHT))
                moveSearchFocus(pressed);
            else if(pressed&KEY_A) activateKeyboardKey(searchActionForFocus(),shift,alt);
            else if(searchResultsOpen && (pressed&KEY_R)) { searchFocus=3; findNextSearchMatch(); }
            else if(searchResultsOpen && (pressed&KEY_ZR)) { searchFocus=4; replaceCurrentSearchMatch(); }
            else if(searchResultsOpen && (pressed&KEY_Y)) { searchFocus=5; replaceAllSearchMatches(); }
            else processTouch(shift,alt);
            drawEditor(shift,alt);
            continue;
        }

        if(saveNameConfirmationOpen)
        {
            if(saveNameJustOpened) saveNameJustOpened=false;
            else
            {
                if(pressed&KEY_LEFT) saveNameSelection=1;
                else if(pressed&KEY_RIGHT) saveNameSelection=0;
                else if(pressed&(KEY_UP|KEY_DOWN)) saveNameSelection=1-saveNameSelection;
                if(pressed&KEY_B)
                beginConfirmationClose(-1);
                else if(pressed&KEY_A) beginConfirmationClose(saveNameSelection);
                else if(pressed&KEY_TOUCH)
                {
                    touchPosition touch; hidTouchRead(&touch);
                    const int target=nativeNoticeTouchChoice(touch.px,touch.py);
                    if(target>=0) { saveNameSelection=target; beginConfirmationClose(target); }
                }
            }
            drawEditor(false,false);
            continue;
        }

        if(savePanelOpen || savePanelSlide.moving(now))
        {
            if(savePanelOpen && !savePanelSlide.moving(now))
            {
                if(pressed&KEY_B) cancelSavePanel();
                else if(pressed&KEY_A) activateSavePanel(savePanelFocus);
                else if(pressed&KEY_UP) savePanelFocus=savePanelFocus==4?(saveAsText?2:1):0;
                else if(pressed&KEY_DOWN)
                {
                    if(savePanelFocus==0) savePanelFocus=saveAsText?2:1;
                    else if(savePanelFocus==1 || savePanelFocus==2) savePanelFocus=4;
                }
                else if(pressed&KEY_LEFT) { if(savePanelFocus==2) savePanelFocus=1; }
                else if(pressed&KEY_RIGHT) { if(savePanelFocus==1) savePanelFocus=2; }
                else if(pressed&KEY_TOUCH)
                {
                    touchPosition t; hidTouchRead(&t);
                    if(t.py>=START_CLOSE_Y && t.py<240) cancelSavePanel();
                    else if(t.py>=SAVE_FIELD_Y && t.py<SAVE_FIELD_Y+SAVE_FIELD_H && t.px>=SAVE_FIELD_X && t.px<SAVE_FIELD_X+SAVE_FIELD_W) activateSavePanel(0);
                    else for(int action:{1,2,4})
                    {
                        const auto r=saveFormatRect(action);
                        if(t.px>=r.x && t.px<r.x+r.width && t.py>=r.y && t.py<r.y+r.height) { activateSavePanel(action); break; }
                    }
                }
            }
            drawEditor(false,false); continue;
        }

        if(pressed&KEY_START)
        {
            if(mainMenuOpen && !fileBrowserOpen && confirmationAction==0)
            {
                setStartMenu(false);


            }
            else if(!mainMenuOpen && !searchReplaceOpen)
            {
                // El menú de formato permanece abierto detrás del menú de inicio.
                setStartMenu(true);


            }
            activeTouchKey=-1;
            nextRepeatTime=0;
        }

        // B cierra las superficies de menú, incluso Inicio sin glosa.
        // Se consume aquí para impedir que el mismo pulso llegue a Deshacer.
        if(startSlide.moving(now))
        {
            activeTouchKey=-1; nextRepeatTime=0;
            drawEditor(shift,alt); continue;
        }
        if((pressed&KEY_B) && mainMenuOpen && confirmationAction==0 && !fileOpenConfirmationOpen)
        {
            if(fileBrowserOpen)
            {
                closeFileBrowser(); // La pantalla muestra «B: volver».
            }
            else
            {
                setStartMenu(false);

            }

            closedMenuWithB=true;
            suppressBUndoUntilRelease=true;
            activeTouchKey=-1;
            nextRepeatTime=0;
        }

        if((pressed&KEY_X) && !(held&KEY_L) && !searchReplaceOpen)
        {
            if(!hudVisible)
            {
                hudVisible=true;
                hudFadeOut=false;
                hudFadeActive=true;
                hudFadeStart=now;
            }
            else
            {
                hudFadeOut=!hudFadeOut;
                hudFadeActive=true;
                hudFadeStart=now;
            }
            persistEditorPreferences();
        }

        if((pressed&KEY_L) && !(held&(KEY_UP|KEY_DOWN|KEY_LEFT|KEY_RIGHT)) && !mainMenuOpen && !formatMenuOpen)
        {
            if(lastLPress && now-lastLPress<=CAPS_DOUBLE_PRESS_MS)
            {
                capsLock=!capsLock;
                virtualShift=false;
                lastTouchShiftPress=0;
                lastLPress=0;
            }
            else
            {
                lastLPress=now;
            }
        }

        if(mainMenuOpen)
        {
            if(fileBrowserOpen)
            {
                if(!fileOpenConfirmationOpen && (pressed&(KEY_LEFT|KEY_RIGHT)))
                {
                    if(fileBrowserAction<0) fileBrowserAction=0;
                    else if((pressed&KEY_LEFT) && fileBrowserAction%2==1) --fileBrowserAction;
                    else if((pressed&KEY_LEFT) && fileBrowserAction%2==0) fileBrowserAction=-1;
                    else if((pressed&KEY_RIGHT) && fileBrowserAction%2==0) ++fileBrowserAction;

                }
                if(!fileOpenConfirmationOpen && (pressed&(KEY_UP|KEY_DOWN)))
                {
                    if(fileBrowserAction>=0)
                    {
                        if(pressed&KEY_UP) fileBrowserAction=fileBrowserAction>=2?fileBrowserAction-2:-1;
                        else if(fileBrowserAction<2) fileBrowserAction+=2;
                    }
                    else selectBrowserEntry(fileBrowserSelection+((pressed&KEY_UP)?-1:1));
                     fileBrowserMessage="Selecciona un documento";
                    nextMenuNavigationRepeat=now+PHYSICAL_REPEAT_DELAY;
                }
                else if(!fileOpenConfirmationOpen && (held&(KEY_UP|KEY_DOWN)) && now>=nextMenuNavigationRepeat)
                {
                    if(fileBrowserAction<0) selectBrowserEntry(fileBrowserSelection+((held&KEY_UP)?-1:1));

                    nextMenuNavigationRepeat=now+PHYSICAL_REPEAT_INTERVAL;
                }
                if(fileOpenConfirmationOpen)
                {
                    if(pressed&KEY_LEFT) fileOpenConfirmationSelection=1;
                    else if(pressed&KEY_RIGHT) fileOpenConfirmationSelection=0;
                    else if(pressed&(KEY_UP|KEY_DOWN)) fileOpenConfirmationSelection=1-fileOpenConfirmationSelection;
                    if(pressed&KEY_B) beginConfirmationClose(-1);
                    else if(pressed&KEY_A) beginConfirmationClose(fileOpenConfirmationSelection);
                    else if(pressed&KEY_TOUCH)
                    {
                        touchPosition touch; hidTouchRead(&touch);
                        const int target=nativeNoticeTouchChoice(touch.px,touch.py);
                        if(target>=0)
                        {
                            fileOpenConfirmationSelection=target;
                            beginConfirmationClose(target);
                        }
                    }
                }
                else if((pressed&KEY_B) && !closedMenuWithB) closeFileBrowser();
                else if(pressed&KEY_A)
                {
                    if(fileBrowserAction<0) activateFileBrowserRow(fileBrowserSelection);
                    else beginBrowserAction(fileBrowserAction);
                }
            }
            else if(confirmationAction!=0)
            {
                if(confirmationAction==1 || confirmationAction==3 || confirmationAction==4)
                {
                    const bool threeChoices=confirmationAction==3 && documentModified;
                    if(threeChoices)
                    {
                        if(pressed&(KEY_LEFT|KEY_UP)) confirmationSelection=(confirmationSelection+1)%3;
                        else if(pressed&(KEY_RIGHT|KEY_DOWN)) confirmationSelection=(confirmationSelection+2)%3;
                    }
                    else
                    {
                        if(pressed&KEY_LEFT) confirmationSelection=1;
                        else if(pressed&KEY_RIGHT) confirmationSelection=0;
                        else if(pressed&(KEY_UP|KEY_DOWN)) confirmationSelection=1-confirmationSelection;
                    }
                    if(pressed&KEY_B) beginConfirmationClose(-1);
                    else if(pressed&KEY_A) beginConfirmationClose(confirmationAction==4 && confirmationSelection==1?-1:confirmationSelection);
                    else if(pressed&KEY_TOUCH)
                    {
                        touchPosition touch; hidTouchRead(&touch);
                        const int target=nativeNoticeTouchChoice(touch.px,touch.py,threeChoices);
                        if(target>=0)
                        {
                            confirmationSelection=target;
                            beginConfirmationClose(confirmationAction==4 && target==1?-1:target);
                        }
                    }
                    drawEditor(shift,alt); continue;
                }
            }
            else
            {
                constexpr u32 directions=KEY_UP|KEY_DOWN|KEY_LEFT|KEY_RIGHT;
                const auto moveStartFocus=[&](u32 keys)
                {
                    if(keys&KEY_UP) mainMenuSelection=(mainMenuSelection+6)%8;
                    else if(keys&KEY_DOWN) mainMenuSelection=(mainMenuSelection+2)%8;
                    else if(keys&(KEY_LEFT|KEY_RIGHT)) mainMenuSelection^=1;


                };
                if(pressed&directions)
                {
                    moveStartFocus(pressed);
                    nextMenuNavigationRepeat=now+PHYSICAL_REPEAT_DELAY;
                }
                else if((held&directions) && now>=nextMenuNavigationRepeat)
                {
                    moveStartFocus(held);
                    nextMenuNavigationRepeat=now+PHYSICAL_REPEAT_INTERVAL;
                }
                if(pressed&KEY_A)
                {
                    activateMainMenuAction(mainMenuSelection);
                }
            }
        }

        if(pendingConfirmationChoice!=-2)
        {
            drawEditor(shift,alt); continue;
        }

        // La apertura del manual ocurre en este mismo ciclo de entrada:
        // cortar aquí evita que A se interprete también como pegar.
        if(manualOpen || aboutOpen)
        {
            drawEditor(false,false);
            continue;
        }
        if(saveNameConfirmationOpen || noticeOpen)
        {
            saveNameJustOpened=false;
            drawEditor(false,false); continue;
        }
        // SELECT toggles a persistent selection mode. Release it before
        // navigating with shoulder modifiers (notably the Rosalina chord).
        if(selectTapEligible && !mainMenuOpen && !formatMenuOpen && (pressed&KEY_SELECT))
        {
            if(lastSelectPress && now-lastSelectPress<=SELECT_DOUBLE_PRESS_MS)
            {
                lastSelectPress=0;
                selectionAnchor=0; cursorPosition=document.size();
                selectionMode=false; hasSelection=!document.empty(); preferredVerticalColumn=-1;
                finishCursorMovement(); drawEditor(shift,alt); continue;
            }
            lastSelectPress=now;
            if(selectionMode || hasSelection)
                clearSelection();
            else
            {
                selectionMode=true;
                selectionAnchor=cursorPosition;
                hasSelection=false;
            }
        }

        const u32 dirs=KEY_UP|KEY_DOWN|KEY_LEFT|KEY_RIGHT;
        processCstickScroll(now,!mainMenuOpen && !formatMenuOpen);
        const u32 analogHeld=readAnalogDirections();
        const u32 analogPressed=analogHeld&~previousAnalogDirections;
        previousAnalogDirections=analogHeld;
        if(!mainMenuOpen && !formatDropdown && !dropdownSliding(now))
        {
            const u32 editorPressed=formatMenuOpen?analogPressed:((pressed&dirs)?pressed:analogPressed);
            const u32 editorHeld=formatMenuOpen?((held&~dirs)|analogHeld):((held&dirs)?held:(held|analogHeld));
            processPhysicalNavigation(editorPressed,editorHeld,shift,alt,now);
        }
        if(!mainMenuOpen && formatMenuOpen && !formatDropdown && !dropdownSliding(now))
        {
            if(!formatSlide.moving(now))
            {
                if(pressed&dirs) moveFormatFocus(pressed&dirs);
                else if(pressed&KEY_A) {  activateFormatMenu(formatFocus); }
                else if(pressed&KEY_B) { setFormatMenu(false); suppressBUndoUntilRelease=true; }
            }
            if(pressed&(dirs|KEY_A|KEY_B))
            {
                drawEditor(shift,alt); continue;
            }
        }
        if(!mainMenuOpen && formatMenuOpen && (formatDropdown || dropdownSliding(now)))
        {
            // Selectors own the D-pad, A and B. Never forward them to the editor.
            if(pressed&KEY_B)
            {
                if(formatDropdown) { if(formatDropdown==4) formatFocus=205; setDropdown(0); }
                suppressBUndoUntilRelease=true;

            }
            else if(formatDropdown && !dropdownSliding(now) && !formatSlide.moving(now))
            {
                const u32 dirs=KEY_UP|KEY_DOWN|KEY_LEFT|KEY_RIGHT;
                if(pressed&dirs)
                {
                    if(formatDropdown==4)
                    {
                        moveSizeSelectorFocus(formatFocus,pressed);
                    }
                    else if(formatDropdown==2)
                    {
                        const int step=(pressed&(KEY_UP|KEY_LEFT))?-1:1;
                        fontMenuSelection=std::max(static_cast<int>(FONT_LIBERATION),std::min(static_cast<int>(FONT_SPECIAL),fontMenuSelection+step));

                    }
                    else
                    {
                        int& focus=formatDropdown==1?listMenuSelection:styleMenuSelection;
                        const int count=formatDropdown==1?LIST_STYLE_COUNT:PARAGRAPH_STYLE_COUNT;
                        int next=focus;
                        if(pressed&KEY_UP) next-=2;
                        else if(pressed&KEY_DOWN) next+=2;
                        else if((pressed&KEY_LEFT) && focus%2==1) --next;
                        else if((pressed&KEY_RIGHT) && focus%2==0) ++next;
                        if(next>=0 && next<count) focus=next;

                    }
                }
                else if(pressed&KEY_A) { if(formatDropdown==4) activateFormatMenu(formatFocus); else confirmFormatDropdown(); }
            }
            if(!(pressed&(KEY_A|KEY_B))) processTouch(shift,alt);
            drawEditor(shift,alt);
            continue;
        }
        if(!mainMenuOpen && (pressed&KEY_Y))
        {
            if(copySelection())
            {

                if(shift || alt)
                {
                    pushUndo();
                    deleteSelection();

                    buildVisualLines();
                    updateScroll();
                    markModified();
                    showClipboardFeedback(ClipboardFeedback::Cut);
                }
                else showClipboardFeedback(ClipboardFeedback::Copy);
            }
        }

        if(!mainMenuOpen && !formatMenuOpen && (pressed&KEY_A))
        {
            if(viewportDetached) updateScroll();
            pasteClipboard(shift||alt);
        }

        if((pressed&KEY_B) && !closedMenuWithB && !suppressBUndoUntilRelease && !mainMenuOpen &&
           !searchReplaceOpen)
        {
            if(shift || alt)
                redoAction();
            else
                undoAction();

            nextUndoRepeat=now+PHYSICAL_REPEAT_DELAY;
        }
        else if((held&KEY_B) && !closedMenuWithB && !suppressBUndoUntilRelease && !mainMenuOpen && now>=nextUndoRepeat)
        {
            if(shift || alt)
                redoAction();
            else
                undoAction();

            nextUndoRepeat=now+PHYSICAL_REPEAT_INTERVAL;
        }

        if(!(held&KEY_B))
            nextUndoRepeat=0;

        const bool pageCombo=(pressed&KEY_R)&&(held&KEY_ZL);

        if(!mainMenuOpen && (pressed&KEY_R))
        {
            if(viewportDetached) updateScroll();
            if(pageCombo) insertPageBreak();
            else if(shift) insertParagraphBreak(false);
            else insertLineBreak();
            nextEnterRepeat=now+PHYSICAL_REPEAT_DELAY;
        }
        else if(!mainMenuOpen && (held&KEY_R) &&
                now>=nextEnterRepeat)
        {
            if(held&KEY_ZL) insertPageBreak();
            else if(shift) insertParagraphBreak(false);
            else insertLineBreak();
            nextEnterRepeat=now+PHYSICAL_REPEAT_INTERVAL;
        }
        if(!(held&KEY_R)) nextEnterRepeat=0;

        const bool erasePressed=(pressed&KEY_ZR)!=0;
        const bool eraseHeld=(held&KEY_ZR)!=0;
        const bool pageComboHeld=(held&KEY_R)&&(held&KEY_ZL);

        if(!mainMenuOpen && erasePressed && !pageCombo && !pageComboHeld)
        {
            if(viewportDetached) updateScroll();
            nextPhysicalRepeat=now+PHYSICAL_REPEAT_DELAY;

            if(alt)
                deleteLine();
            else if(shift)
                deleteWord();
            else
                backspace();
        }
        else if(!mainMenuOpen && eraseHeld && !pageCombo && !pageComboHeld && now>=nextPhysicalRepeat)
        {
            if(alt)
                deleteLine();
            else if(shift)
                deleteWord();
            else
                backspace();

            nextPhysicalRepeat=now+PHYSICAL_REPEAT_INTERVAL;
        }

        if(mainMenuOpen || formatMenuOpen)
        {
            if(pressed&KEY_B)
            {
                activeTouchKey=-1;
                nextRepeatTime=0;
            }
            if(confirmationAction==0)
                processTouch(shift,alt);
        }
        else
        {
            processTouch(shift,alt);
        }

        drawEditor(shift,alt);
    }

    if(editorExitRequested)
        finishNormalSession();
    else
        finishSystemSession();
}

void Editor_Fini()
{
    std::remove("sdmc:/3ds/Laura/LICENSE.RTF");
    releaseEditorResources();

    topScreen=bottomScreen=nullptr;

    document.clear();
    visualLines.clear();
    lineGeometry.clear();

    preferredVerticalColumn=-1;

    paragraphIndents.clear();
    paragraphListIds.clear();
    paragraphTextStyles.clear();
    paragraphAlignments.clear();
    paragraphLineSpacing.clear();
    characterStyles.clear();

    undoHistory.clear();
    redoHistory.clear();

    clipboard=ClipboardData{};

    pendingDeadKey.clear();

    navigationKey=0;
    nextNavigationRepeat=0;
    navigationModifier=0;
}
