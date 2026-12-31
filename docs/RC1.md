# Laura 1.0 · RC1

Fabián Contreras · Quilpué, Chile  
Candidata para revisión en consola · Release candidate for console testing

## Castellano

### Instalación

Cierra Laura y respalda la carpeta /3ds/Laura de la tarjeta SD en tu computador. Extrae el paquete y elige una de estas dos opciones en una consola con un entorno homebrew compatible.

- **CIA**. Instala Laura.cia con el instalador de títulos que ya utilizas.
- **Homebrew Launcher**. Copia Laura.3dsx a /3ds/Laura/Laura.3dsx y abre Laura desde el lanzador.

La pantalla de bienvenida indica v1.0. Consulta LAURA_BUILD_INFO.txt para identificar la compilación y el commit exactos.

### Revisión en consola

Trabaja con una copia de un documento. Si tu consola carece de ZL y ZR, elige Modo stylus para disponer de ENT y DEL en pantalla.

1. Abre el menú con START y con el botón de tres líneas. En Ajustes, prueba ambos idiomas y temas. Comprueba que los resaltados del manual correspondan a los controles descritos.
2. Escribe «El niño tomó café». Guarda una copia en RTF y otra en TXT. Vuelve a abrir ambas y comprueba las tildes y la ñ.
3. En RTF, centra un párrafo y cambia el interlineado. Cópialo en un párrafo vacío. Después pega una palabra en otro párrafo y comprueba que este conserve su alineación.
4. En un texto largo, reemplaza todas las apariciones de una palabra. Deshaz el cambio en un solo paso, rehazlo, guarda y vuelve a abrir el documento.
5. Sal de Laura con normalidad y vuelve a abrirla. Verifica que tus documentos sigan disponibles.

Laura admite hasta 2 MiB de texto en UTF-8 por documento y hasta 8 MiB por archivo RTF, incluido el formato. Los documentos con muchos saltos o cambios de formato pueden alcanzar antes los límites de edición. Guarda los cambios antes de salir. La copia de recuperación es temporal.

Si algo falla, anota el modelo de consola, la compilación, el idioma, el formato y los pasos para reproducirlo. Conserva el original sin modificar.

## English

### Installation

Close Laura and back up the /3ds/Laura folder from your SD card to your computer. Extract the package and choose one option on a console with a compatible homebrew environment.

- **CIA**. Install Laura.cia using your usual title installer.
- **Homebrew Launcher**. Copy Laura.3dsx to /3ds/Laura/Laura.3dsx and start Laura from the launcher.

The welcome screen shows v1.0. See LAURA_BUILD_INFO.txt for the exact build number and commit.

### Console checks

Use a copy of a document. If your console lacks ZL and ZR, choose Stylus mode to keep ENT and DEL on screen.

1. Open the menu with START and with the three-line button. In Settings, try both languages and themes. Check that the manual highlights the controls it describes.
2. Type “El niño tomó café”. Save one copy as RTF and another as TXT. Reopen both and check the accents and ñ.
3. In RTF, center a paragraph and change its line spacing. Copy it into an empty paragraph. Then paste a word into another paragraph and check that the destination retains its alignment.
4. In a long document, replace every occurrence of a word. Undo the changes in one step, redo them, save and reopen the document.
5. Exit Laura normally and launch it again. Check that your documents are still available.

Laura supports up to 2 MiB of UTF-8 text per document and up to 8 MiB per RTF file, including formatting. Documents with many breaks or formatting changes may reach editing limits sooner. Save your changes before exiting. The recovery copy is temporary.

If anything goes wrong, note the console model, build number, language, file format and steps to reproduce the issue. Keep the original document intact.

## Licencias y verificación · Licenses and verification

Consulta LICENSE y third-party-licenses/ para conocer las condiciones de Laura y de las fuentes. Puedes verificar el paquete desde la carpeta extraída.

See LICENSE and third-party-licenses/ for the terms covering Laura and the fonts. You can verify the package from the extracted folder.

- macOS — `shasum -a 256 -c SHA256SUMS.txt`
- Linux — `sha256sum -c SHA256SUMS.txt`
