# Optical Smoke & Fog Obscuration Detector

An embedded optical transmissometer built on **Arduino UNO R3** that detects smoke or fog by measuring laser beam attenuation (650 nm) across a fixed **15 cm (150 mm) optical path** using a photoresistor (LDR) voltage divider and a custom 3D-printed monolithic alignment frame[cite: 4, 5, 6, 15, 16].

---

## Principle of Operation

The system operates as a **line-of-sight obscuration detector** (following the Beer-Lambert attenuation law $I/I_0 = e^{-\sigma L}$)[cite: 6, 16]:

1. **Clean Air (Baseline):** The 650 nm laser beam hits the LDR directly, keeping its resistance low ($\approx 300\,\Omega$) and producing a high analog voltage at `A0`[cite: 6, 8, 16].
2. **Smoke / Fog Presence:** Suspended particles absorb and scatter the beam; less light reaches the sensor, increasing LDR resistance (up to $3\text{–}5\,\text{k}\Omega$) and lowering the voltage read by the ADC[cite: 5, 6, 8].

$$V(A0) = 5\,\text{V} \cdot \frac{10\,\text{k}\Omega}{10\,\text{k}\Omega + R_{\text{LDR}}}$$

At boot (`setup()`), the firmware automatically averages **50 samples** in clean air to establish the `100%` baseline reference and triggers visual and acoustic alarms whenever the signal drops below the configured threshold (default `80%`)[cite: 9].

---

## Hardware & Bill of Materials

* **Microcontroller:** Arduino UNO R3 (5 V logic)[cite: 7]
* **Optical Emitter:** KY-008 / KP-0008 Laser Module (650 nm, 5 V, $< 5\,\text{mW}$)[cite: 7]
* **Optical Receiver:** Photoresistor (LDR, e.g., GL5528) + $10\,\text{k}\Omega$ fixed pull-down resistor[cite: 7]
* **Visual Alarm:** Red LED + $220\,\Omega$ current-limiting resistor[cite: 7]
* **Acoustic Alarm:** Piezo buzzer *(optional $220\,\Omega\text{–}470\,\Omega$ series resistor recommended for softer volume)*[cite: 7]
* **Mechanical Frame:** Custom 3D-printed monolithic bridge (`SensoreNebbia.stl` / `SensoreNebbia.3mf`)[cite: 15, 16]

---

## Circuit Schematic & Pinout

![Circuit Schematic](./SmokeSensor_SCH_SVG.svg)

| Component | Module Pin | Arduino UNO R3 Pin | Notes |
| :--- | :--- | :--- | :--- |
| **Laser KY-008 / KP-0008** | `S` | `D7` | Direct 5 V digital control |
| **Laser KY-008 / KP-0008** | `-` | `GND` | Common ground (`VCC` center pin left NC) |
| **Photoresistor (LDR)** | Lead 1 | `5V` | High side of voltage divider |
| **Voltage Divider Node** | LDR + $10\,\text{k}\Omega$ | `A0` | 10-bit analog input (`0–1023`) |
| **Divider Resistor** | $10\,\text{k}\Omega$ | `GND` | Low side of voltage divider |
| **Red LED (+ $220\,\Omega$)** | Anode / Cathode | `D13` / `GND` | Visual alarm indicator |
| **Buzzer** | `+` / `-` | `D8` / `GND` | Non-blocking melodic double-beep[cite: 7, 8] |

---

## Mechanical Frame (`SensoreNebbia.stl` / `.3mf`)

To ensure repeatable measurements without manual alignment, transmitter and receiver are mounted on a rigid, single-piece 3D-printed bridge frame (`DOC-TEC-SN150 Rev. 2.0`) featuring an open central optical window that prevents droplet accumulation and stray reflections[cite: 15, 16, 17]:

![3D CAD Isometric Model](./docs/cad_isometric.png)
![Longitudinal Cross-Section and Dimensions](./docs/cad_dimensions.png)

### Key Mechanical Specifications
* **Overall Dimensions ($X \times Y \times Z$):** $180.30 \times 12.00 \times 19.00\,\text{mm}$ (~13.8 g in PLA)[cite: 15, 18]
* **Clear TX–RX Span:** $152.30\,\text{mm}$ between towers (~148–150 mm effective lens-to-lens optical path)[cite: 19]
* **Central Optical Window:** $9.00\,\text{mm}$ clear height between two $5 \times 5\,\text{mm}$ parallel longitudinal beams; optical axis centered at $Z = 7.50\,\text{mm}$[cite: 17, 18]
* **TX Tower (Laser KY-008):** $23.00 \times 12.00 \times 19.00\,\text{mm}$ housing with PCB slot, $\varnothing 7.00\,\text{mm}$ brass barrel aperture, rear cable slot ($9 \times 6\,\text{mm}$), and two M2.5 clamping holes[cite: 18]
* **RX Tower (Sensor):** $5.00 \times 12.00 \times 19.00\,\text{mm}$ three-layer chamber with $5.00 \times 5.50\,\text{mm}$ front aperture, $3.00\,\text{mm}$ deep stray-light hood cavity, and two $\varnothing 1.00\,\text{mm}$ rear lead holes[cite: 18]

### Recommended 3D Printing & Assembly Notes
* **Material & Color:** Matte black **PLA** (indoor bench testing) or matte black **PETG / ASA** (outdoor/humid environments) to minimize internal reflections[cite: 20].
* **Print Orientation:** Place flat on the rear face ($Y = 0$, opposite the `15CM` embossing) at `0.20 mm` layer height, `10%` zig-zag infill, and a `5 mm` outer brim[cite: 20].
* **Post-Processing:** Ream the two rear RX lead holes with a `0.9–1.0 mm` drill bit before inserting the sensor leads, and verify laser dot centering at 15 cm before securing components[cite: 19, 21].

---

## Firmware Features

* **Automatic & On-Demand Calibration:** Samples 50 readings on startup in clean air[cite: 9]; send `'r'` over Serial at any time to recalibrate the baseline.
* **Noise Filtering:** Averages 10 consecutive ADC readings per cycle to reject transient fluctuations[cite: 9].
* **Non-Blocking Melodic Alarm:** `gestisciAllarmeAcustico()` uses `millis()` modular timing (`800 Hz` $\rightarrow$ $35\,\text{ms}$ pause $\rightarrow$ `1000 Hz`, repeating every `1050 ms`) without blocking sensor acquisition or serial output.
* **Dual Serial Output (`9600` baud)**[cite: 10]:
  * `#define TEST_MODE 1` $\rightarrow$ Detailed diagnostics on **Serial Monitor** (`A0`, `Rif`, `Soglia`, `% Rif`, `Allarme`).
  * `#define TEST_MODE 0` $\rightarrow$ Clean `luce:...,soglia:...` stream formatted for the **Arduino IDE Serial Plotter**[cite: 9].

---

## Quick Start

1. Assemble the circuit on a breadboard with Arduino powered off[cite: 8, 10].
2. Mount the KY-008 laser and LDR into the TX and RX towers of the 15 cm frame[cite: 10, 17].
3. Upload the `.ino` sketch to Arduino UNO R3 while the optical path is in **clean air** (a short confirmation beep signals calibration completion)[cite: 9, 10].
4. Open **Serial Monitor** or **Serial Plotter** at `9600` baud[cite: 10].
5. Adjust `SOGLIA_FATTORE` (`0.90`, `0.80`, `0.60`) to tune detection sensitivity vs. false-alarm immunity[cite: 10].

---

## Safety Warnings

* **Laser Safety:** Never point the laser beam toward eyes or reflective surfaces along the optical path[cite: 12].
* **Smoke Testing:** Perform smoke/incense tests only in well-ventilated areas using minimal smoke and away from building fire detectors[cite: 7, 12].
