# JH Hurtado

> **Nota de renombre (25 dic 2026):** el plugin antes llamado «Bombón Amp» pasa a llamarse **«JH Hurtado»** a petición de Juan. Cambiados nombre de producto/compañía, título de la ventana, artefacto y códigos internos VST3 (fabricante `JhHu`, plugin `JhHa`); como aún no se ha instalado en ningún Reaper, no se rompe ningún estado guardado. El repositorio de GitHub sigue llamándose `bombon-amp` hasta que el permiso de la App permita renombrarlo a `jh-hurtado`.

Amplificador virtual de guitarra en formato **VST3** para Reaper (Windows), hecho con JUCE.
Proyecto personal de Juan Álvaro Hurtado González, distribuido bajo **AGPLv3** (por usar JUCE en esa modalidad).

## Cadena de señal

Entrada → puerta de ruido → drive con oversampling 4x → ranura neuronal →
tone stack (graves/medios/agudos/presencia) → EQ gráfico de 7 bandas con
analizador de espectro → doble respuesta de impulso (IR) de cabina con mezcla
proporcional y alineación de fase → delay → reverb → chute de salida → master.
3 canales, control Damping, afinador y presets.

## Compilación automática (GitHub Actions)

Cada push a `main` compila el VST3 para Windows en GitHub Actions
(`.github/workflows/build-windows.yml`). El resultado se descarga en la pestaña
**Actions** del repositorio, en la ejecución correspondiente, como artefacto
`JHHurtado-Windows-VST3.zip`.

## Instalación en Reaper (Windows)

1. Descarga y descomprime `JHHurtado-Windows-VST3.zip`.
2. Copia la carpeta `JH Hurtado.vst3` a `C:\Program Files\Common Files\VST3`
   (Windows pedirá permiso de administrador).
3. En Reaper: **Options → Preferences → Plug-ins → VST → Re-scan**.
4. Crea una pista, activa la escucha (monitor) con tu guitarra y añade el
   efecto **VST3: JH Hurtado**.

## Compilación manual

Requiere Visual Studio 2022 (C++) y CMake. Ejecuta `compilar-windows.bat`,
o bien:

```bat
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target JHHurtado_VST3
```

JUCE se descarga automáticamente vía FetchContent al configurar.

## Licencia

AGPLv3. Sin marcas ni assets de terceros: todo el DSP y la ventana son código propio.

## Palm mute y distorsiones (v0.2)
Knob **Palm mute**: apriete pre-drive con cap, expansor con detector en limpio
aplicado tras la cabina y realce de púa: definición ataque/hueco medida
-1.0 dB -> +2.6 dB en riff palm-mute 140 bpm, ataque más fuerte.
Knob **Pedal TS** delante y 4 distorsiones: Válvula, Diodo, Fuzz, Moderno.
Preset "Palm mute potente".
Formatos: VST3 y CLAP (Win/Mac/Linux), AU (solo macOS), Standalone.
Instalación CLAP Windows: `C:\Program Files\Common Files\CLAP\`.
