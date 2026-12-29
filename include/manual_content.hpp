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
    using Section=std::vector<Page>;

    inline const std::array<Section,4>& contents(bool inEnglish)
    {
        static const std::array<Section,4> spanish={{

            {
                {{{"«",Ink::Text,false,false,false},{"Laura",Ink::Hint,true,false,false},{"» es un procesador de textos diseñado para Nintendo 3DS. Posee herramientas esenciales para la edición básica de texto:",Ink::Text,false,false,false}},
                 {{"Formato de texto",Ink::Text,true,false,false},{": ",Ink::Text,false,false,false},{"negrita",Ink::Text,true,false,false},{", ",Ink::Text,false,false,false},{"cursiva",Ink::Text,false,true,false},{", ",Ink::Text,false,false,false},{"subrayado",Ink::Text,false,false,true},{", tamaño de fuente, color y tipo de fuente.",Ink::Text,false,false,false}}},
                {{{"Disposición de texto",Ink::Text,true,false,false},{": alineación, interlineado, estilos de texto y de lista, marcas de formato (¶).",Ink::Text,false,false,false}},
                 {{"Navegación avanzada",Ink::Text,true,false,false},{": por carácter, palabra, línea o párrafo; selección de texto, modo zurdo (menú de ajustes), buscar y reemplazar.",Ink::Text,false,false,false}}},
                {{{"Edición",Ink::Text,true,false,false},{": copiar, cortar, pegar, pegar sin formato, deshacer y rehacer.",Ink::Text,false,false,false}},
                 {{"Este software ha sido diseñado ergonómicamente en torno a la consola, contando con un teclado táctil de tres capas y funciones de acceso rápido mediante botones físicos.",Ink::Text,false,false,false}}},
                {{{"Cuenta con un ",Ink::Text,false,false,false},{"modo oscuro",Ink::Text,true,false,false},{" para mejor visualización en entornos de poca luz (menú de ajustes).",Ink::Text,false,false,false}},
                 {{"Los botones ",Ink::Text,false,false,false},{"L",Ink::Accent,true,false,false},{" y ",Ink::Text,false,false,false},{"ZL",Ink::Accent,true,false,false},{" sirven como modificadores, tanto para el teclado como para los botones. El diagrama superior muestra las funciones disponibles.",Ink::Text,false,false,false}}},
                {{{"En Ajustes, elige ",Ink::Text,false,false,false},{"Modo pulgares",Ink::Hint,true,false,false},{" para ampliar las teclas. El teclado oculta DEL y ENT.",Ink::Text,false,false,false}},
                 {{"Usa ",Ink::Text,false,false,false},{"R",Ink::Hint,true,false,false},{" para cambiar de línea y ",Ink::Text,false,false,false},{"ZR",Ink::Hint,true,false,false},{" para borrar. En modo zurdo usa L y ZL, respectivamente.",Ink::Text,false,false,false}},
                 {{"Si tu consola no tiene ZR ni ZL, usa el ",Ink::Text,false,false,false},{"Modo stylus",Ink::Hint,true,false,false},{" para conservar DEL y ENT.",Ink::Text,false,false,false}}},
                {{{"Laura admite hasta ",Ink::Text,false,false,false},{"2 MiB de texto",Ink::Hint,true,false,false},{" por documento.",Ink::Text,false,false,false}},
                 {{"Los archivos RTF pueden ocupar hasta ",Ink::Text,false,false,false},{"8 MiB",Ink::Hint,true,false,false},{", incluidas las instrucciones de formato.",Ink::Text,false,false,false}}}
            },
            {
                {{{"L",Ink::Accent,true,false,false},{" y ",Ink::Text,false,false,false},{"ZL",Ink::Accent,true,false,false},{" actúan como los modificadores SHIFT y ALT GR, dando acceso a todas las capas del teclado, como también a las funciones alternativas de los botones físicos de la consola.",Ink::Text,false,false,false}}},
                {{{"El ",Ink::Text,false,false,false},{"D-PAD",Ink::Text,true,false,false},{" y el ",Ink::Text,false,false,false},{"CIRCLE PAD",Ink::Text,true,false,false},{" sirven para navegar a lo largo del documento. Puedes navegar por porciones mayores de texto (palabra, línea, párrafo) utilizando los modificadores ",Ink::Text,false,false,false},{"L",Ink::Accent,true,false,false},{" y ",Ink::Text,false,false,false},{"ZL",Ink::Accent,true,false,false},{" más cualquier dirección.",Ink::Text,false,false,false}}},
                {{{"Los botones de acciones rápidas contienen funciones básicas de edición (copiar, cortar, pegar, deshacer y rehacer).",Ink::Text,false,false,false}},
                 {{"El botón ",Ink::Text,false,false,false},{"X",Ink::Text,true,false,false},{" muestra o esconde las barras de información de la pantalla superior. ",Ink::Text,false,false,false},{"L",Ink::Accent,true,false,false},{" + X",Ink::Text,true,false,false},{" abre Buscar y reemplazar.",Ink::Text,false,false,false}}},
                {{{"R",Ink::Text,true,false,false},{" y ",Ink::Text,false,false,false},{"ZR",Ink::Text,true,false,false},{" funcionan como Enter y Retroceso, respectivamente. Estos botones amplían su función mediante los modificadores ",Ink::Text,false,false,false},{"L",Ink::Accent,true,false,false},{" y ",Ink::Text,false,false,false},{"ZL",Ink::Accent,true,false,false},{". De este modo, ",Ink::Text,false,false,false},{"R",Ink::Text,true,false,false},{" permite saltar párrafos y páginas, y ",Ink::Text,false,false,false},{"ZR",Ink::Text,true,false,false},{" permite borrar palabras y líneas de una sola vez.",Ink::Text,false,false,false}}},
                {{{"El botón ",Ink::Text,false,false,false},{"START",Ink::Text,true,false,false},{" abre el menú de inicio y permite capturar pantalla al utilizarse con el modificador ",Ink::Text,false,false,false},{"L",Ink::Accent,true,false,false},{".",Ink::Text,false,false,false}},
                 {{"Pulsa ",Ink::Text,false,false,false},{"SELECT",Ink::Text,true,false,false},{" para activar o cancelar la selección. Dos pulsaciones seleccionan todo.",Ink::Text,false,false,false}}},
                {{{"El ",Ink::Text,false,false,false},{"3D Slider",Ink::Text,true,false,false},{" permite cambiar el tamaño de fuente del texto o de una selección.",Ink::Text,false,false,false}},
                 {{"El ",Ink::Text,false,false,false},{"C STICK",Ink::Text,true,false,false},{" permite desplazarse por el documento sin mover el cursor.",Ink::Text,false,false,false}}}
            },
            {
                {{{"Laura cuenta con las funciones esenciales para la edición de texto en formato plano o enriquecido:",Ink::Text,false,false,false}},
                 {{"La ",Ink::Text,false,false,false},{"barra de formato",Ink::Text,true,false,false},{" permite aplicar estilos de ",Ink::Text,false,false,false},{"negrita",Ink::Text,true,false,false},{", ",Ink::Text,false,false,false},{"cursiva",Ink::Text,false,true,false},{", ",Ink::Text,false,false,false},{"subrayado",Ink::Text,false,false,true},{", alineación e interlineado.",Ink::Text,false,false,false}}},
                {{{"El ",Ink::Text,false,false,false},{"menú de formato",Ink::Text,true,false,false},{" te permite cambiar el tamaño de fuente, insertar listas, seleccionar fuente y estilo, como también el color del texto y su fondo.",Ink::Text,false,false,false}},
                 {{"Puedes aplicar modificaciones de formato sobre el texto seleccionado. Recuerda utilizar saltos de párrafo (",Ink::Text,false,false,false},{"L",Ink::Accent,true,false,false},{" + ENTER",Ink::Text,true,false,false},{") para separar el formato entre un párrafo y otro.",Ink::Text,false,false,false}}},
                {{{"Al trabajar con archivos TXT, el ",Ink::Text,false,false,false},{"menú de formato",Ink::Text,true,false,false},{" se limita a ofrecer opciones de visualización del texto (tamaño y fuente), y a insertar listas en formato de texto plano.",Ink::Text,false,false,false}}}
            },
            {
                {{{"Laura permite guardar documentos en formato RTF y TXT mediante las opciones GUARDAR y GUARDAR COMO en el menú de inicio (",Ink::Text,false,false,false},{"START",Ink::Text,true,false,false},{").",Ink::Text,false,false,false}}},
                {{{"También puedes realizar capturas de la pantalla superior utilizando ",Ink::Text,false,false,false},{"L",Ink::Accent,true,false,false},{" + START",Ink::Text,true,false,false},{". La captura será guardada en formato JPG en la carpeta 3ds/Laura/Capturas, como también en el carrete de la cámara de Nintendo 3DS, ¡para que puedas compartir tus creaciones vía StreetPass!",Ink::Text,false,false,false}}},
                {{{"Abrir documento permite además duplicar, renombrar y eliminar documentos de la carpeta 3ds/Laura.",Ink::Text,false,false,false}},
                 {{"Laura permite recuperar el contenido de un documento tras un cierre inesperado del programa.",Ink::Text,false,false,false}}}
            }

        }};
        static const std::array<Section,4> english={{

            {
                {{{"«",Ink::Text,false,false,false},{"Laura",Ink::Hint,true,false,false},{"» is a word processor designed for Nintendo 3DS. It includes essential tools for basic text editing:",Ink::Text,false,false,false}},
                 {{"Text formatting",Ink::Text,true,false,false},{": ",Ink::Text,false,false,false},{"bold",Ink::Text,true,false,false},{", ",Ink::Text,false,false,false},{"italic",Ink::Text,false,true,false},{", ",Ink::Text,false,false,false},{"underline",Ink::Text,false,false,true},{", font size, text color and typeface.",Ink::Text,false,false,false}}},
                {{{"Text layout",Ink::Text,true,false,false},{": alignment, line spacing, text and list styles, formatting marks (¶).",Ink::Text,false,false,false}},
                 {{"Advanced navigation",Ink::Text,true,false,false},{": by character, word, line or paragraph; text selection, left-handed mode (Settings menu), find and replace.",Ink::Text,false,false,false}}},
                {{{"Editing",Ink::Text,true,false,false},{": copy, cut, paste, paste without formatting, undo and redo.",Ink::Text,false,false,false}},
                 {{"This software has been ergonomically designed around the console, featuring a three-layer touch keyboard and quick-access functions through physical buttons.",Ink::Text,false,false,false}}},
                {{{"It includes a ",Ink::Text,false,false,false},{"dark mode",Ink::Text,true,false,false},{" for better visibility in low-light environments (Settings menu).",Ink::Text,false,false,false}},
                 {{"The ",Ink::Text,false,false,false},{"L",Ink::Accent,true,false,false},{" and ",Ink::Text,false,false,false},{"ZL",Ink::Accent,true,false,false},{" buttons act as modifiers for both the keyboard and physical buttons. The upper diagram shows the available functions.",Ink::Text,false,false,false}}},
                {{{"In Settings, select ",Ink::Text,false,false,false},{"Thumb mode",Ink::Hint,true,false,false},{" for larger keys. The keyboard hides DEL and RET.",Ink::Text,false,false,false}},
                 {{"Press ",Ink::Text,false,false,false},{"R",Ink::Hint,true,false,false},{" for a new line and ",Ink::Text,false,false,false},{"ZR",Ink::Hint,true,false,false},{" to delete. In left-handed mode use L and ZL, respectively.",Ink::Text,false,false,false}},
                 {{"If your system lacks ZR and ZL, use ",Ink::Text,false,false,false},{"Stylus mode",Ink::Hint,true,false,false},{" to keep DEL and RET.",Ink::Text,false,false,false}}},
                {{{"Laura supports up to ",Ink::Text,false,false,false},{"2 MiB of text",Ink::Hint,true,false,false},{" per document.",Ink::Text,false,false,false}},
                 {{"RTF files can be up to ",Ink::Text,false,false,false},{"8 MiB",Ink::Hint,true,false,false},{", including formatting instructions.",Ink::Text,false,false,false}}}
            },
            {
                {{{"L",Ink::Accent,true,false,false},{" and ",Ink::Text,false,false,false},{"ZL",Ink::Accent,true,false,false},{" act as the SHIFT and ALT GR modifiers, providing access to all keyboard layers as well as the alternative functions of the console's physical buttons.",Ink::Text,false,false,false}}},
                {{{"The ",Ink::Text,false,false,false},{"D-PAD",Ink::Text,true,false,false},{" and ",Ink::Text,false,false,false},{"CIRCLE PAD",Ink::Text,true,false,false},{" are used to navigate throughout the document. You can navigate larger portions of text (word, line, paragraph) using the ",Ink::Text,false,false,false},{"L",Ink::Accent,true,false,false},{" and ",Ink::Text,false,false,false},{"ZL",Ink::Accent,true,false,false},{" modifiers together with any direction.",Ink::Text,false,false,false}}},
                {{{"The quick-action buttons provide basic editing functions (copy, cut, paste, undo and redo).",Ink::Text,false,false,false}},
                 {{"The ",Ink::Text,false,false,false},{"X",Ink::Text,true,false,false},{" button shows or hides the information bars on the upper screen. ",Ink::Text,false,false,false},{"L",Ink::Accent,true,false,false},{" + X",Ink::Text,true,false,false},{" opens Find and Replace.",Ink::Text,false,false,false}}},
                {{{"R",Ink::Text,true,false,false},{" and ",Ink::Text,false,false,false},{"ZR",Ink::Text,true,false,false},{" act as Enter and Backspace, respectively. These buttons extend their functions through the ",Ink::Text,false,false,false},{"L",Ink::Accent,true,false,false},{" and ",Ink::Text,false,false,false},{"ZL",Ink::Accent,true,false,false},{" modifiers. Thus, ",Ink::Text,false,false,false},{"R",Ink::Text,true,false,false},{" allows paragraph and page breaks, and ",Ink::Text,false,false,false},{"ZR",Ink::Text,true,false,false},{" allows entire words and lines to be deleted at once.",Ink::Text,false,false,false}}},
                {{{"The ",Ink::Text,false,false,false},{"START",Ink::Text,true,false,false},{" button opens the Start Menu and allows screenshots to be taken when used with the ",Ink::Text,false,false,false},{"L",Ink::Accent,true,false,false},{" modifier.",Ink::Text,false,false,false}},
                 {{"Press ",Ink::Text,false,false,false},{"SELECT",Ink::Text,true,false,false},{" to start or cancel selection. Press twice to select all.",Ink::Text,false,false,false}}},
                {{{"The ",Ink::Text,false,false,false},{"3D Slider",Ink::Text,true,false,false},{" allows you to change the font size of text or a selection.",Ink::Text,false,false,false}},
                 {{"The ",Ink::Text,false,false,false},{"C STICK",Ink::Text,true,false,false},{" allows you to scroll through the document without moving the cursor.",Ink::Text,false,false,false}}}
            },
            {
                {{{"Laura includes essential tools for editing plain or rich text:",Ink::Text,false,false,false}},
                 {{"The ",Ink::Text,false,false,false},{"format bar",Ink::Text,true,false,false},{" allows you to apply ",Ink::Text,false,false,false},{"bold",Ink::Text,true,false,false},{", ",Ink::Text,false,false,false},{"italic",Ink::Text,false,true,false},{", ",Ink::Text,false,false,false},{"underline",Ink::Text,false,false,true},{", alignment and line spacing.",Ink::Text,false,false,false}}},
                {{{"The ",Ink::Text,false,false,false},{"Format menu",Ink::Text,true,false,false},{" allows you to change the font size, insert lists, select a typeface and style, and change the text and background colors.",Ink::Text,false,false,false}},
                 {{"You can apply formatting changes to selected text. Remember to use paragraph breaks (",Ink::Text,false,false,false},{"L",Ink::Accent,true,false,false},{" + ENTER",Ink::Text,true,false,false},{") to separate formatting between paragraphs.",Ink::Text,false,false,false}}},
                {{{"When working with TXT files, the ",Ink::Text,false,false,false},{"Format menu",Ink::Text,true,false,false},{" is limited to text display options (size and typeface) and inserting plain-text lists.",Ink::Text,false,false,false}}}
            },
            {
                {{{"Laura allows you to save documents in RTF and TXT formats using the SAVE and SAVE AS options in the Start Menu (",Ink::Text,false,false,false},{"START",Ink::Text,true,false,false},{").",Ink::Text,false,false,false}}},
                {{{"You can also take screenshots of the upper screen using ",Ink::Text,false,false,false},{"L",Ink::Accent,true,false,false},{" + START",Ink::Text,true,false,false},{". The screenshot is saved as a JPG in the 3ds/Laura/Capturas folder and in the Nintendo 3DS camera album, so you can share your creations via StreetPass!",Ink::Text,false,false,false}}},
                {{{"Open Document also allows you to duplicate, rename and delete documents in the 3ds/Laura folder.",Ink::Text,false,false,false}},
                 {{"Laura allows you to recover the contents of a document after an unexpected shutdown of the program.",Ink::Text,false,false,false}}}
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
