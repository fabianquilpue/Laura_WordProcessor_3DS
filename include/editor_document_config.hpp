#pragma once
#include "text_style.hpp"
#include <cstddef>

inline constexpr int MAX_INDENT_LEVEL = 8;
inline constexpr float MIN_FONT_SIZE = 8.0f, MAX_FONT_SIZE = 48.0f;

inline constexpr std::size_t MAX_DOCUMENT_FILE_BYTES=8u*1024u*1024u;
inline constexpr std::size_t MAX_DECODED_DOCUMENT_BYTES=2u*1024u*1024u;
// Each hard break and format change can allocate additional layout or style records.
inline constexpr std::size_t MAX_DOCUMENT_BREAKS=65536;
inline constexpr std::size_t MAX_DOCUMENT_RUNS=131072;

inline constexpr const char* FONT_RTF_NAMES[]={"Arial","Liberation Sans","Liberation Mono","Lora","Special Elite"};

inline int validFamily(int f) { return f>=0 && f<FONT_COUNT?f:FONT_LIBERATION; }

// Los nombres ingleses son estables en RTF, con independencia del idioma de la interfaz.
struct ParagraphStylePreset
{
    const char* label;
    const char* rtfName;
    float size;
    bool bold,italic;
    int alignment,indent,next,outline;
};
inline constexpr ParagraphStylePreset PARAGRAPH_STYLES[]={
    {"Normal","Normal",12,false,false,0,0,0,-1},
    {"Título","Title",30,true,false,2,0,0,-1},
    {"Subtítulo","Subtitle",22,false,true,2,0,0,-1},
    {"Encabezado 1","Heading 1",26,true,false,0,0,0,0},
    {"Encabezado 2","Heading 2",18,true,false,0,0,0,1},
    {"Encabezado 3","Heading 3",15,true,false,0,0,0,2},
    {"Cita","Quote",11,false,true,0,1,6,-1},
    {"Nota","Note",9,false,false,0,0,7,-1}
};
inline constexpr int PARAGRAPH_STYLE_COUNT=sizeof(PARAGRAPH_STYLES)/sizeof(PARAGRAPH_STYLES[0]);
inline const ParagraphStylePreset& paragraphStylePreset(int id)
{
    return PARAGRAPH_STYLES[id>=0 && id<PARAGRAPH_STYLE_COUNT?id:0];
}

inline constexpr int LIST_ID_BASE=16;
inline constexpr int LIST_STYLE_COUNT=10;
inline int listStyleOf(int id) { return id>0?id%LIST_ID_BASE:0; }
