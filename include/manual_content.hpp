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
        startSelect{0,1,1,{rect(5,358,231,101)}},
        modifiers{0,0,1,{rect(231,26,98,31)}},
        navigation{0,.59f,2,{rect(249,277,60,56),rect(251,339,57,54)}},
        actions{1,1,1,{rect(578,289,79,76)}},
        enterErase{1,0,1,{rect(571,26,94,31)}},
        reading{1,.50f,2,{rect(579,267,30,30),rect(646,155,22,46)}},
        start{.87f,1,1,{rect(584,382,59,21)}},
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
                    {hint("Laura"), text(" es un procesador de textos para Nintendo 3DS. Escribe con el teclado de la pantalla inferior y sigue el texto en la superior.")},
                    {text("Sobre el teclado verás la palabra que estás escribiendo.")}
                }},
                {&start,{
                    {text("Pulsa "), bold("START"), text(" y abre "), bold("Ajustes"), text(" para elegir el idioma y el tema. En "), bold("Preferencias del editor"), text(" puedes definir la fuente y el tamaño de letra de los documentos nuevos.")}
                }},
                {&keyboard,{
                    {text("Elige el "), bold("Modo stylus"), text(" para escribir con el lápiz o el "), bold("Modo pulgares"), text(" para usar teclas más grandes.")},
                    {text("En este último, "), bold("R"), text(" y "), bold("ZR"), text(" sustituyen a "), bold("ENT"), text(" y "), bold("DEL"), text(". Si tu consola no tiene ZL ni ZR, usa el "), bold("Modo stylus"), text(".")}
                }},
                {&overview,{
                    {text("Cada documento admite hasta "), bold("2 MiB"), text(" de texto. Con el formato incluido, un archivo "), bold("RTF"), text(" puede ocupar hasta "), bold("8 MiB"), text(".")},
                    {text("Abrir un documento extenso o cambiar el tamaño de letra de todo el texto puede tardar unos instantes.")}
                }},
                {&overview,{
                    {text("Si escribes con la izquierda, activa el "), bold("Modo zurdo"), text(" en "), bold("Ajustes"), text(". El teclado del "), bold("Modo stylus"), text(" se alineará a la izquierda.")},
                    {bold("L"), text(" y "), bold("R"), text(" intercambiarán sus funciones, al igual que "), bold("ZL"), text(" y "), bold("ZR"), text(". Las ilustraciones muestran los controles para diestros.")}
                }}
            },
            {
                {&startSelect,{
                    {text("Pulsa "), bold("START"), text(" o toca el botón de tres líneas para abrir el "), bold("Menú de inicio"), text(". En "), bold("Modo pulgares"), text(", el botón queda a la derecha de la vista previa.")},
                    {text("Para seleccionar texto, pulsa "), bold("SELECT"), text(" y mueve el cursor. Vuelve a pulsarlo para cancelar la selección.")}
                }},
                {&modifiers,{
                    {text("Los modificadores "), accent("L"), text(" y "), accent("ZL"), text(" te permiten escribir mayúsculas, acentos y símbolos. También amplían las funciones de los demás botones.")},
                    {text("La ilustración muestra en naranja las combinaciones disponibles.")}
                }},
                {&navigation,{
                    {text("Mueve el cursor con la "), bold("cruceta"), text(" o el "), bold("botón deslizante"), text(". Combínalos con los modificadores para recorrer el texto por palabras, líneas o párrafos.")},
                    {text("Al avanzar por página, recorres una pantalla de texto a la vez.")}
                }},
                {&actions,{
                    {text("Puedes copiar o cortar el texto seleccionado y pegarlo en otro lugar, con o sin formato.")},
                    {text("Los botones "), bold("A"), text(", "), bold("B"), text(", "), bold("X"), text(" e "), bold("Y"), text(" también permiten deshacer y rehacer cambios, buscar y reemplazar palabras u ocultar las barras de información.")}
                }},
                {&enterErase,{
                    {text("Con "), bold("R"), text(" y "), bold("ZR"), text(" puedes cambiar de línea y corregir el texto sin levantar el lápiz.")},
                    {text("Con los modificadores puedes borrar una palabra o el texto que precede al cursor en la línea. En "), bold("RTF"), text(", también puedes insertar saltos de párrafo y de página.")}
                }},
                {&reading,{
                    {text("Mueve el "), bold("C Stick"), text(" hacia arriba o abajo para leer sin mover el cursor.")},
                    {text("En "), bold("RTF"), text(", el "), bold("regulador 3D"), text(" ajusta el tamaño del texto seleccionado o, si no hay selección, de lo que escribas después. En "), bold("TXT"), text(", solo cambia el tamaño de lectura.")}
                }}
            },
            {
                {&overview,{
                    {text("Guarda un archivo en formato "), bold("RTF"), text(" si quieres conservar la apariencia de tu documento, incluidas las fuentes, los colores y los estilos que hayas aplicado.")},
                    {text("El formato "), bold("TXT"), text(", en cambio, conserva únicamente el texto y los saltos de línea.")}
                }},
                {&characters,{
                    {text("Para destacar una palabra o un pasaje en un documento "), bold("RTF"), text(", selecciona el texto y toca uno de los tres primeros botones de la barra de formato.")},
                    {text("Puedes aplicar "), bold("negrita"), text(", "), italic("cursiva"), text(" o "), underline("subrayado"), text(" y combinar estos efectos.")}
                }},
                {&paragraphTools,{
                    {text("Los dos botones siguientes ajustan la "), bold("alineación"), text(" y el "), bold("interlineado"), text(" del párrafo donde está el cursor.")},
                    {text("Para aplicarlos a varios párrafos, selecciónalos primero.")}
                }},
                {&format,{
                    {text("Toca "), bold("Aa"), text(" para elegir la fuente y el tamaño o crear una lista. En "), bold("RTF"), text(", también puedes aplicar estilos y cambiar los colores del texto y del fondo.")},
                    {text("En "), bold("TXT"), text(", la fuente y el tamaño solo afectan a la lectura.")}
                }},
                {&paragraph,{
                    {text("Toca "), bold("¶"), text(" para mostrar u ocultar las marcas de formato que indican tabulaciones y saltos.")},
                    {text("En "), bold("RTF"), text(", toca "), bold("ENT"), text(" para cambiar de línea. Usa "), bold("SHIFT + ENT"), text(" para empezar otro párrafo o "), bold("ALT GR + ENT"), text(" para insertar un salto de página.")}
                }}
            },
            {
                {&start,{
                    {text("Pulsa "), bold("START"), text(" y elige "), bold("Guardar"), text(". La primera vez, indica el formato y el nombre del archivo.")},
                    {text("Después, cada vez que guardes los cambios, "), hint("Laura"), text(" actualizará ese mismo archivo.")}
                }},
                {&start,{
                    {text("Si quieres conservar el original y seguir trabajando en una copia, elige "), bold("Guardar como"), text(". Puedes darle otro nombre a la copia o guardarla en otro formato.")}
                }},
                {&start,{
                    {text("Para retomar tu trabajo, elige "), bold("Abrir"), text(" en el "), bold("Menú de inicio"), text(". Allí encontrarás los documentos de la carpeta "), bold("3ds/Laura"), text(".")},
                    {text("Desde esa misma lista puedes duplicar un archivo, cambiarle el nombre o eliminarlo.")}
                }},
                {&overview,{
                    {text("Al reabrir un documento, "), hint("Laura"), text(" recuerda dónde dejaste el cursor y qué parte del texto veías.")},
                    {text("Cada 30 segundos, "), hint("Laura"), text(" guarda una copia si hay cambios. Tras un cierre inesperado, podrás recuperarla al iniciar el programa.")}
                }},
                {&capture,{
                    {text("También puedes guardar una imagen de la pantalla superior con "), accent("L"), bold("+START"), text(".")},
                    {text("Encontrarás la imagen en formato "), bold("JPG"), text(" en la carpeta "), bold("3ds/Laura/Capturas"), text(" y en el álbum de la cámara de Nintendo 3DS.")}
                }}
            }
        }};
        static const std::array<Section,4> english={{
            {
                {&overview,{
                    {hint("Laura"), text(" is a word processor for Nintendo 3DS. Type on the lower screen and follow your text on the upper screen.")},
                    {text("The word you’re typing appears just above the keyboard.")}
                }},
                {&start,{
                    {text("Press "), bold("START"), text(" and open "), bold("Settings"), text(" to choose a language and theme. In "), bold("Editor Preferences"), text(", choose the font and size for new documents.")}
                }},
                {&keyboard,{
                    {text("Choose "), bold("Stylus mode"), text(" to write with the stylus or "), bold("Thumb mode"), text(" for larger keys.")},
                    {text("In "), bold("Thumb mode"), text(", "), bold("R"), text(" and "), bold("ZR"), text(" replace "), bold("ENT"), text(" and "), bold("DEL"), text(". If your system has no ZL or ZR buttons, use "), bold("Stylus mode"), text(".")}
                }},
                {&overview,{
                    {text("Each document holds up to "), bold("2 MiB"), text(" of text. An "), bold("RTF"), text(" file can take up to "), bold("8 MiB"), text(" including formatting.")},
                    {text("Opening a long document or changing the font size throughout may take a moment.")}
                }},
                {&overview,{
                    {text("If you write with your left hand, turn on "), bold("Left-handed mode"), text(" in "), bold("Settings"), text(". The keyboard in "), bold("Stylus mode"), text(" will move to the left.")},
                    {bold("L"), text(" and "), bold("R"), text(" switch roles, as do "), bold("ZL"), text(" and "), bold("ZR"), text(". The diagrams show the right-handed controls.")}
                }}
            },
            {
                {&startSelect,{
                    {text("Press "), bold("START"), text(" or tap the three-line button to open the "), bold("Start Menu"), text(". In "), bold("Thumb mode"), text(", it sits beside the word preview.")},
                    {text("Press "), bold("SELECT"), text(" and move the cursor to select text. Press it again to clear the selection.")}
                }},
                {&modifiers,{
                    {text("The "), accent("L"), text(" and "), accent("ZL"), text(" modifiers let you type capital letters, accents and symbols. They also give other buttons additional functions.")},
                    {text("The diagram shows the available combinations in orange.")}
                }},
                {&navigation,{
                    {text("Move the cursor with the "), bold("D-Pad"), text(" or "), bold("Circle Pad"), text(". Hold a modifier to move by word, line or paragraph.")},
                    {text("Moving by page takes you through the document one screen at a time.")}
                }},
                {&actions,{
                    {text("Copy or cut the selected text and paste it elsewhere, with or without formatting.")},
                    {text("The "), bold("A"), text(", "), bold("B"), text(", "), bold("X"), text(" and "), bold("Y"), text(" buttons also let you undo and redo changes, find and replace words or hide the information bars.")}
                }},
                {&enterErase,{
                    {text("Use "), bold("R"), text(" and "), bold("ZR"), text(" to start a new line or correct your text without lifting the stylus.")},
                    {text("With the modifiers, you can delete a word or erase back to the start of the line. In "), bold("RTF"), text(", you can also insert paragraph and page breaks.")}
                }},
                {&reading,{
                    {text("Move the "), bold("C Stick"), text(" up or down to scroll without moving the cursor.")},
                    {text("In "), bold("RTF"), text(", the "), bold("3D slider"), text(" resizes your selection or, if nothing is selected, the text you type next. In "), bold("TXT"), text(", it only changes the size you see on screen.")}
                }}
            },
            {
                {&overview,{
                    {text("Save a file in "), bold("RTF"), text(" format to preserve the appearance of your document, including the fonts, colors and styles you’ve applied.")},
                    {text("A "), bold("TXT"), text(" file keeps only the text and line breaks.")}
                }},
                {&characters,{
                    {text("To emphasize a word or passage in an "), bold("RTF"), text(" document, select the text and tap one of the first three buttons on the formatting bar.")},
                    {text("You can apply "), bold("bold"), text(", "), italic("italics"), text(" or "), underline("underline"), text(" and combine these effects.")}
                }},
                {&paragraphTools,{
                    {text("The next two buttons adjust the "), bold("alignment"), text(" and "), bold("line spacing"), text(" of the paragraph containing the cursor.")},
                    {text("To give several paragraphs the same appearance, select them before making the change.")}
                }},
                {&format,{
                    {text("Tap "), bold("Aa"), text(" to choose a font and size or create a list. In "), bold("RTF"), text(", you can also apply styles and change the text and background colors.")},
                    {text("In "), bold("TXT"), text(", the font and size only affect how the text appears on screen.")}
                }},
                {&paragraph,{
                    {text("Tap "), bold("¶"), text(" to show or hide formatting marks for tabs and breaks.")},
                    {text("In "), bold("RTF"), text(", tap "), bold("ENT"), text(" to start a new line. Use "), bold("SHIFT + ENT"), text(" for a new paragraph or "), bold("ALT GR + ENT"), text(" for a page break.")}
                }}
            },
            {
                {&start,{
                    {text("Press "), bold("START"), text(" and choose "), bold("Save"), text(". The first time, choose a format and enter a file name.")},
                    {text("Each time you save after that, "), hint("Laura"), text(" updates the same file.")}
                }},
                {&start,{
                    {text("To keep the original and continue working on a copy, choose "), bold("Save As"), text(". You can give the copy a different name or save it in another format.")}
                }},
                {&start,{
                    {text("To resume your work, choose "), bold("Open"), text(" from the "), bold("Start Menu"), text(". You’ll see the documents in the "), bold("3ds/Laura"), text(" folder.")},
                    {text("From this list, you can also duplicate, rename or delete a file.")}
                }},
                {&overview,{
                    {text("When you reopen a document, "), hint("Laura"), text(" remembers the cursor position and the passage you were reading.")},
                    {text("If there are changes, "), hint("Laura"), text(" saves a recovery copy every 30 seconds. After an unexpected shutdown, you can restore it on startup.")}
                }},
                {&capture,{
                    {text("You can also press "), accent("L"), bold("+START"), text(" to capture the upper screen.")},
                    {text("You’ll find the "), bold("JPG"), text(" in the "), bold("3ds/Laura/Capturas"), text(" folder and in the Nintendo 3DS Camera album.")}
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
