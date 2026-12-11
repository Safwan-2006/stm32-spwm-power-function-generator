
# STM32CubeMX / STM32CubeIDE Configuration (`Arm_project.ioc`)

This directory contains [`Arm_project.ioc`](Arm_project.ioc), the hardware configuration file for the **STM32G070RB** microcontroller used in the Programmable SPWM Power Function Generator.

---

## Configured MCU & Peripherals

| Peripheral / Resource | Configured Mode | Role in System |
| :--- | :--- | :--- |
| **MCU Target** | **STM32G070RBTx** (ARM Cortex-M0+) | Main DDS computation, UI handling, and SPWM carrier generation |
| **TIM1** | Center-Aligned PWM + Complementary Outputs | Generates the **20 kHz SPWM carrier** with **520 ns hardware dead-time** (`DTG`) to drive the dual IR2104 half-bridge drivers safely |
| **TIM3** | Quadrature Encoder Interface Mode | Reads `CH1` and `CH2` pulses from the **EC11 rotary encoder** for smooth frequency tuning (`1–500 Hz`) |
| **I2C** | Fast Mode (`400 kHz`) | Communicates with the **128×64 SSD1306 OLED** display (`ssd1306.c`) |
| **GPIO (EXTI / Input)** | Digital Input with Pull-Up | Reads the EC11 rotary encoder push-button for waveform mode switching (Sine / Triangle / Square) |
| **NVIC** | `TIM1` Update Interrupt Enabled | Triggers periodic 32-bit DDS phase-accumulator updates and duty-cycle register (`CCR`) reloads at the 20 kHz carrier rate |

---

## How to Open & Regenerate Code Safely

1. Launch **STM32CubeIDE** (or standalone **STM32CubeMX**).
2. Open [`Arm_project.ioc`](Arm_project.ioc) via **File → Open File...** (or double-click it inside the Project Explorer).
3. Use the **Pinout & Configuration** and **Clock Configuration** tabs to inspect timer prescalers, `TIM1` ARR/dead-time registers, I2C pins, and encoder mappings.
4. **Before Regenerating Code:** Ensure your custom application files (`Core/Src/spwm_app.c`, `Core/Src/ssd1306.c`, `Core/Inc/ssd1306*.h`) are backed up and that all custom hooks in `main.c` and `main.h` remain strictly inside `/* USER CODE BEGIN ... */` and `/* USER CODE END ... */` blocks so STM32CubeMX preserves them during code generation.
