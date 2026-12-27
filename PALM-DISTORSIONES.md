# Palm mute + distorsiones + formatos (25 dic 2026, v0.2)
Expertos por seccion: DSP, formatos/CI, interfaz, QA audio. Integradas sus correcciones.
- Palm mute: apriete pre-drive capado 150Hz, shelf -3dB, pua +2.5dB, expansor
  detector en limpio adaptativo aplicado tras cabina, suelo escalado.
  Medido riff 140bpm: definicion ataque/hueco -1.0 -> +2.6 dB, ataque 0.153->0.179.
- Pedal TS delante. Distorsiones: Valvula/Diodo/Fuzz/Moderno, soft-clip, DC-blocker,
  fuzz responde a drive, niveles compensados. Preset Palm mute potente.
- Formatos: VST3+CLAP Win/Mac/Linux, AU macOS, Standalone. Workflow matriz listo
  en .github/workflows/build-windows.yml (subirlo requiere permiso workflow:
  la App de Muse no lo tiene, hacerlo en navegador GitHub).
- Prueba final: test_palm + test_completo (afinador exacto, chug 180Hz x0.35,
  gate, delay 320ms, extremos finitos). Compilacion Windows en GitHub Actions.
- Honesto: pluginval/Reaper real y AU/CLAP compilados quedan por verificar en
  cada sistema; .nam sigue sin sonar.
