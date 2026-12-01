# Requisitos y propuestas para Laura 1.0

Fecha de registro: 1 de diciembre de 2026
Rama: `work/diagnostico-inicial`
Estado: requisitos conversados; **no implica que estén implementados en el código**.

## 1. Guardado automático y recuperación

### Guardado automático
- Guardar automáticamente cada 30 segundos.
- Ejecutar la escritura únicamente si el documento cambió desde el último guardado; no escribir repetidamente si no hay modificaciones.
- El guardado automático no debe modificar, vaciar ni reiniciar el historial de deshacer/rehacer. Ctrl+Z y Ctrl+Y deben conservar su comportamiento normal.
- Si el documento ya tiene nombre y ubicación, guardar el estado actualizado de forma protegida, sin arriesgar el archivo original ante una escritura interrumpida.
- Si el documento todavía no tiene nombre, mantener un archivo temporal de recuperación para proteger el trabajo en curso.
- Al asignar nombre y ubicación mediante Guardar como, conservar el documento nombrado y retirar el temporal solamente después de verificar que el guardado definitivo se completó correctamente.

### Detección de cierre inesperado
- Al iniciar una sesión, registrar que Laura está abierta.
- Al salir mediante «Salir del programa», completar el guardado pendiente y registrar explícitamente un cierre normal.
- Si la siguiente ejecución encuentra una sesión marcada como abierta y sin cierre normal, tratarla como un cierre inesperado.
- Si existe un estado recuperable, mostrar antes del menú inicial una ventana con el protocolo visual de CONFIRMAR, preguntando si se desea recuperar la última versión guardada automáticamente.
- «Sí» carga la recuperación; «No» continúa al menú inicial sin sobrescribir silenciosamente el documento original.
- No eliminar la copia recuperable hasta comprobar que la carga/restauración terminó correctamente.
- La recuperación debe ser segura frente a escrituras incompletas: escribir primero en un auxiliar, verificarlo y después sustituir la copia anterior.
- La protección no puede prometer recuperar cambios posteriores al último guardado completado ni proteger frente a daños físicos de la tarjeta SD.

## 2. Buscar y reemplazar — propuesta por definir

El usuario propone incorporar «Buscar y reemplazar» y ubicarlo como opción secundaria asociada al botón X, aprovechando ese espacio de interfaz.

Diseño funcional propuesto para evaluación:
- Buscar una palabra o frase dentro del documento actual.
- Mostrar la coincidencia encontrada y permitir avanzar a la siguiente o volver a la anterior.
- Resaltar la coincidencia y desplazar la página para que quede visible, sin perder la posición del cursor de forma inesperada.
- Ofrecer «Reemplazar» para sustituir únicamente la coincidencia actual y «Reemplazar todo» como acción separada.
- Antes de «Reemplazar todo», mostrar cuántas coincidencias se modificarán y pedir confirmación.
- Permitir cancelar/cerrar la búsqueda sin modificar el documento.
- Las sustituciones deben integrarse correctamente con el historial de deshacer/rehacer: una sustitución individual debe poder deshacerse; «Reemplazar todo» debería comportarse como una operación agrupada, de modo que un Ctrl+Z revierta el conjunto completo.
- Respetar el texto y sus estilos. Si una sustitución cambia la longitud, recalcular índices, selección, cursor, ajuste de líneas y desplazamiento.
- Definir explícitamente si la búsqueda distingue mayúsculas/minúsculas y cómo trata acentos; recomendación inicial: búsqueda sin distinguir mayúsculas/minúsculas, conservando los caracteres originales, con coincidencia literal y sin búsqueda de expresiones regulares en la primera versión.

La ubicación exacta y la interacción del botón X quedan pendientes de inspeccionar en el código y de confirmar con el usuario. No se debe confundir esta propuesta con una implementación ya realizada.

## 3. Criterio de lanzamiento
El guardado automático y la recuperación ante cierre inesperado se consideran requisitos de seguridad que deben implementarse y probarse antes de declarar Laura 1.0 lista para lanzamiento. Buscar y reemplazar queda registrado como función a considerar para esa versión, sujeto a definición de interfaz, alcance y pruebas.
