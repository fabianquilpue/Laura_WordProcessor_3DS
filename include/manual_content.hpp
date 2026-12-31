#pragma once

#include <array>
#include <string>
#include <vector>

namespace manual
{
    enum class Ink { Text, Hint, Accent };
    struct Run { const char* text; Ink color; bool bold; bool italic; bool underline; };
    using Paragraph=std::vector<Run>;
    using Page=std::vector<Paragraph>;
    // All four localized diagrams share this 900 x 490 reference grid.
    struct DiagramRect { float x,y,w,h; };
    struct DiagramFocus { float panX,panY; int count; DiagramRect rects[2]; };
    constexpr DiagramRect rect(float x,float y,float w,float h)
    {
        return {x/900.f,y/490.f,w/900.f,h/490.f};
    }
    inline constexpr DiagramFocus
        overview{.50f,.48f,0,{}},
        keyboard{.50f,.98f,1,{rect(338,303,221,124)}},
        modifiers{0,0,1,{rect(231,26,98,31)}},
        thumbKeys{1,0,2,{rect(752,41,87,19),rect(735,115,122,20)}},
        navigation{0,1,2,{rect(249,277,60,56),rect(251,339,57,54)}},
        select{.87f,1,1,{rect(584,406,59,22)}},
        copyPaste{1,1,2,{rect(580,313,29,29),rect(626,313,29,29)}},
        undoSearch{1,1,2,{rect(603,291,29,29),rect(603,334,29,29)}},
        enter{1,0,1,{rect(615,26,49,31)}},
        erase{1,0,1,{rect(573,26,42,28)}},
        start{.87f,1,1,{rect(584,382,59,21)}},
        slider{1,.29f,1,{rect(646,155,22,46)}},
        stick{.94f,.75f,1,{rect(579,267,30,30)}},
        characters{.50f,.73f,1,{rect(336,276,97,24)}},
        paragraphTools{.50f,.73f,1,{rect(433,276,63,24)}},
        paragraph{.50f,.73f,1,{rect(495,277,33,23)}},
        format{.50f,.73f,1,{rect(527,277,34,23)}},
        capture{0,1,1,{rect(6,379,214,26)}};

    // Reordering or inserting pages never changes another page's highlight.
    struct IllustratedPage { const DiagramFocus* focus; Page text; };
    using Section=std::vector<IllustratedPage>;

    constexpr Run text(const char* s) { return {s,Ink::Text,false,false,false}; }
    constexpr Run bold(const char* s) { return {s,Ink::Text,true,false,false}; }
    constexpr Run accent(const char* s) { return {s,Ink::Accent,true,false,false}; }
    constexpr Run hint(const char* s) { return {s,Ink::Hint,true,false,false}; }
    constexpr Run italic(const char* s) { return {s,Ink::Text,false,true,false}; }
    constexpr Run underline(const char* s) { return {s,Ink::Text,false,false,true}; }

    inline const std::array<Section,4>& contents(bool inEnglish)
    {
        static const std::array<Section,4> spanish={{
            {
                {&overview,{
                    {text("En "), hint("Laura"), text(", escribes en la pantalla inferior y lees el documento en la superior. Sobre el teclado verás la palabra que estás escribiendo.")}
                }},
                {&start,{
                    {text("Pulsa "), bold("START"), text(" y abre "), bold("Ajustes"), text(" para cambiar el idioma o el tema. En "), bold("Preferencias del editor"), text(", elige la fuente y el tamaño para los documentos nuevos.")}
                }},
                {&keyboard,{
                    {text("En "), bold("Ajustes"), text(" también puedes elegir el "), bold("Modo stylus"), text(" para escribir con el lápiz o el "), bold("Modo pulgares"), text(" para usar teclas más grandes.")}
                }},
                {&thumbKeys,{
                    {text("En "), bold("Modo pulgares"), text(", "), bold("R"), text(" y "), bold("ZR"), text(" sustituyen a "), bold("ENT"), text(" y "), bold("DEL"), text(" para dejar más espacio al teclado.")},
                    {text("Si tu consola no tiene ZL ni ZR, usa el "), bold("Modo stylus"), text(".")}
                }},
                {&overview,{
                    {text("Cada documento admite hasta "), bold("2 MiB"), text(" de texto. Un archivo "), bold("RTF"), text(" puede ocupar hasta "), bold("8 MiB"), text(" con el formato incluido.")},
                    {text("Abrir un texto largo o cambiar el tamaño de la letra en todo el documento puede tardar unos instantes.")}
                }},
                {&overview,{
                    {text("Las ilustraciones muestran los controles para diestros. Si escribes con la izquierda, activa el "), bold("Modo zurdo"), text(" en "), bold("Ajustes"), text(".")},
                    {text("En "), bold("Modo stylus"), text(", el teclado se alinea a la izquierda. "), bold("L"), text(" y "), bold("R"), text(" intercambian sus funciones, al igual que "), bold("ZL"), text(" y "), bold("ZR"), text(".")}
                }}
            },
            {
                {&start,{
                    {text("Pulsa "), bold("START"), text(" o toca el botón de tres líneas para abrir el "), bold("Menú de inicio"), text(".")},
                    {text("En "), bold("Modo pulgares"), text(", el botón está a la derecha de la vista previa de la palabra.")}
                }},
                {&modifiers,{
                    {text("Al escribir, mantén pulsado "), accent("L"), text(" para usar "), bold("SHIFT"), text(" o "), accent("ZL"), text(" para usar "), bold("ALT GR"), text(". Así podrás escribir mayúsculas, acentos y símbolos.")},
                    {text("Para bloquear las mayúsculas, pulsa "), accent("L"), text(" dos veces seguidas.")}
                }},
                {&navigation,{
                    {text("Mueve el cursor con la "), bold("cruceta"), text(" o el "), bold("botón deslizante"), text(".")},
                    {text("Mantén pulsado "), accent("L"), text(" y muévete a izquierda o derecha para avanzar por palabras, o arriba o abajo para cambiar de párrafo.")}
                }},
                {&navigation,{
                    {text("Con "), accent("ZL"), text(" pulsado, muévete a la izquierda o a la derecha para ir al inicio o al final de la línea. Sube o baja para recorrer el texto pantalla a pantalla.")}
                }},
                {&select,{
                    {text("Pulsa "), bold("SELECT"), text(" y mueve el cursor para seleccionar texto. Pulsa "), bold("SELECT"), text(" de nuevo para cancelar la selección.")},
                    {text("Dos pulsaciones seguidas seleccionan todo el documento.")}
                }},
                {&copyPaste,{
                    {text("Con el texto seleccionado, pulsa "), bold("Y"), text(" para copiarlo o "), accent("L"), bold("+Y"), text(" para cortarlo.")},
                    {text("Coloca el cursor donde quieras pegarlo y pulsa "), bold("A"), text(". Usa "), accent("L"), bold("+A"), text(" para pegarlo sin formato.")}
                }},
                {&undoSearch,{
                    {text("Pulsa "), bold("B"), text(" para deshacer el último cambio o "), accent("L"), bold("+B"), text(" para rehacerlo.")},
                    {text("Pulsa "), bold("X"), text(" para ocultar o mostrar las barras de información. Con "), accent("L"), bold("+X"), text(" abres "), bold("Buscar y reemplazar"), text(".")}
                }},
                {&enter,{
                    {text("Pulsa "), bold("R"), text(" para pasar a la línea siguiente. En "), bold("RTF"), text(", usa "), accent("L"), bold("+R"), text(" para empezar otro párrafo o "), accent("ZL"), bold("+R"), text(" para insertar un salto de página.")}
                }},
                {&erase,{
                    {text("Pulsa "), bold("ZR"), text(" para borrar el carácter anterior al cursor.")},
                    {text("Usa "), accent("L"), bold("+ZR"), text(" para borrar la palabra anterior o "), accent("ZL"), bold("+ZR"), text(" para borrar hasta el inicio de la línea.")}
                }},
                {&stick,{
                    {text("Si tu consola tiene "), bold("C Stick"), text(", muévelo hacia arriba o hacia abajo para releer un pasaje sin mover el cursor.")}
                }},
                {&slider,{
                    {text("El "), bold("regulador 3D"), text(" ajusta el tamaño de la letra. En "), bold("RTF"), text(", cambia el texto seleccionado o, si no hay selección, lo que escribas a continuación.")},
                    {text("En "), bold("TXT"), text(", solo cambia el tamaño de lectura.")}
                }}
            },
            {
                {&overview,{
                    {text("Elige "), bold("RTF"), text(" si quieres conservar el aspecto del documento al guardarlo. El formato "), bold("TXT"), text(" guarda solo el texto y los saltos de línea.")}
                }},
                {&characters,{
                    {text("En "), bold("RTF"), text(", selecciona una palabra o un fragmento y toca "), bold("N"), text(" para aplicar "), bold("negrita"), text(", "), bold("K"), text(" para "), italic("cursiva"), text(" o "), bold("S"), text(" para "), underline("subrayado"), text(".")}
                }},
                {&paragraphTools,{
                    {text("Para ajustar la "), bold("alineación"), text(" y el "), bold("interlineado"), text(", coloca el cursor en un párrafo y usa los dos controles siguientes. También puedes seleccionar varios párrafos.")}
                }},
                {&format,{
                    {text("Toca "), bold("Aa"), text(" para elegir la fuente y el tamaño o crear listas. En "), bold("RTF"), text(" también puedes aplicar estilos y elegir los colores del texto y del fondo.")},
                    {text("En "), bold("TXT"), text(", la fuente y el tamaño solo afectan a la lectura.")}
                }},
                {&paragraph,{
                    {text("Toca "), bold("¶"), text(" para mostrar u ocultar las marcas de formato. Así distinguirás las tabulaciones y los saltos.")},
                    {text("En "), bold("RTF"), text(", toca "), bold("ENT"), text(" para cambiar de línea. Usa "), bold("SHIFT + ENT"), text(" para empezar otro párrafo o "), bold("ALT GR + ENT"), text(" para insertar un salto de página.")}
                }}
            },
            {
                {&start,{
                    {text("Pulsa "), bold("START"), text(" y elige "), bold("Guardar"), text(". La primera vez, elige el formato y escribe un nombre. Después, "), bold("Guardar"), text(" actualizará ese archivo.")}
                }},
                {&start,{
                    {text("Para conservar el original, elige "), bold("Guardar como"), text(". Puedes darle otro nombre a la copia o cambiar de formato.")},
                    {text("Recuerda que solo "), bold("RTF"), text(" conserva el formato del texto.")}
                }},
                {&start,{
                    {text("Para retomar tu trabajo, elige "), bold("Abrir"), text(" en el "), bold("Menú de inicio"), text(". Allí puedes abrir, duplicar, renombrar o eliminar los documentos de "), bold("3ds/Laura"), text(".")}
                }},
                {&overview,{
                    {text("Al reabrir un documento, "), hint("Laura"), text(" recuerda dónde dejaste el cursor y qué parte del texto veías.")},
                    {text("Cada 30 segundos, "), hint("Laura"), text(" guarda una copia si hay cambios. Tras un cierre inesperado, podrás recuperarla al volver a abrir el programa.")}
                }},
                {&capture,{
                    {text("También puedes guardar una imagen de la pantalla superior con "), accent("L"), bold("+START"), text(". Encontrarás la captura en formato "), bold("JPG"), text(" en "), bold("3ds/Laura/Capturas"), text(" y en el álbum de la cámara de Nintendo 3DS.")}
                }}
            }
        }};
        static const std::array<Section,4> english={{
            {
                {&overview,{
                    {text("In "), hint("Laura"), text(", type on the lower screen and follow your document on the upper screen. The word you’re typing appears above the keyboard.")}
                }},
                {&start,{
                    {text("Press "), bold("START"), text(" and open "), bold("Settings"), text(" to change the language or theme. In "), bold("Editor Preferences"), text(", choose the font and size for new documents.")}
                }},
                {&keyboard,{
                    {text("In "), bold("Settings"), text(", choose "), bold("Stylus mode"), text(" to write with the stylus or "), bold("Thumb mode"), text(" for larger keys.")}
                }},
                {&thumbKeys,{
                    {text("In "), bold("Thumb mode"), text(", "), bold("R"), text(" and "), bold("ZR"), text(" replace "), bold("ENT"), text(" and "), bold("DEL"), text(" to make room for larger keys.")},
                    {text("If your system lacks ZL and ZR, use "), bold("Stylus mode"), text(".")}
                }},
                {&overview,{
                    {text("Each document holds up to "), bold("2 MiB"), text(" of text. An "), bold("RTF"), text(" file can take up to "), bold("8 MiB"), text(" including formatting.")},
                    {text("Opening a long document or resizing all its text may take a moment.")}
                }},
                {&overview,{
                    {text("The diagrams show the right-handed controls. If you write with your left hand, enable "), bold("Left-handed mode"), text(" in "), bold("Settings"), text(".")},
                    {text("In "), bold("Stylus mode"), text(", the keyboard moves to the left. "), bold("L"), text(" and "), bold("R"), text(" switch roles, as do "), bold("ZL"), text(" and "), bold("ZR"), text(".")}
                }}
            },
            {
                {&start,{
                    {text("Press "), bold("START"), text(" or tap the three-line button to open the "), bold("Start Menu"), text(".")},
                    {text("In "), bold("Thumb mode"), text(", the button sits to the right of the word preview.")}
                }},
                {&modifiers,{
                    {text("As you type, hold "), accent("L"), text(" for "), bold("SHIFT"), text(" or "), accent("ZL"), text(" for "), bold("ALT GR"), text(" to enter capital letters, accents and symbols.")},
                    {text("Press "), accent("L"), text(" twice in quick succession to turn on Caps Lock.")}
                }},
                {&navigation,{
                    {text("Move the cursor with the "), bold("D-Pad"), text(" or "), bold("Circle Pad"), text(".")},
                    {text("Hold "), accent("L"), text(" and move left or right to jump by word, or up or down to move between paragraphs.")}
                }},
                {&navigation,{
                    {text("Hold "), accent("ZL"), text(" and move left or right to reach the start or end of the line. Move up or down to scroll one screen at a time.")}
                }},
                {&select,{
                    {text("Press "), bold("SELECT"), text(" and move the cursor to select text. Press "), bold("SELECT"), text(" again to clear the selection.")},
                    {text("Press it twice quickly to select the whole document.")}
                }},
                {&copyPaste,{
                    {text("With text selected, press "), bold("Y"), text(" to copy it or "), accent("L"), bold("+Y"), text(" to cut it.")},
                    {text("Move the cursor to the new location and press "), bold("A"), text(" to paste. Use "), accent("L"), bold("+A"), text(" to paste without formatting.")}
                }},
                {&undoSearch,{
                    {text("Press "), bold("B"), text(" to undo the last change or "), accent("L"), bold("+B"), text(" to redo it.")},
                    {text("Press "), bold("X"), text(" to hide or show the information bars. Use "), accent("L"), bold("+X"), text(" to open "), bold("Find and Replace"), text(".")}
                }},
                {&enter,{
                    {text("Press "), bold("R"), text(" to start a new line. In "), bold("RTF"), text(", use "), accent("L"), bold("+R"), text(" to start a new paragraph or "), accent("ZL"), bold("+R"), text(" to insert a page break.")}
                }},
                {&erase,{
                    {text("Press "), bold("ZR"), text(" to delete the character before the cursor.")},
                    {text("Use "), accent("L"), bold("+ZR"), text(" to delete the previous word or "), accent("ZL"), bold("+ZR"), text(" to delete back to the start of the line.")}
                }},
                {&stick,{
                    {text("If your system has a "), bold("C Stick"), text(", move it up or down to reread a passage without moving the cursor.")}
                }},
                {&slider,{
                    {text("Use the "), bold("3D slider"), text(" to adjust the font size. In "), bold("RTF"), text(", it resizes the selected text or, if nothing is selected, the text you type next.")},
                    {text("In "), bold("TXT"), text(", it only changes the size you see on screen.")}
                }}
            },
            {
                {&overview,{
                    {text("Choose "), bold("RTF"), text(" to keep the appearance of your document when you save it. "), bold("TXT"), text(" saves plain text and line breaks.")}
                }},
                {&characters,{
                    {text("In "), bold("RTF"), text(", select a word or passage and tap "), bold("B"), text(" for "), bold("bold"), text(", "), bold("I"), text(" for "), italic("italics"), text(" or "), bold("U"), text(" for "), underline("underline"), text(".")}
                }},
                {&paragraphTools,{
                    {text("To adjust "), bold("alignment"), text(" and "), bold("line spacing"), text(", place the cursor in a paragraph and use the next two controls. You can also select several paragraphs.")}
                }},
                {&format,{
                    {text("Tap "), bold("Aa"), text(" to choose a font and size or create lists. In "), bold("RTF"), text(", you can also apply styles and choose text and background colors.")},
                    {text("In "), bold("TXT"), text(", the font and size only affect how the text appears on screen.")}
                }},
                {&paragraph,{
                    {text("Tap "), bold("¶"), text(" to show or hide formatting marks for tabs and breaks.")},
                    {text("In "), bold("RTF"), text(", tap "), bold("ENT"), text(" for a new line. Use "), bold("SHIFT + ENT"), text(" for a new paragraph or "), bold("ALT GR + ENT"), text(" for a page break.")}
                }}
            },
            {
                {&start,{
                    {text("Press "), bold("START"), text(" and choose "), bold("Save"), text(". The first time, choose a format and enter a name. After that, "), bold("Save"), text(" updates the same file.")}
                }},
                {&start,{
                    {text("To keep the original, choose "), bold("Save As"), text(". Give the copy a new name or change its format.")},
                    {text("Only "), bold("RTF"), text(" keeps the text formatting.")}
                }},
                {&start,{
                    {text("To resume your work, choose "), bold("Open"), text(" from the "), bold("Start Menu"), text(". There you can open, duplicate, rename or delete documents in "), bold("3ds/Laura"), text(".")}
                }},
                {&overview,{
                    {text("When you reopen a document, "), hint("Laura"), text(" remembers the cursor position and your place on the page.")},
                    {text("Every 30 seconds, "), hint("Laura"), text(" saves a recovery copy if there are changes. After an unexpected shutdown, you can restore it on startup.")}
                }},
                {&capture,{
                    {text("You can also save an image of the upper screen with "), accent("L"), bold("+START"), text(". You’ll find the "), bold("JPG"), text(" in "), bold("3ds/Laura/Capturas"), text(" and in the Nintendo 3DS Camera album.")}
                }}
            }
        }};
        return inEnglish?english:spanish;
    }

    // Lay out whole words, even across color/style boundaries, before drawing.
    // Only a page that would overflow is reduced slightly in size.
    struct Piece { std::string text; Run style; float x,y; };
    template<class Measure>
    float layout(const Page& paragraphs,float scale,std::vector<Piece>& pieces,Measure measure)
    {
        pieces.clear();
        constexpr float left=9,right=311,top=35;
        const float lineHeight=scale*32.0f;
        float x=left,y=top;
        for(std::size_t p=0;p<paragraphs.size();++p)
        {
            if(p) { x=left; y+=lineHeight*1.55f; }
            struct Fragment { std::string text; Run style; };
            std::vector<Fragment> word;
            float wordWidth=0;
            bool pendingSpace=false;
            auto flushWord=[&]()
            {
                if(word.empty()) return;
                float gap=pendingSpace && x>left?measure(" ",scale):0;
                if(x>left && x+gap+wordWidth>right) { x=left; y+=lineHeight; gap=0; }
                x+=gap;
                for(const auto& f:word)
                {
                    pieces.push_back({f.text,f.style,x,y});
                    x+=measure(f.text,scale);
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
                    wordWidth+=measure(fragment,scale);
                    word.push_back({fragment,run}); pos=end;
                }
            }
            flushWord();
        }
        return y+30.0f*scale;
    }
}
