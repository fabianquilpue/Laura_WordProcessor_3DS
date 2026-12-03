# Estado del proyecto Laura - WP 3DS

## Fuente de verdad
- Repositorio: https://github.com/fabianquilpue/Laura_WordProcessor_3DS
- Rama principal de referencia: `main`
- Rama de trabajo inicial: `work/diagnostico-inicial`
- Commit de `main` al crear esta rama: `dc1243273fdda9f591e45977d5e746afdf2f8669`
- Archivo principal del editor: `source/editor.cpp`

## Estado conocido
- En la última prueba comunicada por el usuario, el editor dejó de responder a las funciones y no aparecían los textos de las barras de información.
- El usuario compartió anteriormente `source/main.cpp` para inspección. No se autorizó modificarlo y no se debe tocar salvo petición expresa.
- No hay confirmación de que la versión actual de `main` haya sido compilada o probada en hardware/emulador.
- La revisión inicial del código de `source/editor.cpp` detectó una llamada a `PTMU_GetBatteryLevel()` en `drawInfoBars()`, sin una inicialización PTMU visible en `Editor_Init()`. Esto debe verificarse y corregirse en la rama de trabajo si se confirma que PTMU no se inicializa en otra parte.
- La revisión parcial también muestra que el previsualizador actual calcula posiciones absolutas para consultar `characterStyles`; no asumir que el antiguo problema de índices relativos sigue presente.
- No se debe aplicar automáticamente ningún diagnóstico antiguo sin contrastarlo con el código actual completo y el historial.

## Reglas de trabajo
1. No modificar `main` directamente.
2. Realizar cambios en una rama de trabajo y mantener intacta la referencia original.
3. No modificar `source/main.cpp`, `include/editor.hpp` ni assets salvo petición expresa.
4. Antes de cada corrección, revisar el archivo actual desde GitHub y el historial pertinente.
5. No afirmar que algo compila o funciona hasta que exista una prueba confirmada.
6. Registrar aquí los cambios, decisiones y resultados de compilación/pruebas.
7. Al entregar cambios de código al usuario, proporcionar archivos completos y señalar exactamente la rama y los archivos modificados.

## Próximo paso
Completar la inspección de `source/editor.cpp` y del historial de commits, identificar la causa del fallo de inicialización/renderizado y proponer una corrección mínima en esta rama. No hacer merge a `main` sin aprobación del usuario.

## Implementación inicial del menú Aa (2026-11-30)

- Se mantiene el trabajo exclusivamente en `work/diagnostico-inicial`; `main` permanece intacta.
- `source/editor.cpp` incorpora estado de formato por carácter para tamaño, color de texto y color de fondo.
- El botón Aa abre un panel inferior con control de tamaño `[-] [12 pt] [+]`, selector rotativo de viñetas/numeración/guiones y paletas de color de texto/fondo.
- Los controles de tamaño y color actúan sobre la selección cuando existe; sin selección cambian el formato de escritura.
- Las listas requieren selección y se aplican por párrafo. El texto de ayuda visible es «Actúa sobre texto seleccionado».
- Al elegir un fondo distinto del blanco, el color de texto cambia a blanco. Elegir fondo blanco no fuerza un cambio de texto.
- Se pospone la integración de fuentes. Se buscarán tres alternativas de licencia abierta: sans serif, serif y monoespaciada/typewriter; Arial y Times New Roman no son libres.
- Commits de esta etapa: `899e543` (estado), `a58ef66` (panel y formato), `4b51145` (preservación de índices de estilos al aplicar listas).
- Pendiente: revisión de wrapping/alineación/cursor con tamaños variables, comportamiento de continuación de listas al pulsar Enter y compilación en GitHub Actions/hardware. No se ha validado compilación ni ejecución en esta etapa.

## Próxima etapa: menú de inicio y cierre de menús (especificación acordada, 2026-11-30)

**Condición de entrada:** comenzar esta etapa únicamente después de que el usuario compile y compruebe la implementación actual del menú Aa y comunique el resultado.

### Menú de inicio
- Se abrirá mediante el botón físico START (función prevista; todavía no debe presentarse como implementada).
- Opciones, en este orden:
  1. Nuevo archivo
  2. Abrir
  3. Guardar
  4. Guardar como
  5. Manual del usuario
  6. Acerca de
  7. Salir del programa
- No inventar todavía subflujos ni diálogos no definidos. Al implementar cada opción, revisar primero las capacidades actuales de archivos y persistencia para conectarla con funciones reales.

### Cierre uniforme de menús
- Todos los menús/paneles que se implementen de ahora en adelante tendrán un botón de cierre con una cruz roja en la esquina superior derecha.
- El usuario proporcionará el recurso gráfico de la cruz roja. Antes de integrar el recurso, indicarle una ubicación concreta dentro del repositorio y confirmar dimensiones/formato cuando corresponda.
- La cruz cerrará el menú/panel actual y regresará a la vista o contexto anterior; no debe confundirse con «Salir del programa», que es una opción propia del menú de inicio.
- Aplicar un patrón visual y de interacción consistente a los menús futuros, incluido Aa si el usuario solicita adaptar también los menús ya existentes.
- No crear ni sustituir el icono por uno improvisado: esperar el asset del usuario.
- La implementación debe respetar la pantalla superior/inferior y el enrutamiento táctil existente, sin alterar atajos del editor.

### Pendientes de definición para cuando corresponda
- Apariencia y distribución exactas del menú de inicio.
- Comportamiento de «Nuevo archivo» si hay cambios sin guardar.
- Comportamiento de «Salir del programa» si hay cambios sin guardar.
- Flujo de «Abrir», «Guardar» y «Guardar como» según el sistema de archivos actualmente implementado.
- Formato y dimensiones definitivas del icono de cierre.

## Diagnóstico y corrección de renderizado (2026-11-30)

- La fotografía de la consola muestra que las geometrías de las teclas y de la barra se dibujan, pero no sus etiquetas; tampoco se ven los textos auxiliares.
- El historial de `source/editor.cpp` reveló una regresión en la profundidad Z de las etiquetas: un commit cambió `0.8f` a `0.4f`, mientras las caras y bordes de las teclas se dibujan entre `0.5f` y `0.75f`. Ese cambio puede dejar el texto detrás de las superficies.
- Se restaura la profundidad de las etiquetas a `0.8f` y se unifica la profundidad de los textos del editor/HUD a `0.8f`, para que queden delante de las superficies dibujadas.
- Se restaura también la inicialización/liberación de PTMU (`ptmuInit`/`ptmuExit`) que había sido eliminada del último commit.
- Archivos modificados: `source/editor.cpp` y este registro. No se modifican `main`, `include/editor.hpp` ni recursos gráficos.
- Pendiente: compilación automática y comprobación del usuario en Nintendo 3DS. La corrección aún no se considera validada en hardware.

## Subrayado y menús (2026-11-30)

- Se corrigió el subrayado de caracteres: la línea se dibujaba a profundidad Z `0.30`, detrás del fondo de página (Z `0.50`). Ahora se dibuja a Z `0.85`, por delante del papel y de los elementos de fondo.
- Se añadió el menú principal, abierto/cerrado con START, con las siete entradas acordadas: Nuevo archivo, Abrir, Guardar, Guardar como, Manual del usuario, Acerca de y Salir del programa. La interfaz permite seleccionar entradas con el stylus o recorrerlas con arriba/abajo; A marca la selección. Las acciones de archivo, manual, acerca de y salida aún no están implementadas y se mantienen explícitamente pendientes.
- El menú Aa ahora tiene un botón X rojo en la esquina superior derecha. También se puede cerrar con B. B conserva su función de deshacer cuando no hay ningún menú abierto.
- Se establece como convención que B cierra el menú activo antes de ejecutar cualquier acción de edición/deshacer.
- Recurso gráfico recibido en `assets/ui/close_red.png` (PNG transparente, 64 × 64 px), integrado también en `work/diagnostico-inicial`.
- Archivos modificados: `source/editor.cpp` y `ESTADO_LAURA.md`. No se modifican `main.cpp`, `include/editor.hpp` ni `main`.
- Pendiente: compilación automática y prueba en hardware. El menú principal es por ahora una estructura de navegación; las siete acciones no deben considerarse terminadas.


## Integración del icono de cierre y activación del menú (2026-11-30)

- Se incorporó a `work/diagnostico-inicial` el recurso existente `assets/ui/close_red.png` (copiado desde `main`, sin modificar `main`).
- `Makefile` convierte el PNG a `romfs/close_red.t3x` mediante `tex3ds`, incluye ese recurso en la compilación y lo elimina en `make clean`.
- `source/editor.cpp` carga la textura desde `romfs:/close_red.t3x`, la dibuja en el botón X de los menús Aa e Inicio y libera el spritesheet al cerrar el editor. Si el recurso no carga, mantiene un símbolo de cierre dibujado como alternativa.
- START abre el menú de inicio desde el editor y ya no actúa como salida/cierre del bucle del editor. Si el menú de inicio ya está abierto, START no lo cierra: se cierra mediante B o la X roja.
- Se ajustó la detección táctil para que los menús sean modales: al estar abiertos, los toques no activan los botones de la barra de herramientas que queda detrás.
- B cierra el menú abierto sin ejecutar deshacer en el mismo evento. Sin menús abiertos, B conserva deshacer/rehacer.
- Archivos modificados en esta etapa: `assets/ui/close_red.png`, `source/editor.cpp`, `Makefile` y este registro. `source/main.cpp` e `include/editor.hpp` permanecen sin cambios; START se gestiona dentro del bucle del editor.
- Pendiente: compilación GitHub Actions y prueba en Nintendo 3DS. Las opciones del menú principal siguen siendo estructura de navegación; los flujos de archivo y pantallas informativas no están implementados.

- Validación CI: la compilación del commit `e7eacc13ab38f62b17202eec69f484d06ba6929a` terminó correctamente en GitHub Actions (run `46369958812`). La primera compilación de integración había detectado una firma incorrecta de `C2D_DrawLine` en el fallback; se corrigió antes del build exitoso. El workflow ahora comprueba también que exista `assets/ui/close_red.png`.


## Ajustes de selección, paletas y marcas de párrafo (2026-11-30)

- Menú de inicio: se añadieron los dos bordes laterales a cada una de las siete opciones.
- Selección de texto: SELECT ahora funciona como modificador mantenido junto con la cruceta. Al mantener SELECT y mover la cruceta, el texto se selecciona; al soltar SELECT, la selección queda fijada. Se corrigió el enrutamiento que confundía L (movimiento por palabra/párrafo) con el modo de selección. L conserva sus funciones originales.
- Visibilidad de selección: el rectángulo de selección y el cursor se dibujaban detrás del papel (profundidad Z inferior a la página). Se elevó su profundidad para que se vean por delante del fondo y por detrás del texto.
- Menú Aa: la indicación «Selecciona texto primero» ahora sustituye a «Actúa sobre texto seleccionado» en la misma posición; ya no se superponen.
- Paletas: se dibuja un marco oscuro alrededor del color de texto y del color de fondo correspondientes al estilo efectivo en la posición del cursor. El estilo de escritura actual se usa como alternativa cuando el carácter bajo el cursor no tiene estilo explícito.
- Calderón: el botón ya no depende del glifo `¶` de la fuente; se dibuja un símbolo propio. Se elevó la profundidad de las marcas de párrafo/salto para que no queden detrás de la página. El botón conserva su estado activo visual.
- Archivos modificados en esta etapa: `source/editor.cpp` y este registro. No se modifican `main.cpp`, `include/editor.hpp`, `Makefile`, recursos ni `main`.
- Pendiente: compilación GitHub Actions y validación en consola de selección, marcas, paletas y bordes.

- Validación CI: GitHub Actions compiló correctamente el commit `2cdaa6ce713ef16933ace27564b53959856550e0` (run `46371287950`). La compilación no sustituye la prueba funcional en la consola.


## Banners de título para menús (2026-11-30)

- Se añadió una franja verde musgo de marca con extremos redondeados mediante bandas horizontales escalonadas, compatible con las primitivas gráficas ya utilizadas por Citro2D.
- El título del menú principal ahora es `MENÚ DE INICIO`; el menú de formato usa `FORMATO`. Ambos se muestran en mayúsculas y blanco sobre el banner.
- La cruz roja se conserva dentro del banner y sigue siendo el control visual para cerrar el menú; su zona táctil continúa conectada al cierre. No se duplica ni se elimina.
- Se desplazó el contenido del menú Aa hacia abajo para dejar espacio al banner, actualizando sus zonas táctiles. Se conservó el área total del panel.
- Archivos modificados: `source/editor.cpp` y este registro. Pendiente revisar el resultado de GitHub Actions y probar visualmente en consola.


## Refinamiento de menús y correcciones de formato (2026-11-30)

- Banner de menús: altura reducida a 24 px; el título se reposicionó para quedar centrado verticalmente. Los extremos ahora se construyen con un perfil circular calculado por fila, eliminando el remate triangular/escalonado anterior.
- Listas: al rotar viñetas → numeración → guiones se reemplaza el prefijo del párrafo, conservando la selección original ajustada a los cambios de longitud. Esto permite seguir rotando sin perder la selección tras la primera aplicación.
- Paletas: corregido el identificador de acciones de fondo, que se enviaba como 228–233 aunque el enrutador sólo acepta 220–225. Ahora las seis muestras de fondo llegan al manejador correcto.
- Calderón: se retiró el dibujo geométrico improvisado y se restauró el glifo `¶` de la fuente en el botón de la barra.
- Archivo modificado: `source/editor.cpp` y este registro. Pendiente build y validación en consola.


## Barra de formato y aplicación dual de colores (2026-11-30)

- Se reforzó el enrutamiento táctil para que, con el menú Aa abierto, los siete botones de la barra superior sigan recibiendo toques antes que el panel. El menú de inicio conserva su comportamiento modal: cubre la interfaz y no permite activar la barra que queda detrás.
- Se reescribió `changeSelectedColor`: cada color elegido actualiza siempre el formato de escritura futura y, si existe selección, también se aplica inmediatamente a todos los caracteres seleccionados. Así la selección existente recibe el color y el texto que se escriba después hereda el mismo formato.
- Al aplicar un fondo no blanco, el color de texto pasa a blanco tanto en la selección como en el formato de escritura. Elegir fondo blanco no fuerza un cambio de color de texto.
- Se conserva el resto de los atributos por carácter (negrita, cursiva, subrayado y tamaño) al modificar colores.
- Archivos modificados: `source/editor.cpp` y este registro. Rama: `work/diagnostico-inicial`. No se modifican `main`, `main.cpp`, `editor.hpp`, Makefile ni assets.
- Pendiente: compilación automática y validación funcional en consola, especialmente ambos selectores con y sin selección.


## Legibilidad al seleccionar fondo blanco (2026-11-30)

- Al seleccionar fondo blanco, el color de fuente sólo cambia a carbón/negro si era exactamente blanco.
- Si el color de fuente era cualquier otro color, se conserva.
- La regla se aplica tanto al formato de escritura futura como a los caracteres seleccionados.
- Al seleccionar un fondo no blanco se mantiene la regla previa: la fuente pasa a blanco.
- Archivo modificado: `source/editor.cpp`; registro actualizado en `ESTADO_LAURA.md`. Rama `work/diagnostico-inicial`.
- Pendiente: compilación y prueba en consola.


## Correcciones de fondo, calderón, barras y previsualizador (2026-11-30)

- Fondo de caracteres: se corrigió la profundidad de dibujo. Antes el rectángulo de fondo se dibujaba a Z=0.29, detrás del papel (Z=0.50), por lo que quedaba completamente oculto. Ahora se dibuja delante del papel y detrás del texto.
- Calderón: se reemplazó el glifo de la fuente y el dibujo geométrico anterior por un símbolo tipográfico propio, de trazos uniformes, tanto en la barra como en las marcas de párrafo.
- Barras de información: se limitaron a los márgenes libres de la página (0–12 px arriba y 228–240 px abajo) y se elevaron en profundidad para quedar visibles delante del fondo. Los textos se reposicionaron dentro de esas franjas.
- Previsualizador: ahora dibuja la palabra en curso en tipografía neutra, sin consultar ni heredar negrita, cursiva o subrayado del documento.
- Archivo modificado: `source/editor.cpp`. Rama: `work/diagnostico-inicial`. Commit: `bbedff6d8c54f6edffa7e267171eea977e939a51`.
- Pendiente: compilación de GitHub Actions y prueba visual/funcional en Nintendo 3DS. No se considera validado hasta revisar ambos resultados.

- Refinamiento posterior del calderón: se sustituyeron las líneas genéricas por trazos rectangulares de profundidad explícita, para asegurar que la marca del documento quede por delante del papel. Commit adicional de código: `ec94874c45f1de747f8401d54868edee7341bf14`.


## Centrado vertical del contenido de los banners (2026-11-30)

- Se centró el título de ambos banners (menú de inicio y menú de formato) usando la altura tipográfica real calculada por Citro2D, en lugar de una coordenada vertical fija.
- Se reposicionó el botón de cierre para que su centro coincida con el centro vertical del banner de 24 px.
- Cambio acotado a la presentación de ambos menús; no modifica sus dimensiones, colores, esquinas, acciones ni distribución interior.
- Archivo modificado: `source/editor.cpp`. Rama: `work/diagnostico-inicial`.
- Commit: `24edc1130290f4e69c8f56415763e973a67db942`.
- Se utilizó `[skip ci]` intencionalmente para impedir que este commit dispare GitHub Actions. No se ha solicitado ni iniciado compilación para este cambio.


## Navegación inicial del Manual del usuario (2026-11-30)

- Se conectó la opción «Manual del usuario» del menú de inicio: al seleccionarla con A se abre una vista modal de manual y el editor queda bloqueado mientras esta vista está activa.
- El manual inicia siempre en español. La cruceta izquierda cambia a español y la derecha a inglés; ambas pantallas cambian coordinadamente mediante fundido de salida y entrada. La apertura también utiliza un fundido desde negro.
- B cierra el manual. Mientras está abierto, la cruceta no mueve el cursor ni modifica el documento.
- Se integraron los cuatro PNG que el usuario había subido a `main` en `assets/manual/`, copiándolos a esta rama sin modificar `main`: `diagram_es.png` y `diagram_en.png` (pantalla superior), `manual_es.png` y `manual_en.png` (pantalla inferior). Se verificaron sus dimensiones reales: diagramas 800 × 480 px y páginas 640 × 480 px; son recursos al doble de resolución y se dibujan a escala 0,5 para ocupar exactamente 400 × 240 y 320 × 240 px. Si algún recurso no carga, queda una pantalla de respaldo con aviso.
- El `Makefile` convierte los cuatro PNG a T3X dentro de `romfs/`, los incluye en el paquete y los elimina con `make clean`. `source/editor.cpp` carga y libera los cuatro spritesheets. No se implementaron el botón gráfico de cierre ni los botones de banderas, según lo acordado.
- Archivo de código modificado: `source/editor.cpp`. Registro actualizado en este archivo. Rama: `work/diagnostico-inicial`. Commits: `be82267951bbbf2ad2a2f23b6ff20fff74b0c92a` y `5e5ac04e930a8091c820cc7c722c0063a4126bd3`.
- Se añadió una salida temprana al abrir el manual para impedir que el mismo A que lo abre se interprete también como pegar texto en el documento. No se ejecutó compilación ni se inició GitHub Actions; los commits llevan `[skip ci]`. La implementación queda pendiente de compilación y prueba en Nintendo 3DS. Las cuatro ilustraciones ya están integradas en esta rama.

- Commits posteriores para integrar los recursos y su renderizado: `03d89a4592b1ddcf23cc0a723e8e90114c605750` (copiar los cuatro PNG), `874079e8ce946edac510389059ee95c8fb6ec193` (mostrar las ilustraciones), `ef467aece037b3011eed2941a08cf35117f5516c` (reglas de conversión T3X).
- Commits finales de renderizado y resguardo de entrada: `54b6e034b257e86da0789536c487455a7e6ba673` y `4ad9f2a4a14a40c0973382bd01367054436b9ecc`. Rama de trabajo: `work/diagnostico-inicial`; `main` no se modificó.

- Se añadió liberación de las cuatro texturas del manual también en la ruta de error de `Editor_Init`, evitando fugas si falla la creación del búfer de texto. Commit: `a6e5435699b54dee979dfe275733218618a08a8d`.


## Ajustes del manual y calderón de la barra (2026-11-30)

- Se inspeccionaron visualmente los PNG del manual en ambas versiones. La X roja se superpone en la esquina superior derecha de la banda de título de la pantalla inferior, usando el recurso existente `assets/ui/close_red.png`.
- La X táctil cierra el manual; también lo hace B. Se elevó su profundidad de dibujo para que quede por encima de la ilustración.
- Las banderas de España y Reino Unido ya están impresas en la parte inferior de las páginas del manual. Se habilitaron sus zonas táctiles para cambiar de idioma con fundido coordinado; la cruceta izquierda/derecha sigue funcionando.
- En la barra de formato, el calderón geométrico improvisado fue sustituido por el glifo tipográfico convencional Unicode `¶`. El calderón de los indicadores dentro del documento conserva su renderizado independiente.
- Commit: `117c202cd1e7de45277a91c01bcf9db80f99b1d1`; ajuste de profundidad de la X: `0a2d576c51528d6f75d63c56788d5407a445db55`.
- No se compiló ni se ejecutaron pruebas en hardware. Rama `work/diagnostico-inicial`; `main` permanece intacta.


## Corrección del workflow tras Build 77 (2026-11-30)

- Build 77 (run `46380151746`) falló antes de iniciar la compilación de C++: el paso «Identificar versión del código» ejecutó `sha256sum` con una barra invertida literal como argumento.
- La causa fue el doble escape de las barras invertidas de continuación en el YAML. El mismo defecto afectaba otras instrucciones multilínea del diagnóstico `hidKeysDown` y al cálculo posterior de huellas.
- Se corrigieron las continuaciones de línea para que el shell reciba una sola barra invertida y se corrigió el escape del salto de línea del `printf`.
- Archivo modificado: `.github/workflows/build.yml`. Commit correctivo: `344ee263f4edcb3a1f2ded18dcca74da226f7847`.
- La corrección está en `work/diagnostico-inicial`; `main` no se modificó.
- La actualización del workflow debe disparar una nueva ejecución de GitHub Actions. Resultado pendiente de verificar; no se considera compilado hasta que la ejecución termine correctamente.


## Confirmaciones del menú, cierre del manual y marcas de párrafo (2026-11-30)

- Se añadieron diálogos modales para «Nuevo archivo», «Abrir» y «Salir del programa». «No» queda seleccionado por defecto; la cruceta cambia entre Sí/No y A confirma. El botón B cancela el diálogo sin cerrar el menú.
- Las opciones Sí y No se muestran en recuadros verde y rojo. La opción enfocada tiene borde negro y un pulso luminoso. Con el stylus, el primer toque enfoca la opción y el segundo toque sobre esa misma opción confirma; tocar la otra opción sólo cambia el enfoque.
- «Sí» en «Nuevo archivo» limpia el documento y sus estilos, formato de párrafo e historial de deshacer/rehacer. «Sí» en «Salir del programa» solicita la salida de la aplicación.
- «Abrir» ya presenta la confirmación, pero la selección/navegación de archivos y la lectura desde SD todavía no están implementadas. No se inventó una ubicación ni una extensión de documentos; esos detalles deben definirse antes de completar el selector y el almacenamiento.
- Al cerrar el manual con B o con la X táctil, ahora se ejecuta un fundido a negro y se regresa al Menú de Inicio; desde negro se revela el menú mediante otro fundido.
- El botón de calderón ahora representa exclusivamente finales de párrafo (\n). Se eliminaron del indicador las representaciones de salto de línea manual (\v) y salto de página (\f).
- Archivos: `source/editor.cpp` y `ESTADO_LAURA.md`. Rama: `work/diagnostico-inicial`. Commits de código: `ef2cd271f72012006c789c651434a0c1c133caec`, `9172e53b5fd46e178c38794a0813d88c957b9131` y `ae43218c49292fe45a55822f06faaea27696eebc`. La salida de la aplicación se realiza mediante la condición de salida de `Editor_Run`, permitiendo que `main.cpp` ejecute la liberación normal de recursos.
- Los commits llevan `[skip ci]`: no se ha iniciado una compilación para estos cambios. Pendiente: definir la ubicación y extensión de los documentos para implementar el selector de archivos, Abrir, Guardar y Guardar como; después compilar y probar en Nintendo 3DS.


## Sistema de archivos y documentos RTF (2026-11-30)

- Se implementó almacenamiento en la tarjeta SD, dentro de `sdmc:/3ds/Laura/`. La carpeta se crea automáticamente si no existe; el listado sólo muestra archivos con extensión `.rtf`.
- «Abrir» conserva su confirmación Sí/No. Al confirmar Sí se abre un explorador de documentos que permite recorrer la lista con la cruceta, abrir con A, seleccionar/abrir con doble toque y volver con B.
- «Guardar» crea un documento RTF con nombre automático si todavía no existe una ruta asociada; si ya se abrió o guardó un documento, actualiza ese mismo archivo.
- «Guardar como» genera una copia con nombre único basado en fecha y hora (`Documento_YYYYMMDD_HHMMSS.rtf`), agregando un sufijo si ya existe un archivo con ese nombre.
- La exportación RTF conserva negrita, cursiva, subrayado, tamaño, color de texto, color de fondo, alineación, sangría e interlineado. También representa saltos de párrafo, saltos de línea manuales y saltos de página.
- La importación RTF interpreta esos mismos atributos, códigos Unicode RTF (incluidos pares sustitutos), escapes hexadecimales ANSI/Windows-1252 y controles habituales de párrafo. La lectura rechaza archivos que no parezcan RTF y limita su tamaño a 2 MiB para evitar cargas desproporcionadas.
- Se añadió al HUD el nombre del documento y la fecha/hora de última modificación, centrados en la barra superior. Los documentos sin ruta aparecen como «Sin título»; el asterisco indica cambios pendientes de guardar.
- Se corrigió la activación táctil del menú principal: el primer toque enfoca una opción y un segundo toque sobre la misma opción la activa. Las opciones de confirmación mantienen su propio comportamiento de doble toque.
- La lectura y escritura utilizan las rutas POSIX `sdmc:/...` proporcionadas por el montaje SDMC del entorno libctru. No se modificó `main.cpp` ni el flujo de inicialización global.
- Archivo de código modificado: `source/editor.cpp`. Commits de esta etapa: `89811defda259b09f276c1f40a57db03ecf510d1`, `4603c204df579f826504d8c9485fbe6e0220622f`, `2e98a46b6d4e4c9205a28f1da9b700015750ba9a`, `2a9e3f4fb54fca0860f354d4ac7f6e9a4471e229`, `859935da9e7599d581a97b1fd3126b5f0a9cda34`, `7175d2f30a6e1c13b345651797a362a380025822` y `290c5278dbefb4c8df98fd7befc73b8eb6305c3e`.
- Todos los commits de código llevan `[skip ci]`. No se ha iniciado una nueva compilación ni se ha probado el almacenamiento en una Nintendo 3DS. El formato RTF debe validarse mediante compilación y pruebas de ida y vuelta (guardar → abrir) antes de considerarlo verificado.
- Limitación conocida de esta primera implementación: «Guardar como» asigna un nombre automático con fecha/hora; todavía no incluye un cuadro para escribir un nombre personalizado. La compatibilidad RTF cubre los formatos que utiliza Laura y controles habituales, no todas las extensiones posibles del estándar RTF.


### Revisión adicional del sistema RTF y navegación (2026-11-30)

- Las escrituras se realizan primero a un archivo temporal `.tmp`; sólo después de completar la escritura se renombra al destino, para reducir el riesgo de dejar un documento existente truncado si ocurre un error.
- Se ajustó la serialización del interlineado RTF para expresar valores exactos en twips, en lugar de interpretarlos como múltiplos.
- Se añadió compatibilidad de lectura para caracteres ANSI/Windows-1252, reinicio de formato con `\\plain` y reinicio de párrafo con `\\pard`. Se corrigió también la decodificación de pares sustitutos Unicode.
- Al abrir un documento, el formato de escritura futuro se inicializa con el estilo del primer carácter, evitando heredar por accidente el formato del documento que estaba abierto antes.
- El HUD muestra el nombre del archivo (abreviado si es necesario), fecha y hora de modificación, y un asterisco cuando existen cambios sin guardar.
- Se corrigió el botón B dentro del explorador: ahora vuelve al menú de inicio en lugar de cerrar todo el menú.
- Commits adicionales de código: `12b1209d80613b05b7ce9beed5e85084c041aba9`, `f179502905d2d03d49358ea86d72645f092281cc` y `87e8eb535b59f4772be7f65a11a997aea4ecfe7c`, además de los commits de la etapa RTF indicados arriba.
- Sigue pendiente validar mediante GitHub Actions y pruebas en consola. No se ha solicitado ni iniciado una nueva compilación.

- Se ajustaron los límites táctiles de las filas del menú y del explorador para que los bordes inferiores no generen índices fuera de rango. Commit: `bd95cbeee4b970fcdf02db0b7d463b39f83dfee4`.


## Menú de inicio: selección táctil y respiración verde (30-11-2026)

- Se verificó que las filas del menú ya admitían selección con stylus mediante doble toque: el primer toque enfoca la opción y el segundo toque sobre la misma opción la activa; tocar otra fila cambia el foco sin ejecutar.
- Se añadió a la opción enfocada una animación sinusoidal de respiración verde, sincronizada con el ciclo visual de 1200 ms del diálogo Sí/No. El relleno y el borde verde varían suavemente mientras las opciones no seleccionadas mantienen el fondo habitual.
- La selección por cruceta conserva el mismo foco y, por tanto, la misma animación.
- Commit de código: `d2d364c164b0e60a81f0e51a8fdf4d180bf4fd34`.
- Esta modificación queda pendiente de validación por GitHub Actions y en Nintendo 3DS.


## Diálogo de confirmación y navegación vertical (30-11-2026)

- Los diálogos de «Nuevo archivo», «Abrir» y «Salir del programa» comparten ahora el texto: «Se perderán todos los cambios no guardados. ¿Quieres proceder?».
- El diálogo se rediseñó como modal de pantalla completa en la pantalla inferior: fondo opaco que oculta el menú, panel claro amplio, título, mensaje y botones Sí/No con foco visual. Se evita que el texto y los botones del menú queden mezclados por debajo.
- Se actualizaron los hitboxes del stylus para que coincidan con la nueva posición y tamaño de Sí/No; se conserva el patrón de primer toque para seleccionar y segundo toque para confirmar.
- La cruceta arriba lleva el cursor al inicio de la línea visual actual y abajo al final de esa línea. Con el modificador de párrafo se conserva la navegación a inicio/fin de párrafo.
- Commits de código: `a4ba0d1379f1a01d68daa715ec392d864e95e502` y `9f6628ddd2ca07b25d10d08c79508f9d0d8727c0`.
- Pendiente: validación mediante GitHub Actions y prueba física en Nintendo 3DS.


## Consolidación de la versión base en main (30-11-2026)

- Por decisión expresa del usuario, el contenido de `work/diagnostico-inicial` se integra en `main` para establecerlo como nueva línea base del proyecto.
- Se conservan también en la integración los cinco recursos gráficos que existen en ambas ramas; sus SHA de contenido fueron comprobados y coinciden exactamente entre `main` y `work/diagnostico-inicial`.
- Última compilación de código disponible antes de esta consolidación: Build 81, commit `9f6628ddd2ca07b25d10d08c79508f9d0d8727c0`, GitHub Actions `completed/success`, con artefacto publicado. Esta compilación incluye el diálogo de confirmación a pantalla completa y la corrección de navegación vertical.
- El usuario confirmó que la imagen del diagrama aparece correctamente en la consola al iniciar el juego. Esto valida la carga y visualización de ese recurso en su prueba, no equivale a una prueba exhaustiva de todas las funciones del editor.
- A partir de esta consolidación, `main` representa la base estable acordada. El desarrollo y las nuevas correcciones continuarán en `work/diagnostico-inicial`; no se harán cambios directos en `main` salvo nueva instrucción expresa.
- No se solicita ni se inicia una compilación nueva como parte de esta consolidación. La ejecución automática se evita mediante la marca `[skip ci]` en los commits de integración.



## Tamaño de fuente, 3D Slider y ajuste de página (30-11-2026)

- La rama `work/diagnostico-inicial` se adelantó mediante fast-forward hasta el estado de `main` (`b6217f1af896a473fea7ac987c4551fa55366407`) antes de continuar, incorporando así los recursos gráficos y la imagen del diagrama ya confirmados por el usuario. `main` no se modificó después de esa consolidación.
- Se establecieron límites de tamaño de fuente de 8 a 48 pt. El selector del menú se conserva para el ajuste fino de 1 pt; sus incrementos y decrementos respetan los límites. La lectura y escritura RTF también quedan limitadas a ese rango.
- Se añadió el 3D Slider como complemento del selector del menú, mediante `osGet3DSliderState()`. La posición y el tamaño actuales sirven como punto de referencia; el movimiento hacia el extremo superior escala hasta 48 pt y hacia el inferior hasta 8 pt. El tamaño se aproxima a los valores discretos 8, 12, 14, 18, 22, 30, 36 y 48 pt. Se aplica al texto seleccionado y al formato de escritura futuro; una sesión de movimiento genera como máximo una entrada de deshacer.
- El indicador del 3D Slider es un cuadrado verde musgo situado en la pantalla superior, junto al borde derecho, con el tamaño aplicado. Se oculta dos segundos después del último movimiento.
- Se reemplazó el ajuste de líneas por un cálculo basado en el ancho medido de cada carácter y su tamaño de fuente, con preferencia por los espacios para evitar cortar palabras. La altura de línea responde al tamaño tipográfico; el desplazamiento vertical tiene en cuenta esa altura y la posición del cursor. Se corrigió además la pertenencia del cursor a una línea cuando coincide con un límite de ajuste.
- El contador de páginas se calcula ahora a partir de la altura acumulada de las líneas y del espacio útil de la página. Es un cálculo de paginación visual; todavía no representa una separación física de páginas dibujadas.
- Se aumentó el tamaño del título y fecha/hora del documento para igualarlo al de la batería y el reloj; se amplió ligeramente la tipografía de palabras, caracteres y páginas en la barra inferior; se redujo la tipografía de la barra espaciadora.
- Commits de código: `2c08beebd6a9a04a4e9645720bad0574bdfa0592`, `cf210c8bdc8e823d284db59e0c3647836da245ec`, `9de63286dee9fb7400119a1c29e381d59b0e5d25`, `5e9aaab78d92b2c011ed043e79b2fb279dbc37fa`, `7f0e95f32e3bc9454eb4024b40c178a1a0a3f3a3` y `b87a8bcbcc9598fd2881ccd5a995e88dde08c2c8`.
- Se cambió `.github/workflows/build.yml` para que las compilaciones sólo se ejecuten mediante `workflow_dispatch`, es decir, cuando el usuario las solicite manualmente. Commit: `cc2b0c7582756fc34590660ff6bbd4ee1c735903`.
- Incidencia de CI: el workflow anterior tenía un disparador automático para cada push. Por eso GitHub inició automáticamente las ejecuciones 86, 87 y 88 durante los commits de código, sin que el usuario hubiera solicitado una compilación. Las tres terminaron correctamente (86: `2c08beeb`, 87: `cf210c8`, 88: `9de6328`). Ninguna de esas ejecuciones corresponde al último código, actualmente en `b87a8bcb`. El disparador automático ya fue retirado para evitar que vuelva a ocurrir.
- Estado de validación: el código quedó registrado en la rama de desarrollo. La revisión del repositorio no sustituye una compilación de la última revisión ni una prueba física en Nintendo 3DS. Ambas quedan pendientes de autorización/validación.


## Ajustes de 3D Slider, menú y repetición física (30-11-2026)

- Se corrigió la referencia del 3D Slider: al ocultarse el indicador por inactividad, ya no se reajustan el punto ni el tamaño de anclaje. Así, una misma sesión de movimiento puede recorrer desde el tamaño de partida hasta 48 pt y volver hasta 8 pt sin que el máximo alcanzado se convierta en un nuevo límite inferior. El indicador sigue ocultándose tras dos segundos.
- El calderón que aparece en el documento reutiliza ahora el glifo tipográfico Unicode ¶, con el mismo estilo tipográfico que el botón de la barra, en lugar del dibujo geométrico independiente.
- El menú de inicio aprovecha más altura de la pantalla inferior: panel ampliado, filas más altas, texto algo mayor y centrado horizontalmente. Se actualizaron también las zonas táctiles para que coincidan con las nuevas filas; se mantiene la selección táctil de dos toques y la respiración verde.
- La cruceta física arriba/abajo repite su acción al mantenerse presionada, tanto en el editor como al recorrer el menú, el explorador de archivos y el diálogo de confirmación. El botón físico Enter (R en la distribución actual) también repite la inserción de salto según el modificador activo. El Enter táctil (tecla virtual 104) conserva intacto su mecanismo de repetición existente.
- Archivo de código: source/editor.cpp. No se modificó main ni .github/workflows/build.yml; el workflow continúa limitado a ejecución manual. No se inició compilación ni se realizaron pruebas en hardware. Cambios pendientes de validar mediante una build autorizada y prueba en Nintendo 3DS.


## Selector de tamaño: cursor y selección mixta (30-11-2026)

- El selector del menú de formato muestra ahora el tamaño del carácter situado bajo el cursor, en lugar de utilizar siempre el tamaño global de escritura.
- Cuando hay una selección, se examinan los tamaños de sus caracteres. Si son distintos, el selector muestra «Varios tamaños»; si son uniformes, muestra ese tamaño.
- Los botones «+» y «−» siguen aplicándose a toda la selección. Al modificarla, los caracteres que no tenían una entrada explícita de estilo heredan primero el estilo de escritura efectivo, evitando que se conviertan accidentalmente al estilo predeterminado.
- Archivo de código: `source/editor.cpp`. Commit: `0a5c0f89ff4fef0339df28e4b3d277e59f1ad091`.
- La compilación fue solicitada expresamente por el usuario. El workflow está configurado sólo para `workflow_dispatch`; en las herramientas GitHub disponibles en esta sesión no existe una acción para iniciar ese despacho manual. Por tanto, el cambio está guardado, pero la compilación y sus artefactos aún no están confirmados. La prueba en Nintendo 3DS también queda pendiente.


## Legibilidad de confirmaciones y barra superior (30-11-2026)

- Se aumentó y centró horizontalmente el título «CONFIRMAR»; también se aumentó y centró el mensaje de advertencia y la pregunta «¿Quieres proceder?».
- Se amplió la tipografía de los botones «Sí» y «No», manteniendo sus dimensiones, colores, selección por cruceta/stylus y animación de respiración.
- Se aumentó y centró la glosa «A: confirmar  B: cancelar».
- La barra superior de información pasó de 12 a 16 px de alto. Se aumentó la tipografía de batería, nombre/fecha del documento y reloj a escala 0.34, en línea con la escala de la barra inferior. La barra inferior no fue modificada.
- Se añadió un auxiliar de dibujo centrado para alinear los textos de forma precisa.
- Archivo de código: `source/editor.cpp`. Commit: `bce8f77b14b3575927fc3d10ecd80a90e8c481b0`.
- Cambios realizados exclusivamente en `work/diagnostico-inicial`; `main` permanece intacta. No se inició compilación ni se ejecutaron pruebas en hardware. La compilación y validación física quedan pendientes de autorización expresa.


## Ajustes de legibilidad, cursor y slider 3D (2026-11-30)

- Rama de trabajo: `work/diagnostico-inicial`. No se modifica `main`.
- Ventana CONFIRMAR: se amplían las fuentes del título, advertencia, pregunta, botones «Sí»/«No» y glosa inferior. Se compacta la distribución vertical para acercar la advertencia al título y subir los botones; se actualizan las zonas táctiles a la nueva posición.
- Menú de inicio: se eleva el banner, se agrandan las filas y la tipografía, y todas las opciones se muestran en mayúsculas. Se reajustan las zonas táctiles de filas y cierre.
- Indicador del 3D Slider: se baja a una posición más próxima a la altura física del control. El temporizador solo se reinicia ante movimiento físico real, por lo que el indicador no reaparece espontáneamente después de ocultarse. Abrir menús continúa ocultándolo.
- Slider: el recorrido físico completo se normaliza directamente a 8–48 pt, sin depender del tamaño ni de la posición inicial. Se amplía la lista de stops a 8, 9, 10, 11, 12, 14, 16, 18, 20, 24, 28, 36 y 48 pt.
- Cursor: se mantiene visible durante un breve intervalo después de cada movimiento de cruceta y se limita su altura al espacio disponible en la página para evitar que desaparezca por clipping.
- Repetición vertical: arriba/abajo ahora utilizan estado y temporizador propios, independientes de izquierda/derecha, con retardo inicial de 350 ms y repetición cada 65 ms.
- Archivo modificado: `source/editor.cpp`. Este registro se actualiza en el commit siguiente.
- Compilación: autorizada por el usuario. Pendiente de resultado de GitHub Actions; no declarar la compilación exitosa hasta verificar el run y sus artefactos.
- Prueba en consola/emulador: pendiente; la compilación por sí sola no valida el comportamiento visual ni la navegación en hardware.


## Navegación L/ZL, listas y ajustes de interfaz (30-11-2026)

- Se implementó el mapa de navegación solicitado: cruceta sola mueve por carácter o línea visual; L + izquierda/derecha mueve por palabra; L + arriba/abajo recorre inicios/finales de párrafo; ZL + arriba/abajo navega por comienzos de páginas visuales; ZL + izquierda/derecha salta una sola vez al inicio/final de la línea visual. Las acciones repetibles comparten un retardo inicial de 350 ms y repetición de 65 ms. ZL + izquierda/derecha no se repite.
- Se corrigió la navegación por párrafos para que, una vez alcanzado un límite, las repeticiones continúen al párrafo anterior/siguiente.
- La lista numerada ahora asigna números consecutivos al aplicar el estilo a varios párrafos seleccionados. Enter continúa la numeración; Enter sobre un elemento vacío elimina el marcador y sale de la lista. Se corrigió la detección de prefijos UTF-8 para viñetas y guiones y la detección de números de más de un dígito. Los marcadores siguen almacenados como texto del documento, por lo que se conservan en el flujo RTF actual.
- El formato de escritura se sincroniza al mover el cursor: usa el estilo del carácter bajo el cursor o, en un límite sin estilo propio, el del carácter anterior.
- El 3D Slider cuantiza sus trece tamaños en posiciones físicas equidistantes. El indicador pasó de 28 a 42 px (150 %) y se reposicionó a x=358, y=132.
- En la ventana CONFIRMAR, los botones Sí/No pasaron a 72×35 px (75 % del tamaño anterior), con textos centrados y zonas táctiles reajustadas. Se amplió la advertencia y se reforzó visualmente el título mediante doble trazado.
- Archivo modificado: `source/editor.cpp`. Commit de implementación: `b8b5a72ae8b43f041a0e882e0b3e1023b42290c7`.
- Estado de validación: el código quedó registrado en `work/diagnostico-inicial`; no se ha validado aún el comportamiento en una Nintendo 3DS real. La compilación debe verificarse en GitHub Actions y no sustituye la prueba física.


- Refinamiento posterior de listas: al insertar o eliminar contenido, las listas numeradas contiguas se normalizan nuevamente desde 1 y conservan la secuencia; al insertar Enter en una lista, los elementos posteriores también se renumeran. Se preservan los estilos de párrafo y de caracteres al cambiar la longitud de los prefijos.
- Ajuste final del indicador: su coordenada vertical quedó en y=120, en el límite entre el primer y segundo cuarto de la zona inferior.
- Commits posteriores de código: `19e64629e3dca1653778772550bbe3a112f161ee` y `35ea67167ef84d081c1aca4f30f615988636518a` (refinamiento del renumerado y preservación de metadatos), y `14803a52e463e927d8822e5b8263b4a38d7f2b82` (renumeración automática después de ediciones).
- GitHub Actions ha iniciado compilaciones automáticas por los pushes a la rama. La validación definitiva corresponde al run asociado al último commit; no se considerará compilado hasta que ese run termine correctamente y publique el artefacto.

- Se amplió la renumeración automática: después de las modificaciones del documento, los grupos numerados contiguos vuelven a numerarse desde 1, y se ajustan los índices de estilos y metadatos de párrafo cuando cambia la longitud de un marcador.
- Se afinó la herencia tipográfica en límites: cuando el cursor está justo antes de un espacio, toma el estilo del carácter anterior; al entrar en la palabra siguiente, toma el estilo de esa palabra.
- Último commit de código: `4344c6d80ff5a986f1dfd3a6b0fd428edca80f06`. La compilación definitiva debe corresponder a este SHA o a uno posterior que sólo actualice documentación.


### Compilación final de navegación y listas (01-12-2026)

- GitHub Actions run #98: `46546024639`, estado `completed`, conclusión `success`.
- SHA exacto compilado: `4344c6d80ff5a986f1dfd3a6b0fd428edca80f06`.
- Todas las etapas finalizaron correctamente, incluidas «Compilar Laura», «Comprobar archivos compilados», «Generar identificación de compilación» y «Publicar archivos compilados».
- Artefacto: `Laura-Nintendo-3DS-98-4344c6d80ff5a986f1dfd3a6b0fd428edca80f06`, ID `15439156188`, tamaño 2.718.445 bytes. Incluye `Laura.3dsx`, `Laura.smdh`, `Laura.elf` y `LAURA_BUILD_INFO.txt`.
- La rama de desarrollo quedó en el commit documental `80f8b565694705fdba0cebbc77b68bc5eed40ef8`; el código compilado corresponde al commit inmediatamente anterior indicado arriba.
- Verificación de ramas: `main` permanece en `b6217f1af896a473fea7ac987c4551fa55366407`; no se modificó. El desarrollo sigue en `work/diagnostico-inicial`.
- Pendiente de validación funcional: probar en Nintendo 3DS real la navegación completa, listas numeradas, herencia tipográfica, indicador y ventana de confirmación. La compilación exitosa confirma que el código construye, no que todos esos comportamientos estén ya validados en hardware.



## Correcciones de cursor, navegación y menú (01-12-2026)

- Se corrigió la asignación del cursor a una línea visual en los límites de párrafo y de ajuste de texto. Antes, una posición justo antes de un salto de línea podía quedar sin línea asociada y el cursor terminaba dibujándose en una posición incorrecta o fuera de la zona visible.
- La navegación vertical conserva la columna de caracteres al subir o bajar entre líneas visuales adyacentes. La corrección de pertenencia a línea también se aplica a los movimientos horizontales y a los saltos al inicio/final de línea, sin cambiar las funciones acordadas para L y ZL.
- Se reforzó el dibujo del cursor para que sólo dependa de una posición vertical válida dentro del área de página y se reinicia su ciclo de parpadeo después de cambiar el tamaño de fuente. Al cambiar tamaño mediante el menú o el 3D Slider se invalida la columna vertical memorizada, se reconstruyen las líneas y se actualiza el scroll sin alterar el índice lógico del cursor.
- El estilo rotativo de listas ahora actúa sobre el párrafo que contiene el cursor cuando no existe selección. Si hay selección, sigue aplicándose a todos los párrafos comprendidos en ella. Se conserva el comportamiento previo de viñetas, guiones, numeración y continuidad.
- Los textos «Sí» y «No» se dibujan centrados horizontal y verticalmente dentro de sus respectivos botones de confirmación, usando las dimensiones reales del texto.
- Se agregó «AJUSTES» debajo de «MANUAL DEL USUARIO» en el menú de inicio. La nueva opción queda como entrada reservada para la futura configuración de idioma; por ahora muestra el aviso de opción no disponible, igual que «ACERCA DE». Se redistribuyeron las ocho filas, sus zonas táctiles y la navegación con cruceta. «SALIR DEL PROGRAMA» conserva su diálogo de confirmación.
- El indicador del 3D Slider conserva su tamaño de 42 px y se baja de y=120 a y=138 para acercarlo al centro vertical del control.
- Archivos modificados: `source/editor.cpp` y `ESTADO_LAURA.md`. Rama: `work/diagnostico-inicial`. No se modifica `main`.
- Commit de código: `16d6664e807c934d3c336111b654e3188aee00f9`.
- La compilación de este nuevo estado y la prueba física en Nintendo 3DS quedan pendientes de verificación. Una compilación exitosa no sustituye la prueba funcional en la consola.


### Compilación de correcciones de cursor y menú (01-12-2026)

- GitHub Actions run #100: `46548343393`, estado `completed`, conclusión `success`.
- SHA exacto compilado: `3dec383050197eacffa567fa049931ed9ae395e9`. Este commit contiene la documentación añadida después del commit de código `16d6664e807c934d3c336111b654e3188aee00f9`; el código fuente compilado corresponde a ese cambio.
- Finalizaron correctamente las etapas de identificación de versión, comprobación de entorno, estructura, diagnóstico de `hidKeysDown`, compilación, comprobación de archivos y publicación del artefacto.
- Artefacto: `Laura-Nintendo-3DS-100-3dec383050197eacffa567fa049931ed9ae395e9`, ID `15438799480`, tamaño 2.723.613 bytes. SHA-256 del ZIP: `8da6636db812e63d97d3f0511d086b087d23315ec7dde0b5a2bff6307796796c`.
- Descarga: https://api.github.com/repos/fabianquilpue/Laura_WordProcessor_3DS/actions/artifacts/15438799480/zip
- Verificación posterior: `main` continúa en `b6217f1af896a473fea7ac987c4551fa55366407`; no se modificó. La rama de desarrollo contiene los cambios en `work/diagnostico-inicial`.
- La compilación confirma que el proyecto construye y publica los archivos de Nintendo 3DS. La navegación, el cursor, la aplicación de listas y los cambios visuales todavía requieren la prueba del usuario en la consola real.


## Manual rediseñado, guardado nativo y correcciones de interfaz (01-12-2026)

- Se reemplazó la página gráfica inferior del manual por contenido tipográfico dibujado en el programa. El título «MANUAL DEL USUARIO» conserva la franja verde redondeada; el texto aplica negrita, cursiva, subrayado, verde musgo y naranja en los términos especificados.
- La pantalla superior carga únicamente `assets/manual/diagram_es.png`, recurso de mayor resolución subido por el usuario. Se añadió desplazamiento horizontal y vertical con Circle Pad, limitado al tamaño visible de la imagen y manteniendo la escala de presentación.
- Se retiraron del flujo del manual las banderas, el selector y el cambio de idioma. No se implementa el menú en inglés ni el selector LANGUAGE/IDIOMA; el menú permanece en español.
- El botón Abrir conserva el explorador limitado a `sdmc:/3ds/Laura`. Guardar conserva el nombre actual o genera automáticamente un nombre `Documento_...` si aún no existe. Guardar como utiliza `swkbdInputText` (teclado nativo de 3DS), muestra el nombre en la pantalla superior y pide confirmación Sí/No en la inferior; No vuelve a solicitar el nombre.
- Se cambió el título SMDH de Homebrew Launcher a «Procesador de textos para Nintendo 3DS». La descripción interna mantiene la referencia a «minimalista».
- El indicador del cursor se dibuja ahora por delante de los glifos para que no quede oculto cuando está sobre una letra. Los indicadores N/K/S consultan el estado de escritura actualizado inmediatamente.
- Se elevó el título del menú de inicio, se amplió el paso vertical entre filas y se aumentó ligeramente la fuente. Se ajustaron las zonas táctiles correspondientes.
- Archivos modificados: `source/editor.cpp`, `Makefile` y `ESTADO_LAURA.md`. Rama: `work/diagnostico-inicial`; `main` no se modifica.
- Build #106 (run ID `46553958891`) completado con éxito sobre el commit `fff749ce9a89be1da8ea6ca5850cd62d5e3ec36a`. Se generaron y verificaron `Laura.3dsx`, `Laura.smdh` y `Laura.elf`.
- Artefacto: `Laura-Nintendo-3DS-106-fff749ce9a89be1da8ea6ca5850cd62d5e3ec36a`, ID `15442038438`, 2.770.389 bytes. SHA-256 del ZIP: `c6680f134c8dec1e61e4f0a2a10c6c0b4e0e7b4f00d047bc6dada164767501c3`. Expira el 01-03-2027.
- La compilación no sustituye la validación funcional en una Nintendo 3DS real; queda pendiente la prueba del usuario. `main` permanece intacta.


## Compatibilidad del diagrama de alta resolución (01-12-2026)

- La primera compilación de prueba del recurso nuevo alcanzó la conversión T3X y falló porque la imagen supera el límite de anchura admitido por tex3ds (1024 px). No fue un error de C++.
- Se añadió una etapa de preprocesamiento que reduce proporcionalmente el diagrama a un máximo de 1024×1024 sin recortarlo, antes de convertirlo a T3X. La imagen se presenta a escala 0,75 y sigue siendo desplazable con Circle Pad.
- Se agregó la comprobación/instalación de ImageMagick en el entorno de compilación y una validación de existencia del recurso en el workflow.
- El nuevo build debe confirmar la conversión y compilación completas.

- Se solicita una nueva compilación después del preprocesamiento del diagrama; el siguiente run debe corresponder al commit posterior a `480f96d0abc97d0ffe0fdca1d97971a30e66c566`.


## Correcciones de interfaz y selector de idioma (30-11-2026)

- Se ajustó la X de cierre del manual para que quede dentro y centrada verticalmente en el banner verde de la pantalla inferior; la zona táctil se movió a la nueva posición.
- Se aumentó la tipografía del cuerpo del manual de escala 0,29 a 0,36, con mayor interlineado y subrayados reajustados.
- La confirmación «¿ESTÁ CORRECTO?» de Guardar como utiliza ahora el mismo marco a pantalla completa, panel, botones Sí/No, selección y glosa inferior que la ventana «CONFIRMAR». Se alinearon sus zonas táctiles.
- El explorador «ABRIR DOCUMENTO» dibuja un fondo completamente opaco que cubre la pantalla inferior, ocultando el menú de inicio.
- «AJUSTES» se sustituyó por el selector alternante «LANGUAGE» / «IDIOMA». El estado inicial muestra el menú en inglés; al activarlo cambia al español y viceversa. Se traducen el título y las ocho opciones, sin alterar las funciones de las demás entradas.
- Se exportan explícitamente APP_TITLE, APP_DESCRIPTION y APP_AUTHOR desde el Makefile para que el sub-make que genera el SMDH reciba los metadatos. El título de Homebrew Launcher queda fijado como «Procesador de textos para Nintendo 3DS»; «minimalista» permanece únicamente en la descripción.
- Rama de trabajo: work/diagnostico-inicial. No se modifica main.
- Archivos modificados: source/editor.cpp, Makefile y ESTADO_LAURA.md.
- Compilación y prueba en Nintendo 3DS pendientes; el resultado visual no se considera validado hasta probarlo en consola.


## Navegación del diagrama del manual con cruceta (01-12-2026)

- Se añadió navegación del diagrama de la pantalla superior mediante la cruceta: cada pulsación desplaza la imagen y mantener una dirección repite el movimiento. Se conserva el control analógico del Circle Pad.
- Se actualizó la instrucción de la pantalla inferior a: «Para consultar todas las funciones del programa, muévete en cualquier dirección para navegar el diagrama superior».
- Rama: work/diagnostico-inicial. main no se modifica.
- Compilación y validación en consola pendientes.


## C-Stick y verificación estricta del título SMDH (01-12-2026)

- Se añadió el C-Stick como control analógico adicional para desplazar el diagrama del manual. Circle Pad y cruceta se mantienen; el C-Stick no se menciona en el texto del manual.
- La invocación recursiva de Makefile entrega APP_TITLE, APP_DESCRIPTION y APP_AUTHOR explícitamente como variables de línea de comandos al sub-make que genera el SMDH, evitando que una definición posterior las reemplace silenciosamente.
- El workflow comprueba el campo de título del archivo Laura.smdh después de compilar. El build falla si el título no es exactamente «Procesador de textos para Nintendo 3DS»; ya no basta con que el archivo SMDH exista.
- Se trabaja sobre work/diagnostico-inicial; main permanece intacta.
- Pendiente: compilación del nuevo commit y validación visual en la consola.

- Ajuste de la validación: el lector del workflow considera la cabecera SMDH de 8 bytes antes del primer bloque de títulos, para comprobar el campo correcto y evitar falsos fallos.


## Corrección final de metadatos Homebrew Launcher y verificador (01-12-2026)

- La compilación del programa del build 112 terminó correctamente; falló solo la comprobación posterior de metadatos.
- El registro de smdhtool mostró que el título era «Procesador de textos para Nintendo 3DS», pero la descripción aún contenía «minimalista». Se reemplazó también la descripción por «Procesador de textos para Nintendo 3DS».
- El verificador ahora elimina los terminadores UTF-16 nulos y valida tanto título como descripción en el SMDH generado.
- El C-Stick se mantiene en el código de navegación del manual.
- Rama de trabajo: work/diagnostico-inicial. main permanece intacta.


## Diagnóstico del build 113 y corrección del verificador SMDH (01-12-2026)

- GitHub Actions run #113 (ID `46558145218`) compiló correctamente `Laura.elf`, `Laura.3dsx` y `Laura.smdh` para el commit `f0a2c36007ef71f063231ef569b7a48a0749b4f0`.
- Falló únicamente el paso posterior de comprobación: el script usaba `.rstrip("\\x00")`, que busca una secuencia literal de caracteres en vez de eliminar el carácter nulo U+0000 al final de los campos UTF-16. Los metadatos generados por `smdhtool` mostraban correctamente el título y la descripción «Procesador de textos para Nintendo 3DS».
- Se corrigió el verificador para usar `.rstrip(chr(0))`, evitando la ambigüedad de escape en el bloque YAML/Python.
- Commit de corrección del workflow: `286c69a6df7eb70e655fb6e17ef02cabe45f19e3`. El push a la rama `work/diagnostico-inicial` debe iniciar una nueva ejecución automática.
- No se modificó código C++ ni assets en esta corrección. Las advertencias de compilación sobre secuenciación de incrementos en `decodeRtfCodepoint`, tipos enumerados en una expresión condicional y una función no utilizada no provocaron el fallo; quedan registradas para una revisión posterior.
- `main` permanece intacta. El nuevo build debe confirmar la validación SMDH y publicar los artefactos antes de considerarse exitoso.


## Manual bilingüe, listas, guardado y ajustes visuales (01-12-2026)

- El manual de usuario ahora tiene dos páginas en la pantalla inferior, con texto ampliado (escala 0,46), navegación «Siguiente»/«Anterior» y su traducción al inglés. El diagrama superior permanece temporalmente en español, incluso con el menú en inglés.
- La X roja del manual se centró verticalmente con el banner. Los botones inferiores responden al tacto; A avanza y Y retrocede. B mantiene el cierre del manual.
- El selector de idioma del menú muestra el idioma alternativo: «IDIOMA» cuando el menú está en inglés y «LANGUAGE» cuando está en español.
- El selector de listas ahora rota por cuatro estados: viñetas, numeración, guiones y «Ninguna». La opción «Ninguna» retira los prefijos sin añadir un salto. También se corrigió el orden inicial de la numeración para que una selección de varios párrafos comience en 1 y avance progresivamente.
- Enter crea el siguiente elemento de una lista automáticamente. Shift+Enter crea un párrafo sin prefijo y termina la lista. El salto de página también cierra el párrafo de lista para que el texto posterior no herede la viñeta.
- El guardado sobre un documento existente reemplaza el archivo de forma protegida mediante un temporal y una copia de respaldo, con restauración si falla el reemplazo. Guardar en un documento sin ruta abre «Guardar como» en vez de generar un nombre automático.
- Se extendió hacia abajo el fondo de color de los caracteres para cubrir mejor los descendentes sin modificar el tamaño ni la posición del texto.
- El nombre del archivo en la pantalla superior de «Guardar como» usa una fuente considerablemente mayor, ajustada al ancho disponible.
- El indicador textual de batería se sustituyó por un icono negro con porcentaje blanco consultado dinámicamente mediante PTMU.
- Archivos modificados: `source/editor.cpp` y `ESTADO_LAURA.md`. Rama: `work/diagnostico-inicial`.
- Commits de código: `3374b9c0e3e38ecf04e2bd67a8a42382a0426bc8` y `edf1cefcace1c1a60d8e1edd7e308c379445e5e5`.
- Build 114 (run ID `46558929839`) finalizó correctamente para el commit anterior `286c69a6df7eb70e655fb6e17ef02cabe45f19e3`, antes de estos cambios de código. La compilación de esta nueva versión queda pendiente de su propio run.
- `main` permanece intacta en `b6217f1af896a473fea7ac987c4551fa55366407`. La compilación futura no sustituye la validación funcional en una Nintendo 3DS real.


## Corrección del título en Homebrew Launcher (01-12-2026)

- Se identificó el origen exacto del error: en el bloque «Metadatos» del `Makefile`, `APP_TITLE` y `APP_DESCRIPTION` tenían el mismo texto descriptivo.
- Se corrigió `APP_TITLE := Laura`. Se conserva `APP_DESCRIPTION := Procesador de textos para Nintendo 3DS` y `APP_AUTHOR` no se modifica.
- El flujo `.github/workflows/build.yml` ahora verifica los dos campos de manera independiente: título esperado `Laura`, descripción esperada `Procesador de textos para Nintendo 3DS`. Así, una compilación no podrá aprobar si vuelve a confundirse el título visible con la descripción.
- Commits: `a80aa4250b7d1a4171ca5d9c6f5202d2e85bc2c0` (Makefile) y `13045d4a4cba55420e0fa5a46263103dd3b5b80c` (verificador).
- La compilación automática de esta corrección se ejecuta en `work/diagnostico-inicial`; no se modifica `main`.


## Cambios posteriores — interfaz, listas y navegación (30-11-2026)
- El título SMDH de Homebrew Launcher se mantiene como `Laura`; la descripción queda separada como `Procesador de textos para Nintendo 3DS` en el Makefile.
- El menú de inicio inicia siempre en castellano.
- Indicador de batería compacto: carcasa blanca, contorno negro, nivel de carga gris y porcentaje pequeño al costado.
- Explorador de documentos rediseñado con tipografía mayor y banner coherente con los menús. Al seleccionar un RTF aparece una confirmación modal con el nombre completo y opciones Sí/No; abrir requiere confirmar.
- Listas numeradas desactivadas temporalmente. El selector rota entre puntos, guiones y ninguna.
- Enter crea el siguiente elemento con la viñeta actual; L+Enter crea un nuevo párrafo sin viñeta. Las viñetas se aplican por párrafo/línea lógica, no por los renglones visuales generados por ajuste automático.
- Al mostrar marcas de formato, el calderón identifica el salto de párrafo y la flecha curva identifica el salto de línea manual.
- Se ajustó el cálculo de fin de línea para recalcular el desplazamiento y mantener visible el cursor después de ZL+Derecha. Requiere validación en la consola.
- La compilación de esta revisión debe verificarse en GitHub Actions antes de distribuir el artefacto; no equivale a una prueba funcional en hardware.


## Correcciones de búsqueda y navegación del manual (2026-12-01)

- Se conserva el indicador de batería con cifra negra dentro de la carcasa; la corrección ya estaba en el código de la rama de trabajo y se incluye en la compilación siguiente.
- Buscar y reemplazar: al abrir el panel, la búsqueda parte desde la posición actual del cursor; «Siguiente» y R continúan desde después de la coincidencia anterior y envuelven al inicio al alcanzar el final, en lugar de reiniciar siempre en la primera coincidencia.
- Al editar el texto de búsqueda con el teclado virtual se invalida la coincidencia anterior y se reinicia el punto de búsqueda desde el cursor del documento.
- Se añade un control táctil de cierre (X roja) al panel inferior de Buscar y reemplazar, manteniendo B como cierre físico.
- Manual: A y el botón táctil «Siguiente» avanzan de la página 1 a la 2; Y y el botón táctil «Anterior» regresan. Cada cambio de página utiliza la transición de aparición existente. B y la X roja siguen cerrando el manual. El desplazamiento del diagrama superior mediante cruceta, Circle Pad y C-Stick permanece independiente.
- CI: compilación correcta en GitHub Actions, build 163 (run `46582791046`), commit de código `3b4c68b84367dd52d45e3f2969e7e47f6ad82025`; se generaron `Laura.3dsx`, `Laura.smdh`, `Laura.elf` y `LAURA_BUILD_INFO.txt`. Pendiente únicamente la prueba de interacción en una Nintendo 3DS real.


## Acerca de, licencia y protocolo de búsqueda (01-12-2026)

- «Acerca de Laura» conserva dos páginas y presenta en la primera el origen del proyecto en la fascinación por las máquinas de escribir y la inspiración del nombre en la tradición de dedicar algunos modelos a hijas y descendientes.
- La segunda página incorpora la autoría, el reconocimiento de la ayuda de ChatGPT y la licencia Creative Commons Atribución-NoComercial 4.0 Internacional (CC BY-NC 4.0). Se retiró el texto «Cada historia comienza con una primera palabra» y se unificó la familia tipográfica de los párrafos.
- Se reemplazó la licencia CC0 1.0 del repositorio por CC BY-NC 4.0, ya que CC0 permitía expresamente usos comerciales y era incompatible con la restricción solicitada.
- Buscar y reemplazar se presenta como panel modal exclusivamente en la pantalla inferior. La pantalla superior conserva el documento y el resaltado amarillo de coincidencias, ahora en un tono limón más visible.
- Los campos de búsqueda y reemplazo abren el teclado virtual del sistema Nintendo 3DS al tocarlos. La X roja es un control táctil; B cierra mediante botón físico. L+X continúa siendo el atajo físico para abrir/cerrar y no se anuncia en pantalla.
- El manual ya no desvanece la pantalla al avanzar o retroceder de página; el desvanecimiento se conserva al entrar y salir.
- El porcentaje de batería aumenta de tamaño y se dibuja dos veces con un leve desplazamiento para dar mayor grosor, conservando el color negro dentro del icono.
- Rama de trabajo: `work/diagnostico-inicial`. `main` no se modifica. La compilación de esta revisión queda pendiente de GitHub Actions y la interacción debe probarse posteriormente en una Nintendo 3DS real.

- Ajuste adicional: la pantalla superior de «Acerca de Laura» reutiliza el mismo recurso gráfico de bienvenida y replica el logotipo, «Laura v1.0» y las descripciones en castellano e inglés.
- El marco del protocolo Buscar y reemplazar se igualó al de los diálogos de confirmación, con contorno verde musgo y panel interior claro.


## Licencia personalizada y sección «Acerca de» ampliada (01-12-2026)

- Se reemplazó el contenido anterior CC BY-NC 4.0 del archivo raíz `LICENSE` por la licencia personalizada de Laura: permite redistribuir copias íntegras y sin modificaciones, y permite estudiar/modificar el código únicamente para uso personal y privado. Prohíbe distribuir versiones modificadas y cualquier uso comercial.
- Se añadió `LICENSE.RTF` en la raíz del repositorio como copia formateada y abrible de la misma licencia. El archivo `LICENSE` permanece en texto plano para que GitHub y las herramientas del repositorio puedan mostrarlo directamente.
- «Acerca de Laura» se amplió de dos a tres páginas, con contenido equivalente en castellano e inglés: (1) inspiración y origen del nombre; (2) carácter independiente/no lucrativo, autoría y crédito de ChatGPT; (3) resumen de permisos, restricciones y referencia al archivo LICENSE.
- La navegación de «Acerca de» ahora muestra «Siguiente» en la primera página, «Anterior» y «Siguiente» en la página intermedia, y «Anterior» en la última. Los controles táctiles están separados y A/Y permiten avanzar/retroceder respectivamente.
- Archivos modificados: `source/editor.cpp`, `LICENSE`, `LICENSE.RTF` y este registro.
- Rama: `work/diagnostico-inicial`. No se modifica `main`.
- No se ha ejecutado una compilación de GitHub Actions para este cambio. La navegación y el ajuste visual requieren además validación en una Nintendo 3DS real.

- Aclaración legal posterior: se precisó en ambos formatos que cualquier autorización adicional no puede levantar la prohibición absoluta de uso comercial.

## Licencia bilingüe y copia local automática (2026-12-01)

- `LICENSE.RTF` del repositorio contiene ahora la licencia completa en castellano seguida de su versión completa en inglés, dentro de un único documento RTF.
- `LICENSE` (texto plano en la raíz) se actualiza con el mismo orden e idiomas: castellano primero, inglés después.
- Al inicializar el editor, Laura comprueba/crea `sdmc:/3ds/Laura` y genera allí `LICENSE.RTF` si todavía no existe. No sobrescribe una copia ya presente.
- El explorador de documentos reconoce extensiones RTF sin distinguir mayúsculas y minúsculas, por lo que `LICENSE.RTF` aparece entre los documentos disponibles para abrir.
- La generación local escribe el RTF completo en una sola operación y elimina un archivo incompleto si ocurre un error de escritura.
- Archivos modificados: `LICENSE`, `LICENSE.RTF`, `source/editor.cpp` y este registro. Todo el trabajo se mantiene en `work/diagnostico-inicial`; `main` no se modifica.
- Pendiente: compilar mediante GitHub Actions y comprobar en una Nintendo 3DS que el archivo se cree al iniciar y pueda abrirse desde el explorador.


## Correcciones de RTF, explorador y protección de LICENSE.RTF (2026-12-01)

- Importación RTF: el analizador registra la alineación, sangría y espaciado de párrafo en la posición lógica donde aparecen los controles `\\pard`, `\\ql`, `\\qc`, `\\qr`, `\\qj`, `\\li` y `\\sl`. Esto conserva también el formato del primer párrafo y evita depender exclusivamente del estado que se registra después de `\\par`.
- Marcas de formato: se eliminó el segundo dibujo que repetía el calderón/flecha al comienzo de la línea visual vacía posterior a un salto final. El salto de párrafo `\\n` sigue mostrando `¶`; el salto de línea manual `\\v` muestra `↵`.
- Explorador: ahora se cubren ambas pantallas con vistas opacas mientras «Abrir documento» o «Guardar como» está activo. La pantalla superior muestra el nombre seleccionado y la indicación de que la lista se maneja desde la pantalla inferior; ya no queda visible el documento/editor por detrás.
- `LICENSE.RTF` local se regenera al iniciar Laura, incluso si ya existía, para restaurar siempre el texto bilingüe original. El archivo raíz `LICENSE` del repositorio no se elimina ni se modifica al cerrar Laura.
- La aplicación impide guardar sobre cualquier archivo cuyo nombre sea `LICENSE.RTF` (sin distinguir mayúsculas/minúsculas). Si se abre y edita la licencia, esos cambios no se guardan automáticamente ni se incluyen en la recuperación de sesión; se puede usar «Guardar como» para crear otro documento.
- Al cerrar normalmente, Laura elimina `sdmc:/3ds/Laura/LICENSE.RTF`; también se intenta eliminar durante la finalización del editor. En el siguiente inicio se vuelve a generar. Esto protege el archivo frente a modificaciones desde la interfaz de Laura, pero no constituye protección criptográfica frente a la edición directa de la tarjeta SD.
- El idioma inicial continúa siendo castellano cuando no existe una preferencia guardada; si la persona usuaria seleccionó explícitamente inglés, Laura conserva esa elección.
- Archivos modificados en esta intervención: `source/editor.cpp` y `ESTADO_LAURA.md`. La licencia raíz y su versión RTF del repositorio ya contienen castellano seguido de inglés.
- Rama: `work/diagnostico-inicial`. No se modifica `main`.
- No se ejecutó compilación de GitHub Actions ni pruebas en consola. La compilación queda pendiente de autorización expresa y los cambios requieren validación en una Nintendo 3DS real.


- Refinamiento del explorador: mientras está abierto, la pantalla superior ya no dibuja la página, el texto ni la barra informativa del editor; el explorador sustituye por completo esa vista. Esto evita que elementos del documento puedan transparentarse por el orden de profundidad de Citro2D.

- Se corrigió además la entrada física de Shift+Enter: ahora llama a `insertLineBreak()` e inserta `\\v` (salto manual de línea), en vez de insertar `\\n` (salto de párrafo). Así, las marcas `↵` y `¶` corresponden a separadores distintos también al escribir, no solo al importar RTF.


## Corrección de Enter, salto de párrafo y salto de página (2026-12-01)

- Se unificó el comportamiento del teclado físico y el teclado en pantalla:
  - Enter: salto manual de línea (`\\v`), conserva el párrafo y muestra `↵` con las marcas activadas.
  - L + Enter: salto de párrafo (`\\n`), muestra `¶` con las marcas activadas.
  - ZL + Enter: salto de página (`\\f`), muestra `⇩` con las marcas activadas.
- El salto de página ahora es un separador propio y no se implementa como la combinación de salto de párrafo más salto de página. La exportación RTF ya traduce `\\f` a `\\page`.
- Las funciones que determinan el inicio y el final de un párrafo reconocen tanto `\\n` como `\\f`, para que el contenido posterior a un salto de página constituya un párrafo nuevo y pueda tener formato independiente.
- En el teclado en pantalla se conserva la lógica de lista: L+Enter termina el elemento/lista actual en vez de continuar automáticamente la viñeta.
- No se ha solicitado ni ejecutado una compilación manual ni se han realizado pruebas en hardware. Los commits pueden activar los flujos automáticos de GitHub Actions.
- Rama: `work/diagnostico-inicial`; `main` no se modifica.


## Continuidad de páginas, controles y legibilidad (2026-12-01)

- El manual en castellano e inglés distribuye ahora el texto de forma continua, sin fijar páginas artificiales por sección. Un paginador calcula cuántas páginas hacen falta según el ancho, el tamaño de fuente y el espacio vertical disponible.
- Se aumentó el tamaño de fuente del manual para mejorar su legibilidad en una Nintendo 3DS convencional. La navegación física y táctil utiliza el total real de páginas.
- «Acerca de» aplica el mismo flujo continuo: todos sus párrafos se distribuyen automáticamente, tanto en castellano como en inglés, sin limitarse a tres páginas predeterminadas.
- La X del manual y de «Acerca de» comparte la posición y dimensiones de la X del Menú de Inicio; también se ajustaron sus zonas táctiles.
- La barra espaciadora muestra «SPACE» en inglés y «ESPACIO» en castellano.
- El símbolo de salto manual de línea se dibuja con segmentos gráficos propios, evitando depender del glifo Unicode ↵ que no estaba disponible en la fuente de la consola.
- En el editor, la cruceta, Select y las funciones rápidas físicas A, B, X e Y permanecen operativas mientras se muestra el menú de formato. B ejecuta deshacer en ese contexto; el Menú de Inicio mantiene su comportamiento modal.
- Se reforzó la opacidad del cuadro de confirmación de «Abrir documento» y se limpia la pantalla inferior con un fondo sólido mientras el explorador está activo, independientemente del idioma.
- Se eliminó una segunda reconstrucción innecesaria de las líneas visuales en cada cuadro de dibujo. Esto reduce el trabajo repetido al visualizar documentos RTF extensos, incluida LICENSE.RTF, sin alterar su contenido ni formato.
- Rama: `work/diagnostico-inicial`. `main` permanece intacta.
- Pendiente de esta intervención: comprobar el resultado de GitHub Actions y validar el comportamiento visual y de controles en una Nintendo 3DS real. La compilación por sí sola no acredita pruebas en hardware.

- Refinamiento del paginador: el cálculo no agrega una página vacía después del último párrafo; al pasar de línea también elimina el espacio inicial de la nueva línea. La flecha de retorno tiene punta orientada hacia la izquierda, como el símbolo convencional de retorno.


## Paginación equilibrada, etiquetas bilingües y explorador (2026-12-01)

- Manual del usuario: paginación fijada en dos páginas por idioma. Los párrafos se agrupan mediante una estimación de líneas y se distribuyen entre páginas buscando una carga visual equilibrada, preservando el contenido y evitando cortes entre párrafos.
- «Acerca de Laura»: paginación fijada en cuatro páginas por idioma, con el mismo criterio de reparto equilibrado entre párrafos.
- Los controles «Anterior» y «Siguiente» se dibujan por separado y solo aparecen cuando corresponden a la página actual. Se mantienen A/Y para avanzar/retroceder y las zonas táctiles izquierda/derecha para esos controles.
- Selector de idioma del Menú de Inicio: muestra «LANGUAGE» cuando la interfaz está en castellano y «IDIOMA» cuando está en inglés.
- Barra de formato: negrita, cursiva y subrayado muestran N/K/S en castellano y B/I/U en inglés. La etiqueta del visor de palabra vacía cambia entre «Palabra actual» y «Current word».
- El salto de página se representa como la etiqueta PAGE en blanco sobre un rectángulo verde musgo; el separador interno \\f y la exportación RTF \\page se mantienen.
- «Abrir documento»: pantalla inferior ajustada al protocolo visual de CONFIRMAR, con un solo banner, marco opaco y tipografía ampliada para el mensaje y los nombres de archivo. La glosa A/B conserva su tamaño discreto.
- «Abrir documento»: la instrucción de la pantalla superior aumenta de tamaño.
- Archivos modificados: `source/editor.cpp` y `ESTADO_LAURA.md`.
- Rama de trabajo: `work/diagnostico-inicial`. No se modifica `main`.
- La compilación automática de GitHub Actions debe verificarse para este commit. La compilación no sustituye la prueba visual y funcional en una Nintendo 3DS real.


## Correcciones de «Acerca de», selector de tamaño e idioma inicial (2026-12-01)

- «Acerca de»: se redujo el interlineado de 22 a 16,5 px y se ajustó la escala tipográfica a 0,39. La separación entre párrafos pasa a 0,8 líneas; el algoritmo de reparto incorpora también el espacio entre párrafos al equilibrar las cuatro páginas.
- Se retiró por completo la numeración de páginas de «Acerca de» y del Manual del usuario. El paginador mantiene sus cantidades de páginas y los controles Anterior/Siguiente.
- El renderizador de las pantallas informativas reserva el margen inferior de navegación y evita dibujar texto en la zona de los botones.
- La X roja del Manual y de «Acerca de» se desplazó para centrar su eje vertical con el banner; se actualizaron también las dos zonas táctiles correspondientes. El ajuste es común a las versiones castellana e inglesa.
- El 3D Slider vuelve a procesarse mientras el menú de formato está abierto. El selector de tamaño muestra el tamaño de escritura actual cuando no hay selección y el tamaño del texto seleccionado cuando sí la hay; ya no queda anclado a un carácter anterior después de mover el slider.
- Idioma: si no existe `language.cfg`, Laura crea la preferencia `ES`. Si el archivo contiene `EN`, respeta la selección explícita de inglés; un valor ausente, incompleto o inválido se normaliza a castellano.
- Archivos modificados: `source/editor.cpp` y `ESTADO_LAURA.md`. Rama: `work/diagnostico-inicial`. No se modifica `main`.
- La compilación se ejecuta mediante GitHub Actions al actualizar la rama. La compilación no sustituye la prueba visual y funcional en una Nintendo 3DS real.


## Paginación dinámica de «Acerca de» y Manual (2026-12-01)

- Se reemplazó el límite fijo de cuatro páginas de «Acerca de» y dos páginas del Manual por un cálculo dinámico basado en el ancho real de los renglones, la altura de cada párrafo, el interlineado y la separación entre párrafos.
- El paginador busca el menor número de páginas que permita mantener los párrafos completos dentro del área disponible. Entre las distribuciones posibles, elige la que minimiza las diferencias de carga vertical entre páginas.
- La cantidad de páginas se actualiza automáticamente para castellano e inglés; los controles físicos y táctiles Anterior/Siguiente siguen utilizando el total calculado.
- Se eliminó el retorno anticipado que podía dejar contenido sin dibujar al alcanzar el límite inferior. La distribución se calcula antes de renderizar, reservando el área de navegación.
- Archivos modificados: `source/editor.cpp` y `ESTADO_LAURA.md`. Rama: `work/diagnostico-inicial`; `main` permanece intacta.
- Pendiente de validación: compilación de GitHub Actions y revisión visual en consola real para confirmar el ajuste tipográfico y la distribución final.


- Ajuste de alcance: el Manual conserva las dos páginas acordadas; la paginación automática con cantidad variable se aplica únicamente a «Acerca de», para no alterar el diseño aprobado del Manual.


## Banderas del selector de idioma (2026-12-01)

- El selector del Menú de Inicio muestra la bandera inglesa junto a «Language» cuando la interfaz está en inglés y la bandera española junto a «Idioma» cuando está en castellano.
- Los PNG originales se conservan en `assets/flags/flag_en.png` y `assets/flags/flag_es.png`; el Makefile los convierte a T3X y los incorpora a RomFS como `flag_en.t3x` y `flag_es.t3x`.
- Las banderas se cargan al iniciar el editor, se muestran a la izquierda de la etiqueta y se liberan al finalizar. El conjunto (bandera + texto) permanece centrado.
- El workflow comprueba la presencia de ambos PNG antes de compilar.
- Rama: `work/diagnostico-inicial`. `main` permanece intacta.
- La presentación visual debe validarse posteriormente en una Nintendo 3DS real.

- Compilación solicitada para la integración de las banderas; se verificará el artefacto de GitHub Actions asociado al commit de esta revisión.


## Protección de carga del diagrama del Manual (2026-12-01)

- Se añadió validación del número de imágenes de cada hoja de sprites antes de obtener la imagen del diagrama.
- El renderizador comprueba que la subtextura exista y tenga dimensiones válidas antes de dibujarla. Si no es válida, muestra el panel de error en lugar de intentar renderizar un recurso incompleto.
- La navegación analógica y con cruceta aplica las mismas comprobaciones; inicializa de forma segura las lecturas de Circle Pad/C-Stick y evita consultar dimensiones de una imagen inválida.
- Se mantienen el diseño actual del Manual y sus controles. Esta es una corrección defensiva ante una posible hoja de sprites vacía o inválida; sin un crash dump no es posible atribuir con certeza la causa exacta del cierre inesperado.
- Rama: `work/diagnostico-inicial`; `main` permanece intacta. La compilación se verifica en GitHub Actions y no sustituye la prueba en consola.


## Aviso inicial de navegación del Manual y protección adicional (2026-12-01)

- Se integran las imágenes `assets/manual/manual_controls_es.png` y `assets/manual/manual_controls_en.png` como hojas T3X dentro de RomFS.
- Al abrir el Manual aparece en la pantalla inferior un recuadro blanco sólido con borde verde musgo y una pulsación visual suave. La indicación se muestra en el idioma activo y presenta las imágenes de controles correspondientes.
- El aviso permanece visible hasta detectar la primera entrada direccional de la cruceta, Circle Pad o C-Stick; esa primera entrada también se procesa como navegación del diagrama.
- Se corrige una rama de renderizado que dibujaba el panel de error incluso cuando el diagrama se había cargado correctamente.
- Se validan las subtexturas de las imágenes de controles antes de dibujarlas. Los recursos se liberan tanto ante fallo de inicialización como al cerrar el editor.
- La compilación comprueba la presencia de ambos PNG y los convierte automáticamente a T3X.
- La protección de carga del diagrama se mantiene: si no existe una hoja válida, se muestra un aviso de error en vez de intentar dibujarla.
- Pendiente: verificar apertura y navegación en hardware Nintendo 3DS real; una compilación exitosa no sustituye esa prueba.
- Rama de trabajo: `work/diagnostico-inicial`; `main` permanece intacta.


### Corrección de dimensiones de las imágenes de controles (2026-12-01)

- La Build 221 falló en `tex3ds` al convertir `manual_controls_es.png`: el archivo original mide 2762 × 1504 px y supera el ancho máximo admitido por el conversor.
- Se ajusta el Makefile para redimensionar automáticamente ambas imágenes de controles a un máximo de 1024 × 1024 px, conservando proporción, antes de convertirlas a T3X.
- Se incluyen los PNG intermedios redimensionados en la limpieza de compilación.
- Las imágenes originales del repositorio no se modifican.


## Robustez del Manual y optimización de banderas (2026-12-01)

- Se integran las nuevas banderas españolas e inglesas de 96 × 64 px. El workflow verifica la cabecera PNG y exige esa resolución para evitar incorporar por error texturas innecesariamente grandes o archivos inválidos.
- El renderizado de banderas ahora comprueba que la hoja contenga una imagen y que su subtextura tenga dimensiones válidas antes de dibujarla. Si la bandera del idioma activo no está disponible, intenta utilizar la del otro idioma; si ambas faltan o son inválidas, omite el dibujo sin interrumpir el menú.
- Se centraliza una comprobación defensiva para obtener la primera imagen válida de una hoja T3X. El Manual la utiliza tanto al mostrar el diagrama como al procesar la navegación, y aplica fallback al diagrama del otro idioma si el recurso activo está vacío o dañado.
- La ilustración de controles del aviso inicial también pasa por la misma validación y fallback bilingüe. Si no hay una imagen válida, el aviso textual continúa funcionando sin intentar dibujar una textura inválida.
- Estas comprobaciones permiten abrir el Manual en español o inglés incluso si alguno de sus recursos gráficos no puede cargarse; cuando falta un recurso, se presenta el contenido alternativo disponible en vez de acceder a una subtextura inválida.
- Rama: `work/diagnostico-inicial`; `main` permanece intacta. La compilación verifica integración, pero la validación definitiva de estabilidad requiere probar el Manual en hardware Nintendo 3DS real.


## Corrección de cierre inesperado del Manual y banderas del selector (2026-12-01)

- Se identificó una ruta insegura en `drawFlowTextPage`: cuando no existía una partición que permitiera mantener todos los párrafos completos dentro del alto disponible (en particular con el Manual fijado a dos páginas), la optimización dejaba `bestStarts` vacío y luego lo indexaba durante la reconstrucción de páginas. Ese acceso fuera de rango podía provocar el cierre inesperado al abrir el Manual.
- Se añadió una segunda estrategia de partición que conserva la cantidad de páginas solicitada, pero no exige que cada bloque quepa por completo en el área útil; además, se validan todos los índices y existe una última construcción de rangos contiguos válidos. La paginación no puede acceder a una matriz vacía ni a un índice fuera de rango.
- Se corrigió la correspondencia de banderas según el idioma indicado por la etiqueta del menú: cuando aparece `LANGUAGE`, se muestra la bandera inglesa; cuando aparece `IDIOMA`, se muestra la española. Esto es independiente del idioma actual de la interfaz.
- Rama: `work/diagnostico-inicial`; `main` permanece intacta. La compilación comprueba la corrección del código; la prueba en consola real sigue siendo necesaria para confirmar que el cierre inesperado quedó resuelto.


## Corrección de inicialización durante la apertura del Manual (2026-12-01)

- El usuario confirmó que el cierre de la Build 227 ocurre inmediatamente al abrir el Manual.
- Se inspeccionó el ELF exacto de la Build 227 y se contrastó la dirección PC del crash dump con el desensamblado. La ruta implicada pasa por `getCharacterWidthAt()`, que mide caracteres durante la paginación del Manual.
- Se eliminó la caché `std::map` de duración estática local dentro de `getCharacterWidthAt()` y se trasladó a almacenamiento de ámbito de espacio de nombres. Esto evita la inicialización protegida de una variable estática local en la primera medición, ruta que puede activar el mecanismo de guardas/pthread_once del runtime en ARM11.
- Se añadió además una comprobación de `textBuffer` antes de invocar `C2D_TextParse` en `measureTextWidthAtScale()`; si el buffer no está disponible, la medición devuelve 0 en vez de desreferenciarlo.
- La caché conserva su límite de 4096 entradas y su limpieza al superar ese tamaño.
- Esta intervención es una corrección dirigida a la ruta observada, pero no se considera causa demostrada de forma absoluta: el crash dump no incluye un backtrace simbólico completo. La nueva compilación y, especialmente, la prueba de apertura inmediata del Manual en la consola permitirán confirmar el resultado.
- Archivos modificados: `source/editor.cpp` y `ESTADO_LAURA.md`. Rama: `work/diagnostico-inicial`; `main` permanece intacta.


## Prueba controlada de regresión del Manual (2026-12-01)

- Se confirmó que el Manual funcionaba antes de la Build 227 y que el cierre de la Build 227 ocurre inmediatamente al abrirlo.
- Se compararon los cambios entre la Build 226 (commit `0a459dc93a01e4ce269e294855f8b7399a5f247c`) y la Build 227 (commit `26e2b98c7253fa49881c4f77777360033113c428`). En `source/editor.cpp`, los cambios funcionales relevantes fueron el nuevo fallback/validación de `drawFlowTextPage` y la inversión de las banderas del selector.
- Para aislar la regresión, se restauró íntegramente `drawFlowTextPage` desde la Build 226. Se conservó la corrección de banderas de la Build 227.
- También se revirtió la modificación especulativa de la caché global y la protección de `textBuffer` introducidas en la Build 228, restaurando el comportamiento de medición de texto de la Build 226. Así la prueba no mezcla dos hipótesis.
- Archivos modificados: `source/editor.cpp` y `ESTADO_LAURA.md`. Rama: `work/diagnostico-inicial`; `main` permanece intacta.
- Objetivo de la prueba: comprobar en Nintendo 3DS si el Manual vuelve a abrir al retirar exclusivamente los cambios de paginación de la Build 227, manteniendo la corrección de banderas.


## Protección de reconstrucción de páginas del Manual (2026-12-01)

- El usuario confirmó que la Build 229 también se cierra inmediatamente al abrir el Manual.
- La comparación de GitHub entre el commit de la Build 226 y el HEAD de la Build 229 muestra que, en `source/editor.cpp`, la única diferencia funcional neta restante era la selección de la bandera del idioma de destino en el Menú de Inicio. El código de carga de ambas banderas ya existía antes; la selección de una u otra no participa en la función de apertura del Manual. Por tanto, no hay evidencia de que la inversión de banderas sea por sí sola la causa.
- Se revisó `drawFlowTextPage`: si no existe una partición válida que mantenga los párrafos completos dentro del alto disponible, `bestStarts` puede permanecer vacío. La implementación restaurada en Build 229 reconstruía los rangos indexando esa matriz sin comprobarla. Esto coincide con la instrucción de acceso a `bestStarts` señalada en el análisis del crash de Build 229.
- Se corrigió la ruta: el número de páginas solicitado se limita al número de párrafos; antes de reconstruir se validan la matriz, las filas, las columnas y cada índice; si la optimización no produce una partición completa, se crean rangos contiguos deterministas que conservan todos los párrafos y evitan el acceso fuera de rango.
- Esta corrección evita la desreferencia inválida identificada. No demuestra por sí sola por qué la misma condición no se manifestó en la Build 226; esa diferencia debe seguirse contrastando con el nuevo volcado si el fallo persiste.
- No se cambió la carga, selección ni presentación de las banderas; tampoco se alteró la tarjeta de ayuda ni la navegación del diagrama.
- Rama: `work/diagnostico-inicial`; `main` permanece intacta. La compilación verifica integración; la confirmación final requiere abrir el Manual en hardware Nintendo 3DS.


## Tarjeta de ayuda y navegación paginada de secciones (2026-12-01)

- La tarjeta inicial del Manual ahora se dibuja en la pantalla superior, centrada y a gran tamaño, usando exclusivamente la imagen correspondiente al idioma activo. No se superpone texto porque las instrucciones ya forman parte de la imagen.
- Se conserva el borde verde musgo; la escala de la imagen pulsa suavemente y la opacidad del borde varía para producir el efecto de respiración/parpadeo. La tarjeta desaparece al comenzar la navegación del diagrama.
- En «Acerca de» y «About», la paginación automática sigue determinando la cantidad de páginas según el alto real del texto y busca distribuir el contenido consecutivamente con carga visual equilibrada, sin separar por temas.
- En «Manual del usuario» y «User manual» se conserva el diseño de dos páginas.
- En las cuatro secciones, la cruceta izquierda/derecha selecciona «Anterior»/«Siguiente» y A ejecuta la opción seleccionada. B cierra la sección. La opción «Siguiente» se selecciona inicialmente; «Anterior» no se dibuja en la primera página y «Siguiente» no se dibuja en la última. Si se intenta ejecutar una opción inexistente, la acción no hace nada.
- Los controles táctiles de cambio de página y cierre se conservan. En el Manual, la cruceta vertical continúa desplazando el diagrama; Circle Pad y C-Stick mantienen navegación analógica completa.
- Rama de trabajo: `work/diagnostico-inicial`; `main` permanece intacta. La compilación automatizada debe verificarse en GitHub Actions; la presentación y navegación requieren prueba posterior en Nintendo 3DS real.

## Reserva efectiva del área de navegación en Manual y Acerca de (2026-12-01)

- Se comprobó que los botones Anterior/Siguiente ocupan la franja inferior desde y=202 hasta y=227 en la pantalla inferior. El texto de las cuatro secciones termina en y=187 (Acerca de/About) o y=188 (Manual/User manual), dejando al menos 14 px de separación vertical antes de los botones.
- Se corrigió el paginador para que el número de páginas solicitado sea un mínimo y no un máximo. El Manual mantiene dos páginas cuando el contenido cabe, pero agrega páginas automáticamente si una distribución equilibrada de párrafos completos no cabe en el área segura. «Acerca de» conserva su paginación dinámica.
- La búsqueda de distribución solo acepta bloques de párrafos cuya altura medida cabe en el espacio disponible; continúa priorizando una carga vertical equilibrada y el orden original del contenido. No se recorta, omite ni duplica texto.
- Se conserva el margen entre texto y controles en castellano e inglés. Los botones no comparten el área de dibujo del texto.
- Rama: `work/diagnostico-inicial`; `main` permanece intacta. La compilación automática se verificará en GitHub Actions. La comprobación visual definitiva requiere probar el artefacto en una Nintendo 3DS real.


## Flujo secuencial de párrafos y tipografía de «Acerca de» (2026-12-01)

- Se sustituyó la distribución equilibrada entre páginas por un recorrido estrictamente consecutivo: el paginador examina los párrafos en su orden original y coloca en cada página tantos párrafos completos como quepan en el área disponible. El siguiente párrafo pasa a la página siguiente únicamente cuando ya no cabe; no hay agrupación temática ni redistribución posterior.
- El Manual en castellano e inglés conserva el orden íntegro del texto y ahora permite que el párrafo que comienza después de la frase sobre Nintendo 3DS continúe en la misma página si cabe, en lugar de forzar un corte de página.
- «Acerca de Laura» y «About Laura» aumentan su escala tipográfica de 0,39 a 0,43 y el interlineado de 16,5 a 18 px. El mismo paginador secuencial agrega las páginas necesarias y mantiene libre la franja inferior de navegación.
- Al entrar en la última página de cualquiera de las cuatro secciones, donde solo existe «Anterior», esa opción queda seleccionada por defecto. En las demás páginas se mantiene «Siguiente» por defecto; la selección manual permanece mientras no se cambie de página.
- Se mantiene la validación defensiva de índices y recursos incorporada en revisiones anteriores. No se modifica la carga ni el escalado automático de las imágenes del diagrama/controles.
- Rama: `work/diagnostico-inicial`; `main` permanece intacta. La compilación automatizada debe verificarse en GitHub Actions y la distribución tipográfica requiere validación visual en una Nintendo 3DS real.


## Ajustes de paginación del manual, tipografía de Acerca de e idioma inicial (2026-12-01)

- Manual castellano e inglés: se dividió el último bloque de instrucciones en párrafos consecutivos más cortos, manteniendo íntegro el texto y el orden. Se ajustó ligeramente la escala y el interlineado de ambos idiomas para evitar desbordes y conservar la misma cantidad de páginas cuando el contenido cabe en el área segura.
- El paginador quedó implementado de forma secuencial y estricta: cada párrafo se conserva completo y se coloca en la página actual si cabe; si no, continúa en la siguiente. No se reequilibran páginas ni se reorganiza información por temas.
- «Acerca de Laura» y «About Laura»: se aumentó nuevamente la tipografía (escala 0,50; interlineado 20,5 px). El número de páginas se calcula a partir del flujo real de párrafos, respetando la franja reservada para los controles inferiores.
- Idioma inicial: se añadió una migración única mediante `language_initialized.cfg`. En la primera ejecución de esta versión se establece castellano, incluso si quedó una preferencia EN de una instalación anterior en la tarjeta SD. Después de esa inicialización, los cambios de idioma del menú vuelven a persistir normalmente.
- Las imágenes del diagrama y de la tarjeta de controles no se modificaron.
- Rama de trabajo: `work/diagnostico-inicial`; `main` permanece intacta. La compilación se verifica en GitHub Actions; la distribución visual debe comprobarse en consola.


## Separación del primer bloque de «User Manual» (2026-12-01)

- Se aumentó únicamente el espacio vertical entre el primer y el segundo párrafo de la primera página de «User Manual» en inglés, añadiendo el equivalente a una línea en blanco.
- El espacio adicional se incluye también en el cálculo de altura del paginador para mantener ambos párrafos dentro de la misma página cuando caben.
- No se modifican el Manual en castellano, las páginas siguientes, «Acerca de»/«About», ni ningún otro texto o comportamiento.
- Rama: `work/diagnostico-inicial`; `main` permanece intacta. La compilación automatizada y la revisión visual en consola quedan pendientes.


## Navegación del diagrama del Manual solo con controles analógicos (2026-12-01)

- Se eliminó el desplazamiento del diagrama mediante la cruceta. Ahora únicamente Circle Pad y C-Stick modifican la posición de la imagen superior.
- La cruceta queda reservada para la navegación entre «Anterior» y «Siguiente»: izquierda selecciona «Anterior» y derecha selecciona «Siguiente». Arriba y abajo ya no desplazan el diagrama.
- La tarjeta de ayuda de navegación deja de ocultarse por una pulsación del D-pad; se oculta cuando se utiliza uno de los controles analógicos.
- Se mantienen el botón A para ejecutar la opción seleccionada, B para cerrar y los controles táctiles existentes.
- Se conserva el ajuste de separación entre el primer y segundo párrafo de la primera página de «User manual», ya incorporado en la revisión inmediatamente anterior.
- Rama: `work/diagnostico-inicial`; `main` permanece intacta. La compilación automatizada y la prueba funcional en Nintendo 3DS quedan pendientes.


## Ajuste final de la primera página de User manual (2026-12-01)

- Se retiró exclusivamente el espacio extra añadido después del primer párrafo de la primera página del manual en inglés.
- Se conserva la separación normal entre párrafos, de modo que el segundo párrafo —el que contiene «bold», «italic» y «underline»— pueda permanecer junto al primero en la página inicial.
- No se modificó el texto, el formato de los términos, la paginación del resto del manual, ni ninguna otra sección del programa.
- Rama: `work/diagnostico-inicial`; `main` permanece intacta. Compilación pendiente.


## Manual en tres páginas, autoría completa y selector de idioma (2026-12-01)

- «Manual del usuario» y «User manual» quedan organizados en exactamente tres páginas cada uno.
- La primera página de cada idioma reúne en un solo párrafo continuo los dos bloques iniciales, conservando íntegro el texto y los estilos de negrita, cursiva y subrayado.
- Las páginas segunda y tercera contienen, respectivamente, el párrafo de diseño ergonómico y el párrafo de controles físicos. El paginador del Manual asigna expresamente un párrafo a cada página; la paginación de «Acerca de» no se altera.
- La autoría se actualiza a «Fabián Contreras Abara» en las líneas de crédito castellana e inglesa.
- El selector conserva su lógica actual y actualiza sus etiquetas: «SWITCH LANGUAGE» para la opción que antes decía «LANGUAGE» y «CAMBIAR IDIOMA» para la opción que antes decía «IDIOMA».
- Rama: `work/diagnostico-inicial`; `main` permanece intacta. Compilación y artefacto pendientes de verificación en GitHub Actions.


## Ajustes de bienvenida, tipografía, selección y Buscar/Reemplazar (2026-12-01)

- Pantalla de bienvenida: el mensaje en inglés queda inmediatamente debajo del mensaje castellano, con el mismo tamaño tipográfico (0,43). El inglés conserva un tono más apagado y su opacidad pulsa sincronizada con la animación de bienvenida.
- Buscar y Reemplazar: se aumenta el tamaño de etiquetas, texto de los campos, acciones y ayuda inferior; el título mantiene su tamaño original. Los campos se dibujan con cuatro bordes continuos de 1,8 px y el texto queda centrado verticalmente dentro de cada caja. La X se mantiene centrada verticalmente respecto del banner (ambos centros en y=37).
- Alineación tipográfica: el desplazamiento vertical de los caracteres de distintos tamaños deja de estimarse a partir de los puntos; se calcula mediante la altura real de la mayúscula «H» a cada escala, para compartir una línea base.
- Selección: el fondo de selección continúa sustituyendo temporalmente el color de fondo del carácter seleccionado; ahora el tono de selección se elige según la luminosidad del color de texto para mejorar el contraste.
- Selector de tamaño: se conserva la casilla central táctil ya conectada a la entrada numérica (8–48 pt). «Varios tamaños» se muestra ante una selección heterogénea y el ingreso manual aplica un tamaño uniforme a toda la selección; sin selección, modifica el tamaño de escritura futuro.
- Rama de trabajo: `work/diagnostico-inicial`. `main` permanece intacta. La compilación automatizada y la prueba visual en Nintendo 3DS son necesarias para validar el resultado.


## Consolidación de teclado, previsualización, búsqueda y Manual (2026-12-03)

- Se elevó ligeramente el teclado táctil mediante la constante de posición existente, conservando la geometría común de las filas. SHIFT ahora dibuja su flecha con primitivas gráficas en vez de depender de un glifo Unicode potencialmente ausente; ALT GR utiliza una etiqueta ASCII legible. Los modificadores inferiores aumentan ligeramente su altura.
- Se aumentó moderadamente el tamaño de los glifos de la barra de formato sin crear controles nuevos.
- La palabra de la previsualización ahora se dibuja carácter por carácter con negrita, cursiva, subrayado, color de texto y color de fondo. Se conserva una escala de previsualización común, independiente del tamaño de fuente almacenado en cada carácter.
- La comparación de búsqueda convierte a minúsculas ASCII y Latin-1, incluyendo Ñ y vocales acentuadas, sin retirar diacríticos ni cambiar la longitud UTF-8 de los caracteres; por ello las posiciones byte del documento se conservan.
- La paleta existente se amplió de seis a doce tonos cromáticos, desde blanco hasta negro, y se actualizaron los índices de selección táctil para color de texto y fondo.
- El Manual se amplió a cuatro párrafos/páginas por idioma. La cuarta página explica el rango admitido de 8 a 48 puntos y el ajuste aplicado al importar RTF fuera de ese rango.
- Rama: `work/diagnostico-inicial`; `main` permanece intacta. La compilación automática de Nintendo 3DS está en curso y debe verificarse antes de considerar esta revisión lista. La validación de interacción y presentación requiere además prueba en hardware real.
