# Zhanshuo's Worklog

[[_TOC_]]

# Week of 2026-02-02: Initial Research

Pitched the initial idea of building a self-balancing reaction-wheel unicycle robot for the project. After the idea was discussed, organized several reference links in the Discord channel for the team to study.

Shared the Mini-Wheelbot repository as the main reference:

- https://github.com/wheelbot/Mini-Wheelbot/tree/main

Noted that this project includes hardware components, PCB circuits, mechanical files, and code. The PCB material is mostly PDF and Gerber files, so it can be used as a reference, but not directly edited as schematic or layout source files. A custom PCB would still need to be created for our own design.

Shared the Mini-Wheelbot paper:

- https://arxiv.org/pdf/2502.04582

Noted that their control system is much more advanced than our expected scope. The robot uses neural network methods and Bayesian optimization for stabilization instead of only manual PID tuning. Their system can perform aggressive motions such as 180 degree flips, so the control and circuit design are likely too complex to directly copy.

Mentioned that our version should probably simplify the control and hardware while adding modules that match our project goal, such as computer vision and wireless communication.

Shared the larger Wheelbot project as background:

- https://github.com/AndReGeist/wheelbot

Mentioned that this seems to be the larger version related to Mini-Wheelbot. It was not treated as the main reference, but could be useful if more background was needed.

Shared another unicycle robot reference:

- https://github.com/peng-zhihui/ONE-Robot

Noted that this repository includes STM32 firmware source code and 3D mechanical models. The control board circuitry is outdated and not fully available, so it is mainly useful as another firmware and mechanical packaging reference.

# Week of 2026-02-09: Electronics Architecture Planning

Started outlining the electronics architecture for RailRider after the initial reaction-wheel unicycle direction was chosen. Split the system into two main compute units: ESP32-S3 for real-time sensing and control, and Raspberry Pi for higher-level vision and command generation.

Mapped the communication path between the Raspberry Pi and ESP32 through UART:

- Pi TX to ESP32 GPIO18 RX
- Pi RX to ESP32 GPIO17 TX
- Shared GND between Pi and ESP32

Planned the IMU connection around an MPU-6050 module using I2C. The IMU wiring was organized as:

- SDA to GPIO13
- SCL to GPIO14
- VCC to 3.3 V
- GND to GND
- AD0 tied low

Started organizing the motor-side electronics around three actuators: two flywheel motors and one drive wheel motor. The flywheels were planned as 12 V Nidec 24H055M020 brushless motors with built-in driver boards and encoder feedback.

Bench wiring plan for the left flywheel:

- Enable to 3.3 V
- Direction to GPIO5
- Brake to GPIO6
- PFM to GPIO4
- Signal ground to GND

Bench wiring plan for the right flywheel:

- Enable to 3.3 V
- Direction to GPIO8
- Brake to GPIO9
- PFM to GPIO7
- Signal ground to GND

Planned the drive wheel around a JGB37-520 Hall encoder DC geared motor. The motor would be driven through an external L298N H-bridge module for forward and reverse control.

Initial L298N wiring plan:

- IN1 to GPIO15
- IN2 to GPIO16
- ENA to GPIO17
- GND to GND

Separated the electronics into four working blocks for later documentation and PCB planning:

- Sensing: MPU-6050 IMU and encoder feedback
- Computation: ESP32-S3 low-level control
- Communication: Raspberry Pi to ESP32 UART
- Actuation: two flywheels and one drive wheel

# Week of 2026-02-16: Early PCB Direction and One-Flywheel Board Planning

Started planning an early PCB revision for the one-flywheel version of the robot. The goal was to clean up the wiring around the ESP32-S3-DevKitC-1 and make early bench testing easier.

Defined the board as a connector and routing board. The ESP32 dev board stayed as the main controller, while the PCB brought out the important signals to organized headers.

Signals planned for the board included:

- IMU I2C and SPI pins
- Raspberry Pi UART pins
- Encoder feedback pins
- Battery sensing input
- Motor-driver control lines
- 3.3 V, 5 V, and GND distribution


Organized the schematic around connectors instead of complicated onboard circuitry. The board was meant to reduce loose jumper wires and make the system easier to assemble during bench testing.

![Early one-flywheel PCB schematic](pcb_previous_schematic.png)

*Figure: Early one-flywheel PCB schematic. The board routes ESP32-S3-DevKitC-1 signals to subsystem connectors, including IMU, UART, encoder, motor-driver, and battery-sensing connections.*

Placed the ESP32-S3-DevKitC-1 near the center of the layout and arranged the connectors around it by subsystem. This made the wiring easier to follow during early integration.

![Early one-flywheel PCB layout](pcb_previous_layout.png)

*Figure: Early one-flywheel PCB layout. The ESP32 dev board is placed near the center, with subsystem connectors arranged around the board to reduce loose bench wiring.*


# Week of 2026-02-16: Continue PCB brainstorming
Started building our own MCU section around the ESP32-S3-WROOM-1, as shown in figure below. The MCU draft already includes the main ESP32 module, EN and BOOT control, decoupling capacitors, a status LED, and basic UART breakout. This is the first step toward replacing the dev board with a custom onboard controller.
![PCB MCU starting schematic](pcb_mcu.png)

*Figure: Current ESP32-S3-WROOM-1 MCU schematic draft.*

Also drafted the onboard power section, shown in figure below. The goal is to step the battery
voltage (12v) down to 5 V and 3.3 V on the PCB so the board can support the ESP32, logic, and other
subsystems more cleanly. However, this part is still being refined. For safety and easier debugging,
we will likely prioritize using an external buck breakout board first, and keep the onboard power
circuit as a backup option if needed.

![PCB Power starting schematic](pcb_power.png)
*Figure: Current draft of the power conversion section.*