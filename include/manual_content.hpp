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
        shoulders{.50f,0,2,{rect(231,26,98,31),rect(571,26,94,31)}},
        navigation{0,1,2,{rect(249,277,60,56),rect(251,339,57,54)}},
        select{.87f,1,1,{rect(584,406,59,22)}},
        copyPaste{1,1,2,{rect(580,313,29,29),rect(626,313,29,29)}},
        undoSearch{1,1,2,{rect(603,291,29,29),rect(603,334,29,29)}},
        enter{1,0,1,{rect(615,26,49,31)}},
        erase{1,0,1,{rect(573,26,42,28)}},
        start{.87f,1,1,{rect(584,382,59,21)}},
        slider{1,.29f,1,{rect(646,155,22,46)}},
        stick{.94f,.75f,1,{rect(579,267,30,30)}},
        toolbar{.50f,.73f,1,{rect(330,274,239,28)}},
        paragraph{.50f,.73f,1,{rect(495,277,33,23)}},
        enterKey{.58f,.95f,1,{rect(519,345,25,32)}},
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
                    {hint("Laura"), text(" es un procesador de textos para Nintendo 3DS. Reúne las herramientas esenciales para escribir, editar y dar formato a tus documentos.")}
                }},
                {&keyboard,{
                    {text("Escribe con el teclado de la pantalla inferior y sigue el texto en la superior. La franja sobre el teclado muestra la palabra que estás escribiendo.")}
                }},
                {&keyboard,{
                    {text("En "), bold("Ajustes"), text(", elige "), bold("Modo stylus"), text(" para escribir con el lápiz o "), bold("Modo pulgares"), text(" para usar teclas más grandes.")}
                }},
                {&shoulders,{
                    {text("En "), bold("Modo pulgares"), text(", "), bold("R"), text(" y "), bold("ZR"), text(" sustituyen a "), bold("ENT"), text(" y "), bold("DEL"), text(". En modo zurdo, usa "), bold("L"), text(" y "), bold("ZL"), text(" en su lugar.")},
                    {text("Si tu consola no tiene ZL ni ZR, elige "), bold("Modo stylus"), text(" para conservar ambas teclas en pantalla.")}
                }},
                {&start,{
                    {text("Pulsa "), bold("START"), text(" y abre "), bold("Ajustes"), text(" para activar el modo oscuro o el modo zurdo. En "), bold("Preferencias del editor"), text(" puedes elegir la fuente y el tamaño de los documentos nuevos.")}
                }},
                {&overview,{
                    {text("Cada documento admite hasta "), bold("2 MiB"), text(" de texto. Un archivo "), bold("RTF"), text(" puede ocupar hasta "), bold("8 MiB"), text(" con el formato incluido.")},
                    {text("Abrir un texto extenso o cambiar su tamaño de letra puede tardar unos instantes.")}
                }}
            },
            {
                {&modifiers,{
                    {text("Mantén pulsado "), accent("L"), text(" para usar "), bold("SHIFT"), text(" o "), accent("ZL"), text(" para usar "), bold("ALT GR"), text(". Así puedes escribir mayúsculas, acentos y símbolos.")},
                    {text("Pulsa "), accent("L"), text(" dos veces seguidas para activar el bloqueo de mayúsculas.")}
                }},
                {&shoulders,{
                    {text("El diagrama muestra los controles del modo diestro. En "), bold("Modo zurdo"), text(", "), bold("L"), text(" y "), bold("R"), text(" intercambian sus funciones, al igual que "), bold("ZL"), text(" y "), bold("ZR"), text(".")}
                }},
                {&navigation,{
                    {text("Mueve el cursor con la "), bold("cruceta"), text(" o el "), bold("botón deslizante"), text(".")},
                    {text("Mantén pulsado "), accent("L"), text(". Muévete a la izquierda o a la derecha para recorrer el texto por palabras, o hacia arriba o abajo para cambiar de párrafo.")}
                }},
                {&navigation,{
                    {text("Mantén pulsado "), accent("ZL"), text(" y muévete a la izquierda o a la derecha para ir al inicio o al final de la línea.")},
                    {text("Con "), accent("ZL"), text(" pulsado, sube o baja para recorrer el documento pantalla a pantalla.")}
                }},
                {&select,{
                    {text("Pulsa "), bold("SELECT"), text(" y mueve el cursor para seleccionar texto. Vuelve a pulsar "), bold("SELECT"), text(" para cancelar la selección.")},
                    {text("Para seleccionar todo el documento, pulsa "), bold("SELECT"), text(" dos veces seguidas.")}
                }},
                {&copyPaste,{
                    {text("Selecciona un fragmento y pulsa "), bold("Y"), text(" para copiarlo o "), accent("L"), bold("+Y"), text(" para cortarlo.")},
                    {text("Lleva el cursor al lugar de destino. Pulsa "), bold("A"), text(" para pegar el texto o "), accent("L"), bold("+A"), text(" para pegarlo sin formato.")}
                }},
                {&undoSearch,{
                    {text("Pulsa "), bold("B"), text(" para deshacer el último cambio o "), accent("L"), bold("+B"), text(" para rehacerlo.")},
                    {text("Pulsa "), bold("X"), text(" para ocultar o mostrar las barras de información. Con "), accent("L"), bold("+X"), text(" abres "), bold("Buscar y reemplazar"), text(".")}
                }},
                {&enter,{
                    {text("Pulsa "), bold("R"), text(" para pasar a la línea siguiente. En un documento "), bold("RTF"), text(", pulsa "), accent("L"), bold("+R"), text(" para empezar otro párrafo o "), accent("ZL"), bold("+R"), text(" para insertar un salto de página.")}
                }},
                {&erase,{
                    {text("Pulsa "), bold("ZR"), text(" para borrar el carácter anterior al cursor.")},
                    {text("Con "), accent("L"), bold("+ZR"), text(" borras la palabra anterior. Con "), accent("ZL"), bold("+ZR"), text(" borras desde el cursor hasta el inicio de la línea.")}
                }},
                {&start,{
                    {text("Pulsa "), bold("START"), text(" para abrir el menú de inicio. También puedes tocar el botón de tres líneas de la pantalla inferior.")},
                    {text("En "), bold("Modo pulgares"), text(", lo encontrarás a la derecha del recuadro de previsualización.")}
                }},
                {&slider,{
                    {text("Mueve el "), bold("regulador 3D"), text(" para cambiar el tamaño de la letra. En "), bold("RTF"), text(", el cambio se aplica al texto seleccionado. Si no hay selección, se aplica a lo que escribas a continuación.")}
                }},
                {&slider,{
                    {text("En "), bold("TXT"), text(", el regulador 3D cambia el tamaño de lectura. El archivo conserva el mismo contenido.")},
                    {text("En textos largos, detén el regulador en el tamaño deseado y espera un instante.")}
                }},
                {&stick,{
                    {text("Si tu consola tiene "), bold("C Stick"), text(", muévelo hacia arriba o hacia abajo para recorrer el documento sin cambiar la posición del cursor.")}
                }}
            },
            {
                {&toolbar,{
                    {text("En "), bold("RTF"), text(", selecciona un fragmento de texto y usa la barra de formato para aplicar "), bold("negrita"), text(", "), italic("cursiva"), text(" o "), underline("subrayado"), text(".")},
                    {text("También puedes ajustar la alineación y el interlineado del párrafo.")}
                }},
                {&paragraph,{
                    {text("Toca "), bold("¶"), text(" para ver las marcas de formato. Te ayudarán a distinguir los saltos de línea, los saltos de párrafo y las tabulaciones.")},
                    {text("Toca "), bold("¶"), text(" de nuevo para ocultarlas.")}
                }},
                {&enterKey,{
                    {text("En "), bold("RTF"), text(", pulsa "), accent("L"), text(" y toca "), bold("ENT"), text(" para empezar otro párrafo. Así podrás darle una alineación y un interlineado propios.")},
                    {text("También puedes pulsar "), accent("L"), bold("+R"), text(".")}
                }},
                {&format,{
                    {text("Toca "), bold("Aa"), text(" para abrir el menú de formato. En "), bold("RTF"), text(" puedes elegir la fuente, el tamaño y el estilo, crear listas y cambiar el color del texto y del fondo.")}
                }},
                {&format,{
                    {text("En "), bold("TXT"), text(", usa "), bold("Aa"), text(" para elegir la fuente y el tamaño de lectura o para crear listas de texto plano.")},
                    {text("Si quieres conservar el formato al guardar, elige "), bold("RTF"), text(".")}
                }}
            },
            {
                {&start,{
                    {text("Pulsa "), bold("START"), text(" y elige "), bold("Guardar"), text(". Si el documento es nuevo, elige el formato y escribe un nombre.")},
                    {text("Usa "), bold("Guardar como"), text(" para crear una copia con otro nombre o en otro formato.")}
                }},
                {&start,{
                    {text("En el menú de inicio, elige "), bold("Abrir"), text(" para ver los documentos de la carpeta "), bold("3ds/Laura"), text(". Desde allí puedes abrirlos, duplicarlos, cambiarles el nombre o eliminarlos.")}
                }},
                {&overview,{
                    {text("Cuando vuelves a abrir un documento, "), hint("Laura"), text(" recuerda dónde dejaste el cursor y qué parte del texto estabas viendo.")}
                }},
                {&overview,{
                    {text("Cada 30 segundos, "), hint("Laura"), text(" guarda una copia de recuperación si hay cambios pendientes. Si el programa se cierra de forma inesperada, podrás recuperarla al volver a abrirlo.")},
                    {text("Recuerda guardar antes de salir.")}
                }},
                {&capture,{
                    {text("Pulsa "), accent("L"), bold("+START"), text(" para capturar la pantalla superior.")},
                    {text("La imagen se guarda en formato "), bold("JPG"), text(" en "), bold("3ds/Laura/Capturas"), text(" y en el álbum de la cámara de Nintendo 3DS.")}
                }}
            }
        }};
        static const std::array<Section,4> english={{
            {
                {&overview,{
                    {hint("Laura"), text(" is a word processor for Nintendo 3DS. It gives you the tools you need to write, edit and format your documents.")}
                }},
                {&keyboard,{
                    {text("Type on the lower screen and follow your text on the upper screen. The box above the keyboard shows the word you’re typing.")}
                }},
                {&keyboard,{
                    {text("In "), bold("Settings"), text(", choose "), bold("Stylus mode"), text(" to type with the stylus or "), bold("Thumb mode"), text(" for larger keys.")}
                }},
                {&shoulders,{
                    {text("In "), bold("Thumb mode"), text(", "), bold("R"), text(" and "), bold("ZR"), text(" replace "), bold("ENT"), text(" and "), bold("DEL"), text(". In left-handed mode, use "), bold("L"), text(" and "), bold("ZL"), text(" instead.")},
                    {text("If your system has no ZL or ZR buttons, choose "), bold("Stylus mode"), text(" to keep both keys on screen.")}
                }},
                {&start,{
                    {text("Press "), bold("START"), text(" and open "), bold("Settings"), text(" to turn on dark mode or left-handed mode. In "), bold("Editor Preferences"), text(", choose the font and size for new documents.")}
                }},
                {&overview,{
                    {text("Each document can contain up to "), bold("2 MiB"), text(" of text. An "), bold("RTF"), text(" file can be up to "), bold("8 MiB"), text(" including formatting.")},
                    {text("Opening a long document or changing the font size throughout may take a moment.")}
                }}
            },
            {
                {&modifiers,{
                    {text("Hold "), accent("L"), text(" for "), bold("SHIFT"), text(" or "), accent("ZL"), text(" for "), bold("ALT GR"), text(" to type capital letters, accents and symbols.")},
                    {text("Press "), accent("L"), text(" twice in quick succession to turn on Caps Lock.")}
                }},
                {&shoulders,{
                    {text("The diagram shows the right-handed controls. In "), bold("Left-handed mode"), text(", "), bold("L"), text(" and "), bold("R"), text(" switch roles, as do "), bold("ZL"), text(" and "), bold("ZR"), text(".")}
                }},
                {&navigation,{
                    {text("Move the cursor with the "), bold("D-Pad"), text(" or "), bold("Circle Pad"), text(".")},
                    {text("Hold "), accent("L"), text(" and move left or right to jump by word, or up or down to move between paragraphs.")}
                }},
                {&navigation,{
                    {text("Hold "), accent("ZL"), text(" and move left or right to go to the start or end of the line.")},
                    {text("Hold "), accent("ZL"), text(" and move up or down to go back or forward one screen.")}
                }},
                {&select,{
                    {text("Press "), bold("SELECT"), text(" and move the cursor to select text. Press "), bold("SELECT"), text(" again to clear the selection.")},
                    {text("Press "), bold("SELECT"), text(" twice in quick succession to select the entire document.")}
                }},
                {&copyPaste,{
                    {text("Select text and press "), bold("Y"), text(" to copy it or "), accent("L"), bold("+Y"), text(" to cut it.")},
                    {text("Move the cursor to the new location. Press "), bold("A"), text(" to paste or "), accent("L"), bold("+A"), text(" to paste without formatting.")}
                }},
                {&undoSearch,{
                    {text("Press "), bold("B"), text(" to undo the last change or "), accent("L"), bold("+B"), text(" to redo it.")},
                    {text("Press "), bold("X"), text(" to hide or show the information bars. Press "), accent("L"), bold("+X"), text(" to open "), bold("Find and Replace"), text(".")}
                }},
                {&enter,{
                    {text("Press "), bold("R"), text(" to start a new line. In an "), bold("RTF"), text(" document, press "), accent("L"), bold("+R"), text(" to start a new paragraph or "), accent("ZL"), bold("+R"), text(" to insert a page break.")}
                }},
                {&erase,{
                    {text("Press "), bold("ZR"), text(" to delete the character before the cursor.")},
                    {text("Press "), accent("L"), bold("+ZR"), text(" to delete the previous word or "), accent("ZL"), bold("+ZR"), text(" to delete back to the start of the line.")}
                }},
                {&start,{
                    {text("Press "), bold("START"), text(" to open the Start Menu. You can also tap the button with three lines on the lower screen.")},
                    {text("In "), bold("Thumb mode"), text(", it’s to the right of the word preview.")}
                }},
                {&slider,{
                    {text("Move the "), bold("3D slider"), text(" to change the font size. In "), bold("RTF"), text(" documents, this resizes the selected text. If nothing is selected, it sets the size for what you type next.")}
                }},
                {&slider,{
                    {text("In "), bold("TXT"), text(" documents, the 3D slider changes the reading size. The file contents stay the same.")},
                    {text("In long documents, pause at the size you want and allow a moment for the text to adjust.")}
                }},
                {&stick,{
                    {text("If your system has a "), bold("C Stick"), text(", move it up or down to scroll through the document without moving the cursor.")}
                }}
            },
            {
                {&toolbar,{
                    {text("In "), bold("RTF"), text(" documents, select text and use the format bar to apply "), bold("bold"), text(", "), italic("italics"), text(" or "), underline("underline"), text(".")},
                    {text("You can also adjust paragraph alignment and line spacing.")}
                }},
                {&paragraph,{
                    {text("Tap "), bold("¶"), text(" to show formatting marks. They help you tell line breaks, paragraph breaks and tabs apart.")},
                    {text("Tap "), bold("¶"), text(" again to hide them.")}
                }},
                {&enterKey,{
                    {text("In "), bold("RTF"), text(" documents, hold "), accent("L"), text(" and tap "), bold("ENT"), text(" to start a new paragraph with its own alignment and line spacing.")},
                    {text("You can also press "), accent("L"), bold("+R"), text(".")}
                }},
                {&format,{
                    {text("Tap "), bold("Aa"), text(" to open the Format menu. In "), bold("RTF"), text(" documents, you can choose a font, size and style, create lists and change the text and background colors.")}
                }},
                {&format,{
                    {text("In "), bold("TXT"), text(" documents, tap "), bold("Aa"), text(" to choose a reading font and size or create plain text lists.")},
                    {text("Choose "), bold("RTF"), text(" when saving to keep rich text formatting.")}
                }}
            },
            {
                {&start,{
                    {text("Press "), bold("START"), text(" and choose "), bold("Save"), text(". For a new document, choose a format and enter a name.")},
                    {text("Use "), bold("Save As"), text(" to make a copy with a different name or in a different format.")}
                }},
                {&start,{
                    {text("Choose "), bold("Open"), text(" in the Start Menu to see the documents in "), bold("3ds/Laura"), text(". From there you can open, duplicate, rename or delete them.")}
                }},
                {&overview,{
                    {text("When you reopen a document, "), hint("Laura"), text(" remembers the cursor position and the part of the text you were reading.")}
                }},
                {&overview,{
                    {text("Every 30 seconds, "), hint("Laura"), text(" saves a recovery copy if there are new changes. If the program closes unexpectedly, you can recover your work the next time you open it.")},
                    {text("Remember to save before you exit.")}
                }},
                {&capture,{
                    {text("Press "), accent("L"), bold("+START"), text(" to capture the upper screen.")},
                    {text("The image is saved as a "), bold("JPG"), text(" in "), bold("3ds/Laura/Capturas"), text(" and in the Nintendo 3DS Camera album.")}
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
