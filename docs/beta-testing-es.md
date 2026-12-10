# Laura – WP 3DS | Protocolo de Beta Testing 1.0

Estado: Beta 1 cerrada; todavía no es una release pública.
Referencia de código ejecutable: 5d3aff917e26dfbb94379d86ed7d78524f76e431.
Diagramas actualizados y validados por CI: 930b3181e0bb75c18443f5d015d6172cf1e517c7, Actions 48673258459 (compilación 498).
Referencia exacta para cada evaluador: commit y compilación de LAURA_BUILD_INFO.txt del paquete Beta 1 distribuido por el responsable del proyecto. No mezclar compilaciones.
La arquitectura anterior se conserva en stable/pre-format-runs.

## Alcance y precauciones

New Nintendo 3DS / New Nintendo 3DS XL / New Nintendo 2DS XL, según el hardware disponible. Registrar cada modelo y método de instalación (.cia o .3dsx); no declarar probadas configuraciones que no se hayan probado. Registrar versión de sistema, idioma, tema, lateralidad y hash del paquete (LAURA_BUILD_INFO.txt). Mantener el diseño y las funciones existentes congelados; solo corregir defectos aprobados. No introducir diccionario, logros u otras funciones durante esta etapa.

Antes de probar, cerrar Laura normalmente, hacer una copia de los documentos y metadatos de /3ds/Laura en el computador, y trabajar con archivos desechables. No retirar la SD ni cortar la alimentación mientras se escribe. No utilizar documentos personales como evidencia sin autorización. Las pruebas de fallo de SD o cierre abrupto real se reservan a un entorno de prueba aislado, con copia de seguridad; no son requisitos de ejecución doméstica.

## Registro

Resultado de cada caso: PASS, FAIL, BLOCKED, NOT RUN. Registrar compilación, configuración, pasos, resultado real y evidencia opcional. Un caso no ejecutado no cuenta como aprobado. Los fallos se documentan mediante la plantilla de GitHub Issues, con su identificador de caso.

Severidad:
- S0: pérdida, corrupción o sobrescritura indebida de documentos; bloqueo que compromete la recuperación.
- S1: cuelgue, imposibilidad de abrir/guardar o regresión funcional que bloquea el uso normal.
- S2: fallo reproducible con alternativa viable, degradación de rendimiento o de interacción.
- S3: defecto visual, textual o cosmético sin impacto funcional.

P0: crítico para integridad/estabilidad; P1: funcional; P2: presentación. La prioridad de prueba no es la severidad de un defecto.

## Matriz de casos

| ID | Prioridad | Procedimiento | Resultado esperado |
|---|---|---|---|
| B01 | P0 | Instalar el paquete y arrancar dos veces; cerrar desde el menú de Laura. | Inicio y cierre sin bloqueo; segunda apertura normal. |
| B02 | P1 | En una configuración limpia de prueba elegir idioma; cambiarlo, reiniciar y revisar ajustes. | Idioma persistente, selección intencional del otro idioma y textos correctos. |
| B03 | P1 | Probar teclado táctil, SHIFT doble toque, ALT GR, acentos, ñ, signos y modificadores físicos. | Escritura correcta y foco coherente, sin pulsaciones duplicadas. |
| B04 | P1 | Navegar inicio/final, línea superior/inferior, seleccionar con cruceta y usar C-Stick. | Cursor y selección coherentes; C-Stick desplaza suavemente sin mover el cursor; sin invadir márgenes. |
| B05 | P1 | Escribir texto con N/K/S, tamaños 8–48, fuentes y colores; cambiar un atributo en selección mixta. | Solo cambian los atributos elegidos; sin pérdida de texto ni formato. |
| B06 | P1 | Aplicar alineación, sangría, interlineado, listas y estilos; pulsar ENTER; insertar saltos de línea y página. | Distribución y continuidad de listas correctas; recuento A4 coherente. |
| B07 | P0 | Deshacer y rehacer inserciones, borrados y formato, incluso con UTF-8 y varios párrafos. | Se restauran texto, formato y selección/cursor según comportamiento aprobado. |
| B08 | P1 | Copiar con Y, cortar con modificador, pegar con y sin formato; cambiar de documento. | Copia desactiva selección, corte elimina lo seleccionado, portapapeles de sesión conserva contenido. |
| B09 | P1 | Buscar con y sin distinción de mayúsculas y palabra completa; reemplazar uno y todos. | Coincidencias y cambios correctos; sin tocar texto ajeno a la operación. |
| B10 | P0 | Guardar un RTF nuevo, modificar, guardar de nuevo, cerrar y reabrir. | Texto, fuentes, tamaños, colores, listas y párrafos se conservan. |
| B11 | P0 | Abrir RTF de otro editor, editar, exportar y abrir en ese editor (documentos de prueba). | Se conserva el conjunto de atributos que Laura admite; registrar diferencias externas. |
| B12 | P0 | Crear TXT con tildes, ñ, tabulaciones y líneas; reabrir; convertir una copia RTF a TXT. | Texto plano íntegro; confirmación de pérdida de formato cuando corresponda. |
| B13 | P0 | Guardar Como con nombre existente, cancelar, luego confirmar usando copias desechables. | Cancelar no cambia el archivo; confirmar afecta solo el destino elegido. |
| B14 | P0 | Duplicar, renombrar y eliminar archivos de prueba; intentar modificar LICENSE.RTF. | Operaciones correctas; documento protegido no se sobrescribe ni elimina por el usuario. |
| B15 | P1 | Cambiar de documento y reabrir después de navegar y editar. | Persistencia del cursor y posición por línea según el comportamiento aprobado; registrar cualquier salto. |
| B16 | P0 | Ejecutar el protocolo R1 de guardado automático. | Original permanece intacto; recovery.rtf contiene el trabajo no guardado. |
| B17 | P0 | Ejecutar el protocolo R2 de recuperación mediante HOME/cierre del sistema. | Oferta de recuperación y contenido íntegro de la última instantánea. |
| B18 | P0 | Ejecutar el protocolo R3 de cierre normal y descarte. | No se ofrece una recuperación obsoleta tras cierre normal. |
| B19 | P0 | Abrir una copia inválida de RTF y TXT inválido; probar archivo mayor que 8 MiB y texto decodificado mayor que 512 KiB. | Aviso de rechazo; sin cierre inesperado ni alteración del documento previo. |
| B20 | P1 | Editar 30 minutos un documento largo admisible con formato mixto; insertar, borrar, seleccionar y cambiar formato cerca de ambos extremos. | Sin bloqueo, pérdida de contenido ni deterioro progresivo perceptible. Registrar duración/latencia si es posible. |
| B21 | P1 | Probar avisos, navegación física/táctil, modo zurdo, tema claro/oscuro y deslizador 3D. | Controles, foco, contraste y formato coherentes. |
| B22 | P1 | Capturar pantalla; cancelar, confirmar y probar nombre duplicado. | Captura correcta, aviso y realimentación; ningún archivo ajeno modificado. |
| B23 | P2 | Revisar bienvenida, manual y Acerca de en ambos idiomas; entrar/salir varias veces. | Animaciones, sonido, banners, iconos y glosas coherentes; sin cuelgue al usar HOME. |

## Recuperación: protocolos prioritarios

R1 — Guardado automático (archivo desechable):
1. Crear BETA_RECOVERY.RTF con el texto ORIGINAL y guardarlo manualmente.
2. Añadir la marca NO GUARDADO ñá y un fragmento con formato distinto. No guardar manualmente. Permanecer en el editor al menos 45 segundos (el intervalo nominal es 30 segundos; puede aplazarse por ciertos contextos).
3. Pasar al protocolo R2. Tras recuperar, abrir el original en otro editor desde una copia obtenida con Laura cerrada, o verificarlo antes de guardar el recuperado: debe contener ORIGINAL, no la marca añadida. Registrar si la instantánea estaba disponible; no confundir el checkpoint de HOME con el temporizador.

R2 — Cierre del sistema y recuperación:
1. Con el archivo de R1 modificado, pulsar HOME y cerrar Laura desde el sistema (si está disponible en esa instalación). No retirar la SD ni apagar por la fuerza.
2. Reiniciar Laura. Aceptar el aviso de recuperación y comprobar la marca NO GUARDADO, acentos y formato. Guardar el recuperado bajo otro nombre para comparar con el original.
3. Repetir con un documento nuevo sin nombre y con TXT. Confirmar que el original no se sobrescribe hasta una acción explícita de guardado. Registrar el resultado de aceptar y de cancelar; si se cancela, comprobar que no se pierde el acceso manual al archivo de recuperación durante esa sesión según el comportamiento existente.

R3 — Cierre normal:
1. Con una copia modificada, esperar un intervalo de guardado automático. Salir mediante el menú y elegir la opción explícita de guardar o descartar, según el caso.
2. Reiniciar. No debe aparecer una recuperación obsoleta. Si se guardó, verificar los cambios; si se descartó, verificar que el original conserva su contenido.
3. Repetir tras recuperación aceptada. Comprobar que un cierre normal elimina los restos de recuperación.

Nota: R2 prueba el cierre administrado por el sistema y su checkpoint. No demuestra tolerancia ante pérdida súbita de alimentación. Una interrupción abrupta real y fallo de escritura quedan como pruebas aisladas pendientes si no hay entorno seguro.

## Criterios de cierre

Propuesta de puerta de salida: todos los casos P0 y P1 ejecutados y aprobados en al menos una New 3DS; sin S0/S1 abiertos; S2 revisados y resueltos o aceptados explícitamente; S3 documentados. Configuraciones adicionales se registran por separado. CI de main debe estar en verde para el mismo commit que se entrega. Repetir los casos afectados por cada corrección y el conjunto P0 antes de una candidata de publicación. El responsable del proyecto aprueba la salida de beta y cualquier publicación pública. No se da por superada la beta solo por aprobar CI.
