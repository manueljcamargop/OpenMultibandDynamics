# OpenMultibandDynamics

**Compresor y Expansor Multibanda de 5 Bandas Open Source (VST3 / AU / Standalone para macOS y Linux) con Enfoque Pedagógico.**

Inspirado conceptualmente en el flujo de trabajo y parámetros de **Multiband Dynamics** de *Fender Studio Pro* (sin código ni recursos propietarios), diseñado desde cero en C++17 y JUCE 8 para enseñar cómo funciona internamente el procesamiento dinámico multibanda.

---

## Objetivos Pedagógicos

Este proyecto separa limpiamente el **motor DSP en C++ puro** ([`Source/DSP/`](Source/DSP/)) de la interfaz gráfica JUCE ([`Source/UI/`](Source/UI/)), permitiendo estudiar y probar cada bloque matemático de forma aislada:

1. **División de Frecuencias Coherente en Fase (Linkwitz-Riley 4.º Orden + Compensación All-Pass)**:
   - Un error común al construir un multibanda es usar filtros IIR simples que generan cancelaciones de fase al sumar las bandas.
   - En [`FiveBandCrossover.h`](Source/DSP/FiveBandCrossover.h) implementamos filtros **Linkwitz-Riley de 4.º orden (-24 dB/oct)** construidos mediante dos etapas Butterworth de 2.º orden en cascada (`BiquadFilter.h`).
   - Aplicamos filtros **All-Pass de 2.º orden** en las ramas paralelas para igualar la fase entre las 5 bandas (`L`, `LM`, `M`, `HM`, `H`), logrando que la suma sin compresión sea **plana (< 0.05 dB de error en todo el espectro)**.
2. **Dinámica de Doble Umbral en Ventana (`[Low Threshold, High Threshold]`)**:
   - En [`BandCompressor.h`](Source/DSP/BandCompressor.h), la función pura `computeTransferDb()` es compartida exactamente entre el hilo de audio y la gráfica visual [`TransferCurveDisplay.h`](Source/UI/TransferCurveDisplay.h).
   - **Compresión (`Ratio > 1:1`, hasta `20:1`)**: comprime señales entre `Low Threshold` y `High Threshold`, volviendo a pendiente `1:1` por encima de `High Threshold` para preservar transientes extremos.
   - **Expansión / Compuerta (`Ratio < 1:1`, hasta `1:10`)**: atenúa señales que caen por debajo de `High Threshold` hasta alcanzar `Low Threshold`.
   - **Rodilla suave (Soft Knee)** de 3 dB para evitar discontinuidades audibles.
3. **Visualización en Tiempo Real**:
   - Curva de transferencia interactiva con punto de operación en vivo.
   - Medidores por banda codificados por color (**rojo** = atenuación, **verde** = amplificación).

---

## Arquitectura de Señal

```text
Entrada (L/R)
  ├──> Ruta Dry ──────────────────────────────────────────────────┐
  └──> Crossover 5 Bandas LR4 (All-Pass Phase-Aligned)            │
         ├── Banda 0 (L)  ──> BandCompressor[0] ──┐               │
         ├── Banda 1 (LM) ──> BandCompressor[1] ──┤               │
         ├── Banda 2 (M)  ──> BandCompressor[2] ──┼─> Suma (M/S) ─┼─> Mix (Dry/Wet) ──> Salida (L/R)
         ├── Banda 3 (HM) ──> BandCompressor[3] ──┤
         └── Banda 4 (H)  ──> BandCompressor[4] ──┘
```

---

## Parámetros (Referencia Funcional)

| Ámbito | Parámetro | Rango | Descripción |
| :--- | :--- | :--- | :--- |
| **Bandas** | `L, LM, M, HM, H` | 5 bandas | Selección de banda y botones independientes **Mute (M)**, **Solo (S)** y **Bypass (B)**. |
| **Crossovers** | `xover_1 .. xover_4` | `20 Hz – 20 kHz` | 4 frecuencias de cruce ajustables arrastrando las líneas (espaciado mínimo de 1 octava). |
| **Por Banda** | `Low Threshold` | `-60 dB .. 0 dB` | Límite inferior de la ventana de procesamiento dinámico. |
| **Por Banda** | `High Threshold` | `-60 dB .. 0 dB` | Límite superior de la ventana de procesamiento dinámico. |
| **Por Banda** | `Ratio` | `1:10 .. 20:1` | `< 1:1` expansión/compuerta; `1:1` lineal; `> 1:1` compresión/limitación. |
| **Por Banda** | `Gain` | `-36 dB .. +36 dB` | Ganancia de salida lineal post-dinámica (make-up gain). |
| **Por Banda** | `Attack` | `1 ms .. 200 ms` | Tiempo de ataque del detector de envolvente. |
| **Por Banda** | `Release` | `4 ms .. 200 ms` | Tiempo de recuperación del detector de envolvente. |
| **Global** | `Mix` | `0% .. 100%` | Mezcla paralela entre señal seca (Dry) y procesada (Wet). |
| **Global** | `Auto Speed` | `On / Off` | Ajusta dinámicamente Attack y Release según los transientes de la señal. |
| **Global** | `Edit All Relative` | `On / Off` | Al mover un parámetro en una banda, aplica el mismo delta relativo a las otras 4 bandas. |
| **Metering** | `Metering On/Off` | `On / Off` | Activa o desactiva los medidores de nivel y reducción de ganancia. |
| **Metering** | `Range Low / High` | `-120..-12` / `+12..-48 dB` | Rango vertical de visualización de los medidores por banda. |

---

## Compilación para macOS (VST3 / AU Universal Binary)

### Opción 1: Descargar desde GitHub Actions
Cada `push` a `main` ejecuta [`.github/workflows/build.yml`](.github/workflows/build.yml) en `macos-14` y genera el paquete **Universal Binary (`arm64` Apple Silicon + `x86_64` Intel)**:
- `OpenMultibandDynamics.vst3` -> copiar a `~/Library/Audio/Plug-Ins/VST3/`
- `OpenMultibandDynamics.component` (AudioUnit) -> copiar a `~/Library/Audio/Plug-Ins/Components/`

### Opción 2: Compilar localmente en Mac
Requisitos: Xcode Command Line Tools y CMake (`brew install cmake ninja`).

```bash
git clone https://github.com/manueljcamargop/OpenMultibandDynamics.git
cd OpenMultibandDynamics

cmake -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET="11.0"

cmake --build build --target OpenMultibandDynamics_VST3 OpenMultibandDynamics_AU
```

Los artefactos quedarán en `build/OpenMultibandDynamics_artefacts/Release/`.

---

## Pruebas Unitarias de DSP (Sin dependencias de JUCE)

Puedes verificar matemáticamente la coherencia de fase del crossover y las curvas de transferencia en segundos:

```bash
cmake -B build-tests -G Ninja -DBUILD_PLUGIN=OFF -DBUILD_TESTS=ON
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure
```

---

## Licencia y Créditos

- **Licencia**: Software libre bajo **GNU General Public License v3.0 (GPLv3)** ([`LICENSE`](LICENSE)). Gratuito y de código abierto para uso educativo, musical y desarrollo.
- **Autor**: Manuel J. Camargo P. (`manueljcamargop`) y colaboradores de OpenAudioEducation.
- **Framework**: Construido con [JUCE 8](https://juce.com/) (GPLv3) y tecnología VST3 de Steinberg.
- **Referencia conceptual**: Diseño funcional y parámetros inspirados con fines educativos en *Multiband Dynamics* de Fender Studio Pro.
