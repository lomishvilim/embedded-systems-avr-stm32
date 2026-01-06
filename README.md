# Embedded Systems Experiments (AVR & STM32)

A small collection of **embedded systems projects** written in C for **AVR** and **STM32**
microcontrollers. These projects focus on low-level hardware interaction, timing, and
interrupt-driven design.

## AVR Projects

### Keypad-Controlled PWM with Interrupts
- Matrix keypad scanning using GPIO
- Multiple interrupt sources (timers and pin-change)
- Software PWM for LED brightness control
- Real-time, ISR-driven design with minimal main-loop logic

### EEPROM-Based PWM Persistence
- Software PWM implemented using timer interrupts
- Non-volatile storage of duty-cycle state using EEPROM
- State persistence across power cycles
- Simple embedded state-machine behavior

## STM32 Projects

### Morse Code LED Output
- GPIO control using STM32 HAL
- Timing-based signal generation
- Character-to-pattern mapping (A–Z, 0–9)
- LED output encoding text in Morse code

### ADC-Controlled PWM Output
- ADC configuration using direct register access
- Analog input mapped to PWM duty cycle
- Software PWM timing logic
- Combination of HAL setup and low-level peripheral control

## Structure
- `avr/` — AVR-based projects
- `stm32/` — STM32-based projects

Each subfolder contains the **application source code**, a **short report** describing the
implementation and behavior, and (for STM32 projects) the corresponding **`.ioc` configuration
file** used to generate the project in STM32CubeIDE.

## Boards / Tooling Notes
- **AVR projects** were developed for an **ATmega328PB board**.
- **STM32 projects** target the **STM32F0 Discovery board**.
- STM32 source files include **STM32CubeIDE / CubeMX auto-generated boilerplate**, such as
  startup code, peripheral initialization, and `/* USER CODE BEGIN ... */` sections.  
  My implementation lives inside the `USER CODE BEGIN` blocks; the surrounding code is
  generated framework code.

---

### Note
This project was done as part of a university course. Because these are very common assignments,
I had to prioritize writing an original solution that wouldn’t trigger plagiarism checks, rather
than fully optimizing style or structure.
