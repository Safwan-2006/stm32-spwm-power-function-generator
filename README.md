# Programmable SPWM Power Function Generator (STM32G070RB)

A microcontroller-based **Sinusoidal Pulse Width Modulation (SPWM) Power Function Generator** built on the **STM32G070RB** (ARM Cortex-M0+) using **STM32CubeIDE**. The system synthesizes high-power **Sine**, **Triangle**, and **Square** waveforms across **1 Hz – 500 Hz** via a 32-bit Direct Digital Synthesis (DDS) engine, modulates them onto a **20 kHz center-aligned SPWM carrier**, and drives an **IRF540N full-bridge MOSFET inverter** through dual **IR2104 half-bridge gate drivers** with **520 ns hardware dead-time**.

---

## System Architecture

```mermaid
flowchart LR
    subgraph UI ["1. User Interface & Control"]
        direction TB
        ENC["EC11 Rotary Encoder<br/>(TIM3 Quadrature + Push Switch)"]
        OLED["SSD1306 OLED Display<br/>(128×64 Real-Time UI)"]
    end

    subgraph MCU ["2. STM32G070RB Synthesis Core"]
        direction TB
        DDS["32-Bit DDS Phase Accumulator<br/>(1 Hz – 500 Hz Frequency Control)"]
        LUT["256-Entry Waveform LUTs<br/>(Sine | Triangle | Square)"]
        PWM["TIM1 Center-Aligned SPWM<br/>(20 kHz Carrier | 520 ns Dead-Time)"]
        DDS --> LUT --> PWM
    end

    subgraph PWR ["3. High-Power Inverter Stage"]
        direction TB
        DRV["Dual IR2104 Gate Drivers<br/>(High/Low-Side Bootstrap Drive)"]
        HBR["IRF540N Full-Bridge<br/>(MOSFET H-Bridge Inverter)"]
        LCF["LC Reconstruction Filter<br/>(20 kHz Carrier Suppression)"]
        OUT(("Filtered Power<br/>Waveform Output"))
        DRV --> HBR --> LCF --> OUT
    end

    ENC -- "Quadrature + EXTI" --> DDS
    DDS -- "I2C (400 kHz)" --> OLED
    PWM -- "Complementary PWM" --> DRV

    style UI stroke:#3b82f6,stroke-width:2px
    style MCU stroke:#10b981,stroke-width:2px
    style PWR stroke:#f59e0b,stroke-width:2px
```

### End-to-End Signal Flow

1. **Control & Telemetry Plane:** Rotating the **EC11 encoder** updates `TIM3` in hardware quadrature mode to tune the output frequency (`1–500 Hz`), while its push switch triggers an interrupt to cycle waveform shapes. Live parameters render at 400 kHz over **I2C** to the **SSD1306 OLED**.
2. **Digital Synthesis Plane:** At every `TIM1` update interrupt (**20 kHz**), the **32-bit DDS phase accumulator** advances by a frequency-proportional tuning word and indexes a **256-entry lookup table** (`spwm_app.c`) to update the center-aligned PWM compare registers (`CCR`).
3. **Power Switching & Filtering Plane:** Complementary PWM channels—protected by **520 ns hardware dead-time** to prevent cross-conduction—drive dual **IR2104** half-bridge drivers, switching the **IRF540N H-bridge** into a low-pass **LC filter** that strips the 20 kHz carrier and recovers a clean high-power analog waveform.

---

## Key Specifications & Features

- **Microcontroller:** STMicroelectronics **STM32G070RB** (ARM Cortex-M0+ core, configured via STM32CubeIDE HAL).
- **Waveform Synthesis (DDS):** 32-bit phase accumulator indexing **256-entry lookup tables (LUTs)** in `spwm_app.c` to generate **Sine**, **Triangle**, and **Square** waveforms from **1 Hz to 500 Hz**.
- **Carrier & Dead-Time:** **20 kHz center-aligned PWM** generated on `TIM1` with complementary channel outputs and **520 ns hardware dead-time** to prevent shoot-through conduction in the MOSFET bridge.
- **Power Stage:** Full-bridge **IRF540N** N-channel MOSFET inverter driven by dual **IR2104** high/low-side gate driver ICs, followed by a low-pass LC reconstruction filter.
- **User Interface:** **EC11 quadrature rotary encoder** (`TIM3` encoder mode + push button) paired with an **I2C SSD1306 128×64 OLED display** for real-time frequency and waveform selection.

---

## Hardware Schematic & Prototype

### Full-Bridge Inverter Circuit Diagram
![H-Bridge Inverter Circuit Diagram](hardware/H-inverter_Circuit_diagram.jpeg)

### Hardware Setup
![Hardware Prototype Setup](hardware/design-cropped.jpeg)

---

## Experimental Results (Oscilloscope Waveforms)

| Sinusoidal Output (SPWM Filtered) | Square Wave Output | Triangle Wave Output |
| :---: | :---: | :---: |
| ![Sine Wave Output](Results/sine-cropped.jpeg) | ![Square Wave Output](Results/sqr-wave-cropped.jpeg) | ![Triangle Wave Output](Results/triangle-wave-cropped.jpeg) |

---

## Repository Structure

```text
├── Core/
│   ├── Inc/
│   │   ├── main.h                          # Pin definitions & HAL peripheral handles
│   │   ├── ssd1306.h                       # SSD1306 OLED driver header
│   │   ├── ssd1306_conf.h                  # I2C peripheral & display resolution config
│   │   └── ssd1306_fonts.h                 # Bitmap font declarations
│   └── Src/
│       ├── main.c                          # System clock, peripheral init & main loop
│       ├── spwm_app.c                      # 32-bit DDS engine, 256-entry LUTs & TIM1 SPWM logic
│       ├── ssd1306.c                       # SSD1306 OLED I2C graphics routines
│       └── ssd1306_fonts.c                 # OLED font lookup tables
├── Results/
│   ├── sine-cropped.jpeg                   # Oscilloscope capture: filtered sine output
│   ├── sqr-wave-cropped.jpeg               # Oscilloscope capture: square wave output
│   └── triangle-wave-cropped.jpeg          # Oscilloscope capture: triangle wave output
├── docs/
│   ├── Arm_Project_Report.pdf              # Complete project report & theoretical derivations
│   └── STM Project.pdf                     # STM32 implementation & testing documentation
├── hardware/
│   ├── H-inverter_Circuit_diagram.jpeg     # IR2104 + IRF540N full-bridge schematic
│   └── design-cropped.jpeg                 # Hardware build photograph
├── stm32cubeide/
│   ├── Arm_project.ioc                     # STM32CubeMX / STM32CubeIDE pinout & clock configuration
│   └── README.md                           # Peripheral & timer configuration guide for the .ioc file
└── README.md
```

---

## Documentation & Reports

- **Full Project Report:** [`docs/Arm_Project_Report.pdf`](docs/Arm_Project_Report.pdf)
- **STM32 Firmware & Design Notes:** [`docs/STM Project.pdf`](docs/STM%20Project.pdf)
- **CubeMX Hardware Configuration Guide:** [`stm32cubeide/README.md`](stm32cubeide/README.md)

---

## Getting Started (Build & Flash)

1. Open **STM32CubeIDE** and import the project or open [`stm32cubeide/Arm_project.ioc`](stm32cubeide/Arm_project.ioc) to inspect or regenerate the HAL initialization files.
2. Ensure all files in `Core/Inc/` and `Core/Src/` are included in the active build target.
3. Build the project (**Project → Build All** / `Ctrl + B`) and flash the binary onto the **STM32G070RB** board via ST-Link (**Run → Debug** or **Run**).
4. Rotate the **EC11 encoder** to adjust the output frequency (`1–500 Hz`) and press the encoder switch to cycle between **Sine**, **Triangle**, and **Square** modes on the SSD1306 OLED.

---

## Author

**Mohammed Safwan M**  
Department of Electronics and Communication Engineering  
Government Engineering College, Thrissur (APJ Abdul Kalam Technological University)
