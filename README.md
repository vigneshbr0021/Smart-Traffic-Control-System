# 🚑 Ambulance Priority Intelligence & Adaptive Intersection Signaling System

An edge-computed IoT traffic control system built on the **ESP32** that replaces rigid fixed-timer traffic lights with real-time, demand-driven signaling and instant emergency vehicle preemption (EVP)[span_3](start_span)[span_3](end_span)[span_4](start_span)[span_4](end_span)[span_5](start_span)[span_5](end_span)[span_6](start_span)[span_6](end_span).

## 📌 Overview
Traditional fixed-timer traffic intersections waste fuel, increase idle delays, and block emergency vehicles when traffic backs up[span_7](start_span)[span_7](end_span)[span_8](start_span)[span_8](end_span). This system processes all sensor data locally on an ESP32 microcontroller with **zero cloud dependency** and **sub-second inference latency**, dynamically adjusting green-light durations based on live lane occupancy and immediately clearing lanes when an ambulance approaches[span_9](start_span)[span_9](end_span)[span_10](start_span)[span_10](end_span).

## ✨ Key Features
* **4-Way Adaptive Signal Timing:** Continuously monitors North, South, East, and West approach lanes via Infrared (IR) obstacle sensors and scales green-light duration based on real vehicle demand[span_11](start_span)[span_11](end_span)[span_12](start_span)[span_12](end_span).
* **Instant Bluetooth Emergency Override:** Receives an `"EMERGENCY"` command from a mobile serial app over Bluetooth to immediately freeze cross-traffic and grant a green light to the priority lane[span_13](start_span)[span_13](end_span)[span_14](start_span)[span_14](end_span).
* **Collision-Safe Interlocking:** Enforces a programmatic guardrail with a mandatory yellow transition buffer so conflicting green lights can never fire simultaneously[span_15](start_span)[span_15](end_span)[span_16](start_span)[span_16](end_span).
* **100% Edge-Computed (Offline-First):** Runs entirely locally on the ESP32—no internet connection, cloud server, or subscription required[span_17](start_span)[span_17](end_span)[span_18](start_span)[span_18](end_span).
* **NRF24L01 Wireless Mesh Sync:** Uses low-power 2.4GHz SPI radio transceivers to synchronize timing states across neighboring intersection nodes[span_19](start_span)[span_19](end_span)[span_20](start_span)[span_20](end_span).

## ⚙️ How It Works
1. **Sensor & App Input:** IR sensors monitor lane occupancy while the ESP32 Bluetooth stack listens for emergency override commands[span_21](start_span)[span_21](end_span)[span_22](start_span)[span_22](end_span).
2. **Signal Query & Debouncing:** The ESP32 reads GPIO pins (`34`, `35`, `32`, `33`) and debounces signals to filter out ambient light noise[span_23](start_span)[span_23](end_span).
3. **Edge Logic Evaluation:** Evaluates live lane demand—or immediately aborts standard cycles if `emergencyMode` is triggered[span_24](start_span)[span_24](end_span)[span_25](start_span)[span_25](end_span).
4. **Safety Interlock:** Validates state transitions and enforces a fixed yellow buffer before switching active lanes[span_26](start_span)[span_26](end_span).
5. **Signal Output & Mesh Broadcast:** Updates the 12-LED traffic matrix and broadcasts status updates via NRF24L01[span_27](start_span)[span_27](end_span).

## 🛠️ Hardware & Tools Used
* **Microcontroller:** ESP32 DEVKIT V1 (Dual-core, built-in Bluetooth & Wi-Fi)[span_28](start_span)[span_28](end_span)
* **Sensors:** 4x Infrared (IR) Obstacle Avoidance Sensors (North, South, East, West)[span_29](start_span)[span_29](end_span)[span_30](start_span)[span_30](end_span)
* **Communication:** NRF24L01 2.4GHz Wireless Transceiver Module[span_31](start_span)[span_31](end_span)[span_32](start_span)[span_32](end_span)
* **Display Matrix:** 12x LEDs (4x Red, 4x Yellow, 4x Green) with 220Ω current-limiting resistors[span_33](start_span)[span_33](end_span)[span_34](start_span)[span_34](end_span)
* **Power Filtering:** 10µF Electrolytic Capacitor (for NRF24L01 voltage stability)[span_35](start_span)[span_35](end_span)[span_36](start_span)[span_36](end_span)
* **Firmware & IDE:** C++ (Arduino IDE with ESP32 Board Manager)[span_37](start_span)[span_37](end_span)

## 🚀 Future Roadmap
* **Acoustic Siren Detection:** Microphone frequency analysis for hands-free automatic ambulance detection[span_38](start_span)[span_38](end_span).
* **Edge Computer Vision:** ESP32-CAM integration for automated vehicle classification[span_39](start_span)[span_39](end_span).
* **Multi-Hop Green-Wave Mesh:** Corridor-wide synchronization for continuous emergency clearance[span_40](start_span)[span_40](end_span).
* **Solar-Powered Deployment:** Off-grid operation for rural and infrastructure-constrained intersections[span_41](start_span)[span_41](end_span).

## 👥 Team & Credits
Developed as an Interdisciplinary Problem-Solving Project (`BIPRJ107`) at **East West Institute of Technology**[span_42](start_span)[span_42](end_span):
* **Preetham K Gowda** (`1EW25IC041`)[span_43](start_span)[span_43](end_span)
* **Gagan R** (`1EW25IC011`)[span_44](start_span)[span_44](end_span)
* **Nisarga M** (`1EW25CI033`)[span_45](start_span)[span_45](end_span)
* **Mithan B H** (`1EW25EC090`)[span_46](start_span)[span_46](end_span)
* **Guided by:** Ms. Geetha K[span_47](start_span)[span_47](end_span)
*
