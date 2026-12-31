# Laura 1.0 · Motor de formato / Format engine

## Castellano

Laura guarda el texto en UTF-8. Cuando aplicas negrita a una palabra, el editor registra dónde empieza y termina el estilo. Si dos fragmentos contiguos comparten todos sus atributos, se guardan en un solo tramo. Así, un párrafo uniforme puede ocupar un único registro de formato.

[FormatRuns](../include/format_runs.hpp) mantiene los tramos ordenados y sin solapamientos. Cada intervalo `[begin, end)` empieza en el primer byte incluido y termina justo después del último. Ambos extremos coinciden con límites de caracteres UTF-8. Las zonas sin estilo explícito quedan libres.

[CharacterStyles](../include/character_styles.hpp) aplica los cambios a la selección y conserva el formato exterior. Al copiar, ajusta las posiciones al inicio del fragmento. Al pegar, las traslada al destino. Si una posición heredada no coincide con un límite válido, conserva la posición exacta en un mapa de compatibilidad.

Guarda el documento en RTF para conservar el formato. TXT almacena únicamente el texto. Los límites de la tabla se aplican por separado. Una letra acentuada puede ocupar varios bytes y un documento con muchos cambios de estilo puede alcanzar el límite de tramos antes de agotar el espacio para texto.

## English

Laura stores text in UTF-8. When you make a word bold, the editor records where the style starts and ends. Adjacent spans with identical attributes form a single run, so a uniformly styled paragraph can use just one formatting record.

[FormatRuns](../include/format_runs.hpp) keeps runs sorted and non-overlapping. Each `[begin, end)` range includes the first byte and excludes the end offset. Both offsets fall on UTF-8 character boundaries. Gaps carry no explicit style.

[CharacterStyles](../include/character_styles.hpp) applies changes to the selection and preserves surrounding styles. Copying makes offsets relative to the copied text. Pasting translates them to the destination. A compatibility map preserves exact legacy positions that fall outside valid boundaries.

Save as RTF to preserve formatting. TXT stores plain text only. The limits below apply independently. Accented letters can take several bytes, and heavily formatted documents can reach the run limit before the text limit.

## Límites / Limits

| Recurso / Resource | Máximo / Maximum |
| --- | ---: |
| Texto decodificado en UTF-8 / Decoded UTF-8 text | 2 MiB |
| Archivo RTF con formato / RTF file including formatting | 8 MiB |
| Saltos explícitos / Explicit breaks | 65 536 |
| Tramos al importar RTF / Runs on RTF import | 131 072 |
| Tamaño de fuente / Font size | 8–48 pt |

[Configuración / Configuration](../include/editor_document_config.hpp) · [RTF](../source/editor_rtf.cpp) · [Pruebas de tramos / Run tests](../tests/format_runs_test.cpp) · [Pruebas de estilos / Style tests](../tests/character_styles_test.cpp)
