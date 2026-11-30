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
