# Laura: banner nativo experimental

Subir `Laura_banner_build_inputs.zip` (entregado aparte) a esta carpeta, en esta rama. El push activa el workflow `Laura - native banner (experimental)`, que convierte el GLB animado a CGFX y empaqueta `banner.bin` con el WAV. No compila Laura ni modifica su ejecutable.

La duración de audio de 3.125011 s supera el límite documentado de 3 s: el resultado será exclusivamente experimental hasta comprobarlo en la consola. No se recorta ni acelera el audio. Descargar el artifact `Laura-banner-native-experimental` si la ejecución tiene éxito.

El modelo contiene papel, cinco letras rígidas y cursor independiente. Los cues están en el ZIP. La integración posterior con makerom y los flags SMDH se realizará una vez verificado el banner. No publicar como definitivo.
