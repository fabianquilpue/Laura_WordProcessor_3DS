#include "editor_resources.hpp"

namespace editor_resources {
namespace {
C2D_SpriteSheet flags[2]{};
C2D_SpriteSheet diagrams[2]{};
C2D_SpriteSheet controls[2]{};
C2D_SpriteSheet guides[2][2]{}; // [English][left-handed]

bool firstImage(C2D_SpriteSheet sheet,C2D_Image& image)
{
    if(!sheet || !C2D_SpriteSheetCount(sheet)) return false;
    image=C2D_SpriteSheetGetImage(sheet,0);
    return image.tex && image.subtex && image.subtex->width>0 && image.subtex->height>0;
}

bool manualImage(const C2D_SpriteSheet (&sheets)[2],bool english,C2D_Image& image)
{
    return firstImage(sheets[english],image) || firstImage(sheets[!english],image);
}

void freeSheets(C2D_SpriteSheet (&sheets)[2])
{
    for(auto& sheet:sheets)
    {
        if(sheet) C2D_SpriteSheetFree(sheet);
        sheet=nullptr;
    }
}

void releaseTheme()
{
    freeSheets(diagrams);
    freeSheets(controls);
    for(auto& pair:guides) freeSheets(pair);
}

C2D_SpriteSheet loadManualSheet(const char* path)
{
    auto sheet=C2D_SpriteSheetLoad(path);
    C2D_Image image{};
    if(firstImage(sheet,image)) C3D_TexSetFilter(image.tex,GPU_LINEAR,GPU_LINEAR);
    return sheet;
}
}

void loadFlags()
{
    freeSheets(flags);
    flags[0]=C2D_SpriteSheetLoad("romfs:/flag_es.t3x");
    flags[1]=C2D_SpriteSheetLoad("romfs:/flag_en.t3x");
}

void loadTheme(bool dark)
{
    // Free the old theme first to avoid holding both sets in linear memory.
    releaseTheme();
    diagrams[0]=loadManualSheet(dark?"romfs:/diagrama_es_dark.t3x":"romfs:/diagrama_es.t3x");
    diagrams[1]=loadManualSheet(dark?"romfs:/diagrama_en_dark.t3x":"romfs:/diagrama_en.t3x");
    controls[0]=loadManualSheet(dark?"romfs:/manual_controls_es_dark.t3x":"romfs:/manual_controls_es.t3x");
    controls[1]=loadManualSheet(dark?"romfs:/manual_controls_en_dark.t3x":"romfs:/manual_controls_en.t3x");
    guides[0][0]=C2D_SpriteSheetLoad(dark?"romfs:/diestro_es_dark.t3x":"romfs:/diestro_es.t3x");
    guides[0][1]=C2D_SpriteSheetLoad(dark?"romfs:/zurdo_es_dark.t3x":"romfs:/zurdo_es.t3x");
    guides[1][0]=C2D_SpriteSheetLoad(dark?"romfs:/diestro_en_dark.t3x":"romfs:/diestro_en.t3x");
    guides[1][1]=C2D_SpriteSheetLoad(dark?"romfs:/zurdo_en_dark.t3x":"romfs:/zurdo_en.t3x");
}

void release()
{
    releaseTheme();
    freeSheets(flags);
}

bool flag(bool english,C2D_Image& image)
{
    return firstImage(flags[english],image);
}

bool manualDiagram(bool english,C2D_Image& image)
{
    return manualImage(diagrams,english,image);
}

bool manualControls(bool english,C2D_Image& image)
{
    return manualImage(controls,english,image);
}

bool handedness(bool english,bool left,C2D_Image& image)
{
    return firstImage(guides[english][left],image);
}
}
