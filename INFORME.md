# Amplificador virtual para Reaper — informe y proyecto «JH Hurtado»

> **Nota de renombre (25 dic 2026):** el plugin antes llamado «Bombón Amp» pasa a llamarse **«JH Hurtado»** a petición de Juan. Cambiados nombre de producto/compañía, título de la ventana, artefacto y códigos internos VST3 (fabricante `JhHu`, plugin `JhHa`); como aún no se ha instalado en ningún Reaper, no se rompe ningún estado guardado. El repositorio de GitHub sigue llamándose `bombon-amp` hasta que el permiso de la App permita renombrarlo a `jh-hurtado`.

*25 de diciembre de 2026. Nota: Juan dijo «amplificador virtual USB»; lo interpreto
como **VST** (plugin para Reaper en Windows), porque USB sería hardware y el resto
de la petición (tipo STL Tones / Neural DSP, ventana, Reaper) apunta a plugin.
Si quería otra cosa, se corrige.*

## Qué se ha construido

Proyecto en `JHHurtado/` (C++17 + JUCE, CMake):

- **Cadena completa**: entrada → puerta de ruido (gate con histéresis) → drive con
  oversampling 4x y waveshaper ADAA → **ranura neuronal** → tone stack
  (graves/medios/agudos/presencia) → **EQ gráfico de 7 bandas con analizador de
  espectro** para encajar frecuencias → **doble IR de cabina con mezcla
  proporcional y alineación de fase** (cancelación de fase al mezclar) → delay →
  reverb → **chute de energía de salida** (boost con saturación) → master.
- **3 canales/voicings propios** (limpio / crunch / high-gain) y control
  **Damping** (respuesta de la etapa: resonancia en graves y presencia).
- **Afinador** integrado (autocorrelación; probado: La2 110 Hz → 110,1 Hz).
- **Carga de IR propios** WAV/AIF/FLAC en dos ranuras; de fábrica, dos cabinas
  sintéticas propias generadas por código (sin IR de terceros).
- **5 presets** de fábrica, estado guardado en la sesión de Reaper (incl. rutas IR).
- **Ventana grande** (1120×700, redimensionable) estilo cabezal oscuro, knobs
  propios, secciones Amplificador / Frecuencias / Cabina / Efectos / Afinador.
  Sin copiar gráficos, nombres ni assets de STL Tones ni Neural DSP.
- Formatos: **VST3 + Standalone** (para tocar sin Reaper). CLAP queda como
  mejora futura (JUCE no lo trae nativo; iPlug2/DPF sí).

### Interpretación de los dictados de Juan
- «redes neuronales para el sonido encajado en las frecuencias, meter
  frecuencias» → ranura neuronal + EQ visible con espectro. La ranura actual es
  una red ligera propia (recurrente de 8 unidades, mezcla ajustable). El salto
  serio es cargar **capturas .nam** con NeuralAmpModelerCore o NeuralAudio
  (ambos MIT): queda como siguiente paso, no incluido aún.
- «impulsos de respuesta de una manera proporcional, chute de energía de salida,
  cancelación» → doble IR con mezcla proporcional de igual potencia, alineación
  de fase por correlación (evita cancelación al mezclar), boost de salida y
  puerta de ruido. Si «cancelación» era otra cosa (p. ej. cancelación de ruido
  adaptativa), se añade.

## Pruebas hechas aquí (Linux)
DSP compilado y renderizado offline con señal de guitarra sintética
(`tests/`, WAV de entrada/salida incluidos):

| Preset | RMS | Pico | CPU (esta VM lenta, mono) |
|---|---|---|---|
| Limpio | 0,146 | 0,63 | 8,8 % tiempo real |
| Crunch neuronal | 0,280 | 0,98 | 9,9 % |
| High-gain | 0,364 | 0,79 | 8,4 % |

- Latencia medida por impulso: 23 muestras sin IR (0,48 ms a 48 kHz);
  con IR, pico a 182 muestras (3,8 ms). El plugin declara su latencia a Reaper.
- En un PC normal la CPU será bastante menor que en esta máquina virtual.
- También se cross-compiló la prueba DSP a **Windows 64-bit**
  (`tests/test_dsp_windows.exe`, PE32+ x86-64) como comprobación de portabilidad.

## Lo que falta, dicho claro
- **El .vst3 de Windows aún no está compilado.** JUCE no se puede cross-compilar
  de forma fiable con MinGW desde Linux, y el código de JUCE descargado aquí no
  pasó una comprobación de seguridad de ejecución, así que no lo compilé sin
  permiso expreso. El código del plugin está completo y el DSP probado, pero la
  ventana JUCE no se ha compilado todavía en ninguna máquina: puede salir algún
  error de compilación menor la primera vez.
- Compilarlo en el Windows de Juan: instalar Visual Studio 2022 Community
  (gratis, con C++) y CMake, y ejecutar `JHHurtado/compilar-windows.bat`.
  Descarga JUCE, compila Release y ofrece copiar el `.vst3` a
  `C:\Program Files\Common Files\VST3`. Después, en Reaper:
  Options → Preferences → Plug-ins → VST → Re-scan, y buscar «JH Hurtado» en FX.
  Son unos 5 minutos de clics más la descarga/compilación (10–20 min la 1ª vez).
- Sin firma digital ni instalador: Windows/Reaper pueden avisar la primera vez.
- Licencia: JUCE es AGPLv3 o comercial; este proyecto queda **AGPLv3** (abierto).
  Si algún día se quiere vender cerrado, hay que pasar a licencia JUCE de pago
  o cambiar de framework (iPlug2, zlib).

## Investigación GitHub: qué hay y qué se puede reutilizar

| Proyecto | Qué es | Licencia | Reutilizable |
|---|---|---|---|
| Neural Amp Modeler (NAM) | Capturas .nam de amplis/pedales, entrenador + core C++ + plugin | MIT | Sí, incluso comercial cerrado, con avisos. Las capturas ajenas tienen su propia licencia |
| NeuralAudio | Motor C++ rápido NAM A1/A2 + RTNeural, calibración | MIT | Sí; recomendado como motor .nam |
| RTNeural | Inferencia LSTM/GRU ligera (AIDA-X, GuitarML) | BSD-3 | Sí |
| AIDA-X | Reproductor modelos .aidax + IR, CLAP/LV2/VST3 | GPL-3.0-or-later | Solo en proyecto GPL |
| BYOD (ChowDSP) | Pedalera modular, modelado de circuitos WDF | GPL-3.0 (librerías sueltas BSD-3) | Plugin solo GPL; librerías BSD sí |
| GuitarML SmartAmp | WaveNet temprano en JUCE | Apache-2.0 | Sí |
| GuitarML Proteus / TS-M1N3 | Capturas con controles condicionados | GPL-3.0 | Solo GPL; copiar la idea, no el código |
| JUCE | Framework plugin/GUI | AGPLv3 o comercial | Según modalidad |
| iPlug2 | Framework ligero, CLAP+VST3 (lo usa el plugin NAM) | zlib-like | Sí, incluso cerrado |
| DPF | Framework Linux, CLAP/LV2/VST3 (base de AIDA-X) | ISC | Sí |
| FFTConvolver | Convolución FFT particionada | MIT | Sí |

Enlaces: github.com/sdatkinson/neuralampmodelerplugin ·
github.com/mikeoliphant/NeuralAudio · github.com/jatinchowdhury18/RTNeural ·
github.com/AidaDSP/AIDA-X · github.com/Chowdhury-DSP/BYOD ·
github.com/GuitarML · github.com/juce-framework/JUCE ·
github.com/iPlug2/iPlug2 · github.com/DISTRHO/DPF · github.com/free-audio/clap

**Qué se puede mejorar hoy (2026):** el motor ya está resuelto (NAM A2 +
NeuralAudio); se gana en la suite alrededor: calibración de nivel de entrada,
gate musical, EQ pre/post con espectro, IR loader serio (doble IR, alineación,
mezcla), afinador, presets con licencias claras, oversampling/ADAA en
saturaciones propias, latencia casi cero y declarada, GUI clara en español y
captura guiada fuera del hilo de audio. Eso es justo lo que JH Hurtado empieza
a hacer; el siguiente paso grande es el motor .nam.

## Referencia: STL Tones Tonality: Josh Middleton
Plugin comercial cerrado (no se puede usar su código, IR, modelos ni marca).
Como referencia de diseño nos sirve mucho:
- **3 amplis high-gain** tipo 5150 Block Letter, Peavey XXX (con interruptor
  *damping*) y Mesa Dual Rectifier Multi-Watt con voicings → en el nuestro:
  3 canales/voicings + control Damping continuo.
- **Cabina con miles de IR** y posiciones de micro, más carga de IR propios →
  en el nuestro: doble IR con mezcla proporcional y carga de WAV propios
  (la biblioteca de IR habría que crearla/comprarla con licencia; no se incluye
  ninguna de terceros).
- **Cadena por secciones**: input / gate / afinador / stomps / amp / cab /
  efectos / MIDI / output, con presets → en el nuestro: mismas secciones en la
  ventana, gate y afinador integrados, presets. MIDI learn queda futuro.
- Lo que **no** nos sirve: sus IR, sus modelos, su nombre y su grafismo.

## Móvil (cancelado por ahora, opción futura)
Juan canceló la app móvil de momento. Si se retoma: guitarra → interfaz USB-C
class-compliant/OTG tipo iRig → móvil, auriculares **con cable** (Bluetooth
mete demasiada latencia para tocar), y mezcla con YouTube en segundo plano
depende de Android y de la interfaz. Latencia real habría que medirla en su
móvil; no se promete ninguna cifra. El DSP ya es código compartido sin
dependencias, listo para una versión Android futura.

## Siguientes pasos propuestos
1. Compilar en Windows con el .bat y probarlo en Reaper con la guitarra real.
2. Motor de capturas .nam (NeuralAudio, MIT) en la ranura neuronal.
3. Biblioteca de IR propios o con licencia clara; presets por estilo.
4. MIDI learn, snapshots y, si se quiere, CLAP vía iPlug2.
