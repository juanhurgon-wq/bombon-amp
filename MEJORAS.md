# JH Hurtado: análisis crítico y mejoras (25 diciembre 2026)

> **Nota de renombre (25 dic 2026):** el plugin antes llamado «Bombón Amp» pasa a llamarse **«JH Hurtado»** a petición de Juan. Cambiados nombre de producto/compañía, título de la ventana, artefacto y códigos internos VST3 (fabricante `JhHu`, plugin `JhHa`); como aún no se ha instalado en ningún Reaper, no se rompe ningún estado guardado. El repositorio de GitHub sigue llamándose `bombon-amp` hasta que el permiso de la App permita renombrarlo a `jh-hurtado`.

Juan pidió sacar lo más avanzado de todo lo investigado (GitHub, Middleton de
STL, Andy Sneap confirmado), analizarlo con crítica y recomendar lo mejor para
mejorar lo que ya existe. Esto es mi orden, por beneficio real dividido por
esfuerzo, no por moda.

## La verdad primero

Nuestro DSP propio (waveshaping + red ligera de juguete) nunca va a sonar como
un 5150 capturado. Middleton y Sneap suenan a ampli real porque parten de
amplis reales: Middleton modela/captura los suyos, Sneap reamplifica con
Kemper. El salto de sonido de verdad no es otro knob: es cargar capturas
**.nam** de amplis reales con motor abierto (NeuralAudio, MIT). Todo lo demás
es pulido. Dicho eso, el pulido de Sneap (filtros + control de graves) mejora
cualquier sonido, también el nuestro, y cuesta poco: por eso va primero en
implementación aunque el .nam sea lo más importante a medio plazo.

## Orden recomendado

### 1. Control de graves estilo Sneap + filtros musicales — HECHO hoy
- **Knob «Chug»**: compresión dinámica solo en 120–300 Hz, el truco Waves C4
  de Sneap en un knob. Es lo que separa un high-gain embarrado de uno apretado
  en mezcla. Middleton no lo tiene; es ventaja nuestra.
- **Pasa-altos (75 Hz) y pasa-bajos (12 kHz)** post-cabina, ajustables: fuera
  barro y fuera fizz, como mezcla Sneap.
- **Apriete pre-drive**: al subir drive sube el recorte de graves antes de
  saturar (65→120 Hz), como un Tube Screamer apretando un 5150.
- **Preset «Sneap metal»** con todo eso puesto, y presets que ya no heredan
  restos del anterior (bug silencioso corregido).
- **IR A «cuerpo» / IR B «brillo»**: la doble IR proporcional ya existía;
  ahora se entiende como mezcla de micros, estilo Sneap/Middleton.
- Probado offline: Chug al 0,8 reduce la energía de ráfagas a 180 Hz al 35 %
  sin tocar el resto; CPU y latencia como antes (~9,5 % en esta VM lenta,
  pico 3,8 ms con IR a 48 kHz).

### 2. Motor .nam con NeuralAudio (MIT) — preparado, siguiente paso grande
Es EL salto de sonido: cargar capturas de 5150, Recto, JCM800 hechas por la
comunidad (Tone3000) o capturar el equipo propio con el entrenador MIT.
Dejado preparado en CMake (`-DJH_ENABLE_NAM=ON`, descarga NeuralAudio);
falta el cargador de archivo .nam en la GUI y conectar la inferencia a la
ranura neuronal. No se empaqueta ninguna captura ajena: cada .nam tiene su
licencia y las carga Juan. Ojo honesto: las capturas suenan al ampli *con los
knobs como estaban al capturar*; nuestro tone stack/EQ/Chug encima es justo
lo que les falta a los reproductores .nam pelados. Ahí ganamos.

### 3. Calibración de entrada — barato y muy rentable, pendiente
Las capturas y el drive dependen de cuánto nivel entra. Un botón «calibrar»
(tocar fuerte, medir pico, fijar ganancia a referencia) evita el error nº 1 de
los amp sims. Middleton/NAM lo resuelven a ojo; nosotros podemos hacerlo bien
con el medidor que ya tenemos. Esfuerzo bajo, beneficio alto.

### 4. Mezcla de dos amplis en paralelo — idea Sneap, esfuerzo medio
Dos canales (p. ej. high-gain + crunch) mezclables en proporción, como su
5150+JCM800. Nuestro DSP ya es por canal; duplicar cuesta CPU x2 en esa
sección. Vale la pena después del .nam (dos capturas mezcladas = firma propia).

### 5. Modo reamp/DI y alineación de fase — útil, no urgente
Botón DI limpia + latencia declarada ya la hay. Sirve si Juan graba DI en
Reaper y reamplifica. Barato; hacerlo cuando compilemos y pruebe en Reaper.

## Humo o prematuro (no hacer ahora)
- **Miles de IR tipo Middleton (3.744)**: eso es biblioteca, no tecnología.
  Con doble IR + cargar las suyas basta; empaquetar IR ajenos es ilegal sin
  permiso.
- **Modelado de circuito por esquemas (Andy James)**: años de trabajo por
  ampli para igualar lo que una captura .nam da gratis.
- **Red neuronal propia entrenada**: sin dataset de ampli real no hay nada que
  entrenar; la ranura actual es un color, no un ampli. No venderla como IA.
- **MIDI learn, standalone, CLAP, móvil**: comodidades; primero que compile
  el VST3 en Windows y suene con su guitarra.
- **Más efectos** (chorus, phaser…): Reaper ya los tiene; el plugin debe
  ganar en ampli+cabina, no en cantidad.

## Estado
Implementado y probado offline hoy: Chug, filtros, apriete pre-drive, preset
Sneap, presets limpios, etiquetas cuerpo/brillo, opción CMake .nam preparada.
Pendiente: compilar VST3 Windows (permiso GitHub App aún pendiente; no se
subió nada), cargador .nam, calibración de entrada, doble ampli, modo DI.
La ventana JUCE sigue sin compilar en ninguna máquina: puede dar errores
menores la primera vez.
