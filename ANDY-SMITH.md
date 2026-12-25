# Andy Smith / Andy Sneap / Andy James: qué nos sirve para JH Hurtado

25 diciembre 2026. Juan pidió averiguar todo sobre «Andy Smith», sus programas y cómo los usa, y buscar código abierto que ayude.

## Quién es probablemente

No aparece un «Andy Smith» relevante como desarrollador de plugins de guitarra ni como productor metal conocido. Hay tres candidatos reales en este contexto:

1. **Andy Sneap — el más probable.** Productor/mezclador británico de metal (Judas Priest, Megadeth, Killswitch Engage, Arch Enemy, Testament, Accept), exguitarrista de Sabbat, estudio Backstage en Derbyshire. El dictado «Smith» encaja como garble de «Sneap» oído en español. Es *el* nombre asociado a sonido de guitarra metal, reamp, IR y plugins de productor.
2. **Andy James — segundo candidato.** Guitarrista británico con suite propia en STL Tones, Tonality: Andy James, justo la familia que Juan venía mirando con Josh Middleton. Si Juan lo vio en la lista de STL, pudo quedarse con «Andy» y cambiar el apellido.
3. **Andy Smith literal:** sin huella en plugins/DSP de guitarra; no hay código ni programas suyos que aprovechar.

## Andy Sneap: programas y cómo los usa

- **Su sonido base:** Peavey 5150/6505 como ampli principal, a menudo mezclado con Marshall JCM800, Krank Revolution o Mesa Dual Recto; cabina con Celestion Vintage 30; un solo Shure SM57 en el centro del cono, a una pulgada de la tela. Graba 4 pistas de guitarra rítmica (2 si hay prisa), a veces dos amplis, dos pistas de cada uno.
- **DI siempre:** «I always record a DI just in case» — graba siempre la señal limpia además del ampli, para poder reamplificar después y elegir ampli en la mezcla. Para alinear el reamp y evitar problemas de fase pone un click en la DI y alinea a ojo por la latencia, o usa Waves InPhase.
- **Filtros:** pasa-altos desde 60–80 Hz y pasa-bajos desde unos 12 kHz en guitarras (otras guías de su sonido citan 80–120 Hz y 8–10 kHz; la idea es la misma: fuera barro abajo y fizz arriba).
- **Su truco famoso, compresión multibanda en graves-medios:** Waves C4 con solo la banda de 120–300 Hz (en entrevista Waves: 135–200 Hz) comprimiendo, para que los chugs graves no se descontrolen ni embarren; hoy también F6 dynamic EQ para lo mismo. Lo usa también en el DI de bajo antes de reamplificar, para controlar el ataque de púa.
- **Plugins que declara usar:** Waves GTR (sobre todo en bajo), C4, F6, InPhase, Q-Clone (capturó un EQ hardware Massenburg para seguir usándolo), Vocal Rider y Doubler en voces. Mezcla primero «in the box» y termina saliendo por su mesa SSL con outboard.
- **Su pack propio:** Andy Sneap EZmix Pack de Toontrack, 50 cadenas preset para EZmix 2, sobre todo guitarra y bajo, tonos emulados y EQ-matched contra sus producciones conocidas. Es comercial cerrado: ni su código ni sus presets/IR se pueden copiar.
- **Kemper:** en diciembre de 2026 Kemper lo cita usando Profiler Native en plugin para reamplificar con sus perfiles viejos y automatizar. También Bogren Digital lo lista entre usuarios de sus Ampknob. Es decir: Sneap hoy trabaja con capturas/perfiles en plugin, igual que la ruta NAM que elegimos.

## Andy James (STL) en breve

Tonality: Andy James modela sus 3 amplis por simulación de circuito desde los esquemas, con pedal Revenant, delay/reverb/lo-fi y mezclador de cabina 3D. Comercial cerrado, como Middleton: ideas sí, código no.

## Código abierto que nos ayuda (con licencia)

- **NeuralAudio** (Mike Oliphant) — MIT. Motor C++ de alto rendimiento para modelos NAM WaveNet/LSTM A1/A2 y RTNeural. Es la pieza para meter capturas .nam en la ranura neuronal de JH Hurtado. https://github.com/mikeoliphant/NeuralAudio
- **NeuralAmpModelerCore** (Steven Atkinson) — MIT. Librería C++ canónica de inferencia .nam. https://github.com/sdatkinson/NeuralAmpModelerCore
- **neural-amp-modeler** — MIT. Entrenador Python y exportador .nam: con esto Juan podría capturar su propio ampli/pedal en el futuro. https://github.com/sdatkinson/neural-amp-modeler
- **RTNeural** (Jatin Chowdhury) — BSD-3. Redes ligeras en tiempo real, base de AIDA-X. https://github.com/jatinchowdhury18/RTNeural
- **AIDA-X** — GPL-3.0: solo reutilizable si el proyecto sigue GPL/AGPL (el nuestro ya es AGPLv3 por JUCE, así que encaja, pero obliga a mantener esa licencia).
- Capturas .nam e IR de terceros tienen licencia propia cada una: no empaquetar ninguna sin permiso; que el usuario cargue las suyas.

## Ideas concretas para JH Hurtado (estilo Sneap, hechas por nosotros)

1. **Preset «Sneap» propio:** canal high-gain tipo 5150 + pasa-altos 80 Hz + pasa-bajos 10–12 kHz + recorte suave 300–500 Hz, listo en un clic.
2. **Control «Chug»:** compresión dinámica solo en 120–300 Hz, el truco C4 de Sneap convertido en un solo knob. Esto no lo tiene Middleton y es marca Sneap.
3. **Doble IR tipo SM57 + MD421:** nuestros dos impulsos proporcionales ya encajan; etiquetar las ranuras «brillo» y «cuerpo» como su mezcla de micros.
4. **Modo reamp/DI:** botón que deja pasar la DI limpia y alinea fase/latencia declarada, pensando en grabar DI en Reaper y reamplificar con el plugin, como hace él.
5. **Mezcla de dos amplis:** dos canales en paralelo mezclables (5150 + JCM800 en su caso), proporción ajustable.
6. **Capturas .nam con NeuralAudio** en la ranura neuronal: es el equivalente abierto a su Kemper Profiler Native.

## Enlaces

- Waves, entrevista y técnicas: https://www.waves.com/metal-mixing-tips-andy-sneap
- Toontrack, su pack: https://www.toontrack.com/product/andy-sneap-ezmix-pack/
- Nail The Mix, deconstrucción de su sonido: https://www.nailthemix.com/andy-sneap
- Kemper Profiler Native con cita de Sneap: https://www.prosoundweb.com/kemper-releases-new-profiler-native-aax-plugin/
- NeuralAudio (MIT): https://github.com/mikeoliphant/NeuralAudio
- NeuralAmpModelerCore (MIT): https://github.com/sdatkinson/NeuralAmpModelerCore
- RTNeural (BSD-3): https://github.com/jatinchowdhury18/RTNeural
