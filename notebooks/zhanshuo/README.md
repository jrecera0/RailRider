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

# Week of 2026-02-16: Early PCB Direction 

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


# Week of 2026-02-23: Continue PCB brainstorming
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

# Week of 2026-03-02: Prepare for Breadboard Demo

Started building the breadboard demo for the first project demonstration. Since the full RailRider platform was not ready yet, used a small temporary car platform to test the basic project: camera detection, Raspberry Pi processing, UART communication, and ESP32 motor control.

Built the demo around two main systems:

- Raspberry Pi computer vision system
- ESP32 control system

The Raspberry Pi side handled the camera stream and object or tag detection. The detection result was sent to the ESP32 as a bounding box instead of a real measured distance. The basic idea was that a larger bounding box means the object is closer, and a smaller bounding box means the object is farther away.

Defined the UART packet from the Raspberry Pi to the ESP32 as:

```text
frame_w,frame_h,bbox_x,bbox_y,bbox_w,bbox_h
```

Defined the no-detection packet as:

```text
-1,-1,-1,-1,-1,-1
```

Used UART2 on the ESP32 for communication with the Raspberry Pi:

- RX on GPIO18
- TX on GPIO17
- Baud rate 115200
- Shared ground between Raspberry Pi and ESP32

Set up the ESP32 side to parse the six comma-separated values from each packet. The parsed data included the camera frame size and the bounding box location and size. The frame size was used to normalize the target area and horizontal position so that the control logic could work based on ratios instead of fixed pixel values.

Used an L298N H-bridge to control the two motors on the temporary car platform. Each motor used two direction pins and one PWM enable pin.

Motor A pins:

- IN1 on GPIO4
- IN2 on GPIO5
- ENA on GPIO6

Motor B pins:

- IN3 on GPIO7
- IN4 on GPIO8
- ENB on GPIO9

Configured ESP32 LEDC PWM with:

- PWM frequency: 1 kHz
- PWM resolution: 8 bit
- Command range: 0 to 255

Added a motor self-test in `setup()` before entering the main loop. The test briefly spins Motor A forward and backward, Motor B forward and backward, and then both motors forward. This was used to check the L298N wiring, motor direction, and PWM output before running the object-following behavior.

Added an MPU-6050 IMU on I2C for yaw-rate feedback:

- SDA on GPIO13
- SCL on GPIO14
- VCC to 3.3 V
- GND to GND
- AD0 low for address 0x68

Added an MPU-6050 self-test that checks the IMU connection and prints yaw-rate readings. The yaw rate was read from the z-axis gyro value and converted using:

```text
yawRate = gz / 131.0
```

Implemented the object-following control using three parts:

- Forward speed from bounding box area ratio
- Steering from bounding box center offset
- Small drift correction from IMU yaw rate

Calculated the bounding box area ratio as:

```text
areaRatio = bbox_w * bbox_h / (frame_w * frame_h)
```

Used the area ratio to choose the base motor speed:

- Stop if area ratio is at least 0.24
- Slow speed if area ratio is at least 0.16
- Very fast speed if area ratio is at most 0.07
- Fast speed for the middle range

Used these speed values in the code:

- Very fast: 220
- Fast: 185
- Slow: 80
- Minimum speed: 80

Calculated steering from the horizontal position of the detected object. The target center was compared with the center of the image frame. If the object was outside the steering deadzone, one motor was sped up and the other motor was slowed down to turn toward the object.

Used the steering settings:

- Steering deadzone: 0.10
- Maximum steering trim: 50

Added a simple gyro correction term using the MPU-6050 yaw rate. This was used to reduce drift while the car was driving straight. The correction was applied in opposite directions to the two motors.

Used the gyro correction setting:

- GYRO_KP = 0.5

Added safety stop behavior in the main loop. If the Raspberry Pi stopped sending packets for more than 300 ms, the ESP32 stopped both motors. Also added a detection hold time so the car would stop if the target was lost for too long.

Used the safety timing values:

- UART timeout: 300 ms
- Near target detection hold: 120 ms
- Far target detection hold: 1200 ms

<video src="Breadboard_demo.mov" controls width="700"></video>

![Breadboard demo showing the temporary object-following car](Breadboard_demo.mov){width=700px}

*Video: Breadboard demo showing the temporary car platform used to test the camera-to-control pipeline. The Raspberry Pi detects the target and sends bounding box data to the ESP32 through UART. The ESP32 then adjusts the L298N motor commands based on the target size and horizontal position.*

Tested the demo as a simplified version of the final robot system. The temporary car did not test self-balancing, but it did test the communication and control structure needed later: Raspberry Pi for higher-level perception, ESP32 for lower-level motor control, and UART as the connection between the two boards.

# Week of 2026-03-02: Finished the Breadboard Demo and Changed to Two-Flywheel System

Finished the breadboard demo work and started shifting the project direction from the earlier single-flywheel robot idea toward a two-flywheel unicycle system. 

Researched similar two-flywheel unicycle robot designs. Found that this type of robot is uncommon on GitHub and general search results, but several examples exist in university-level smart car or robot competitions. The most useful reference was a unicycle robot race video showing a design with two flywheels mounted at about 45 degrees. This structure looked much more capable for turning and balance control than the original one-flywheel idea.

Shared the two-flywheel race reference:

- [Unicycle Robot In Race](https://youtube.com/watch?v=8UNbX0LAHjY&si=z0nne7JucMWPesIj)

Noted that the robot uses two angled flywheels and multiple control loops to turn smoothly. This became an important reference for changing RailRider toward a dual-flywheel system.

Shared additional demo references from similar competition-style unicycle robots:

- [Dual-flywheel unicycle demo reference](https://b23.tv/05AZ1Zu)
- [O-type unicycle robot build reference](https://b23.tv/f1pti6o)

Found that some of these projects are sold as full robot kits with hardware, mechanical CAD, and source code, but they are not fully open source on GitHub. The full kit would be useful, but shipping to the US would take extra time and cost too much for the project schedule. Downloaded and checked the available CAD reference from one of the similar robot designs. Uploaded the CAD material to GitLab so the team could open it in Fusion and inspect the structure. Started using the CAD as a reference for building a rough BOM and understanding how the two angled flywheels and drive wheel were packaged.

Identified several likely hardware directions from the reference design:

- Drive motor: JGB37-520 geared DC motor
- Flywheel motors: two 12 V Nidec BLDC motors
- Drive wheel: small inline skate wheel around 76 mm diameter
- Mechanical structure: compact single-wheel body with two angled flywheels

Shared a possible drive wheel option:

- [BENLIUDH 76 mm inline skate wheels](https://a.co/d/03DzKS6y)

This week mostly focused on finishing the temporary demo and using outside references to update the final robot direction. The main design change was moving from the earlier one-flywheel concept to a two-flywheel system, since the two-flywheel structure seemed more practical for steering, balance correction, and matching the behavior shown in similar unicycle robot demos.

# Week of 2026-03-16 (Spring Break): Doing Physical Modeling

Started organizing the physical model for the new two-flywheel RailRider direction during spring break. Treated the robot as a single-wheel underactuated system with one drive wheel and two angled reaction flywheels. To keep the model usable for control, separated the motion into pitch, roll, and yaw instead of building one large full multibody model.

Defined pitch, roll, and yaw as `alpha`, `beta`, and `gamma`. The drive wheel radius is `R`, and the distance from the wheel axle to the body and flywheel center of mass is `r`. Combined the body mass and two flywheels into one body-side mass term:

```math
M = m_b + 2m_f
```

For the pitch model, started from the no-slip rolling condition:

```math
x = R\phi,\qquad \dot{x}=R\dot{\phi}=R\omega
```

The body center of mass position was written as:

```math
x_c = x + r\sin\alpha,\qquad z_c = R + r\cos\alpha
```

Differentiating gives:

```math
\dot{x}_c = \dot{x} + r\dot{\alpha}\cos\alpha,\qquad
\dot{z}_c = -r\dot{\alpha}\sin\alpha
```

Then the center of mass speed was expanded as:

```math
v_c^2
=
\dot{x}_c^2+\dot{z}_c^2
=
\dot{x}^2+2r\dot{x}\dot{\alpha}\cos\alpha+r^2\dot{\alpha}^2
```

Used this to write the body-side kinetic energy and drive wheel kinetic energy:

```math
T_b
=
\frac{1}{2}M
\left(
\dot{x}^2+2r\dot{x}\dot{\alpha}\cos\alpha+r^2\dot{\alpha}^2
\right)
+
\frac{1}{2}I_{bx}\dot{\alpha}^2
```

```math
T_w
=
\frac{1}{2}m_w\dot{x}^2
+
\frac{1}{2}I_{wx}\omega^2
=
\frac{1}{2}(m_wR^2+I_{wx})\omega^2
```

The potential energy term was:

```math
V = Mgr\cos\alpha
```

From these terms, wrote the reduced pitch dynamics in the wheel-body inverted pendulum form:

```math
(I_{bx}+Mr^2)\ddot{\alpha}
+
MrR\cos\alpha\,\dot{\omega}
-
Mgr\sin\alpha
=
-\tau_w
```

```math
(I_{wx}+m_wR^2+MR^2)\dot{\omega}
+
MrR\cos\alpha\,\ddot{\alpha}
-
MrR\sin\alpha\,\dot{\alpha}^2
=
\tau_w
```

This was useful because it shows that the drive wheel torque affects both wheel speed and body pitch, so the same actuator has to handle forward motion and pitch balance.

Also wrote the basic flywheel torque decomposition for the two-flywheel structure. Defined differential and common flywheel torque as:

```math
\tau_{fd}=\frac{\tau_0-\tau_1}{2},\qquad
\tau_{fc}=\frac{\tau_0+\tau_1}{2}
```

With the two flywheels mounted symmetrically at about 45 degrees, the projected body torques become:

```math
\tau_{roll}=-\sqrt{2}\tau_{fd},\qquad
\tau_{yaw}=-\sqrt{2}\tau_{fc}
```

This matched the physical control idea: opposite flywheel action mainly controls roll, and same-direction flywheel action mainly controls yaw.

# Week of 2026-03-23: Deriving Roll, Yaw, and Control-Oriented Equations

Continued the modeling work by deriving the roll, yaw, and controller-side equations for the two-flywheel RailRider design. Focused on equations that could later be translated into ESP32 control logic.

For roll motion, modeled the robot as tipping about the ground contact line. The gravity torque was written as:

```math
\tau_{g,\mathrm{roll}}
=
g\sin\beta\left[M(r+R)+m_wR\right]
```

Used the parallel-axis theorem to collect the effective roll inertia:

```math
J_{\mathrm{roll}}
=
I_{by}+M(r+R)^2+I_{wy}+m_wR^2
```

Then the roll moment balance becomes:

```math
J_{\mathrm{roll}}\ddot{\beta}
=
-\sqrt{2}\tau_{fd}
+
g\sin\beta\left[M(r+R)+m_wR\right]
```

so:

```math
\ddot{\beta}
=
\frac{
-\sqrt{2}\tau_{fd}
+
g\sin\beta\left[M(r+R)+m_wR\right]
}{
I_{by}+M(r+R)^2+I_{wy}+m_wR^2
}
```

This showed that roll control is mainly a competition between gravity torque and differential flywheel reaction torque.

For yaw motion, used the common-mode flywheel torque as the main steering input. The effective yaw inertia was written as:

```math
J_{\mathrm{yaw}}
=
I_{bz}+I_{wz}+2m_fl_{cf}^2
```

Then the yaw moment balance was:

```math
J_{\mathrm{yaw}}\ddot{\gamma}
=
-\sqrt{2}\tau_{fc}
+
\tau_\mu
```

so:

```math
\ddot{\gamma}
=
\frac{
-\sqrt{2}\tau_{fc}+\tau_\mu
}{
I_{bz}+I_{wz}+2m_fl_{cf}^2
}
```

Kept $\tau_\mu$ as a lumped ground-contact and friction term, since the real yaw behavior depends strongly on wheel-ground interaction.

Also derived the center of mass velocity estimate for the pitch and speed loop. Since the encoder measures wheel speed relative to the body:

```math
\omega = \omega' + \dot{\alpha}
```

Then:

```math
\dot{x}=R(\omega'+\dot{\alpha})
```

and the body center of mass forward velocity becomes:

```math
V_{\mathrm{COM}}
=
\dot{x}+r\dot{\alpha}\cos\alpha
=
\omega'R+\dot{\alpha}(R+r\cos\alpha)
```

This is more useful than encoder speed alone because it includes the extra motion from body pitching.

Derived the lean feedforward term for turning. For forward speed V and desired yaw rate $\omega_z$, the lateral acceleration is:

```math
a_c = \omega_z V
```

so the ideal lean angle satisfies:

```math
\tan\theta = \frac{\omega_zV}{g}
```

and:

```math
\theta = \arctan\left(\frac{\omega_zV}{g}\right)
```

For implementation, wrote the scaled version:

```math
\theta_l
=
k_l\arctan\left(\frac{\omega_{zp}V_{\mathrm{COM}}}{g}\right)
```

Also wrote the roll gravity-compensation term by setting roll acceleration to zero:

```math
0
=
-\sqrt{2}\tau_{fd}
+
g\sin\beta\left[M(r+R)+m_wR\right]
```

which gives:

```math
\tau_{fd}
=
\frac{
g\sin\beta\left[M(r+R)+m_wR\right]
}{
\sqrt{2}
}
```

For tuning, wrote the practical compensation form as:

```math
\tau_G
=
k_g g\sin\beta'
\frac{
M(r+R)+m_wR
}{
\sqrt{2}
}
```

These equations were kept as the control reference for later implementation: drive wheel torque for pitch and forward speed, differential flywheel torque for roll, common flywheel torque for yaw, and feedforward terms for turning and roll gravity compensation.

# 2026-03-26: Bench Testing the Flywheel Motor After Assembly

Bench tested the assembled Nidec 24H055M020 flywheel motor before putting it into the full balancing loop. The goal was to understand the motor input behavior directly on the bench, since the built-in driver board does not behave like a normal brushed motor driver or a normal ESC.

Set up the motor with 12 V power and a shared ground between the motor driver, function generator, and oscilloscope. Used the function generator to drive the speed input with a square wave and used the oscilloscope to verify the actual waveform going into the motor. Kept the direction and brake lines fixed during the test so that only the speed-control input was changing.

# 2026-03-28: Continue Bench Testing

Tested the motor speed input by sweeping the square-wave frequency from very low frequency up to about 26 kHz. The motor did not respond like normal PWM. Changing the duty cycle did not noticeably change the motor behavior, but changing the square-wave frequency did. This confirmed that the speed input should be treated as pulse-frequency modulation, not duty-cycle PWM.

The useful test result was that the motor cared much more about edge timing and frequency than pulse width. A close-to-50 percent square wave behaved more like the expected control signal. This matches the tone-style control method used by other people testing this motor, where the command is basically a square wave with adjustable frequency.

During the sweep, low-frequency input was not useful for startup. The motor responded better once the command was moved into the higher-frequency range. After spin-up, changing frequency produced different motor speeds, but the response was not perfectly linear. The motor tended to change speed in noticeable steps instead of smoothly following every small frequency change. This is important for our flywheel use case because the controller cannot assume that command frequency maps linearly to torque or speed.

Observed some jitter and unstable behavior while testing the assembled flywheel. This was especially important because the flywheel adds inertia to the motor shaft, so any delayed startup or uneven response becomes more obvious. For a reaction wheel, the actuator needs to change angular momentum quickly and predictably, so this motor behavior needs to be handled carefully in firmware.

Used the oscilloscope for two checks:

- Confirmed that the function generator output was actually reaching the motor speed input as a clean square wave.
- Checked that the waveform did not collapse or distort when the motor was powered and spinning.

This helped separate motor-driver behavior from signal-generation problems. If the oscilloscope waveform looked correct but the motor still jittered, then the issue was likely from the motor controller response or the flywheel loading, not from the function generator itself.

The bench test changed the expected ESP32 control approach. A normal LEDC PWM duty command is not the right abstraction for this motor. The firmware should generate a variable-frequency square wave with roughly fixed duty cycle instead of only changing duty cycle at one fixed frequency. The command also needs a controlled ramp rate, because jumping frequency too quickly may make the motor stutter or fail to spin up cleanly.

Also noted that the motor should be tested with the exact flywheel mounted, not only unloaded. The unloaded motor can spin more easily, but the assembled reaction wheel is the actual actuator for the robot. The final control loop needs to account for the real spin-up delay, minimum effective command, and non-smooth speed response under flywheel inertia.

![Testing flywheel motor](Testing_motor.mov)

*Video: Bench test of the assembled Nidec flywheel motor. The test confirmed that the motor responds mainly to pulse frequency instead of duty cycle.*


# 2026-03-31: Starting to Finalize the PCB design: Schematics

The final PCB was redesigned for the two-flywheel system and uses the ESP32-S3-WROOM-1 directly on the board instead of the development board. This revision integrates the MCU, flywheel connectors, drive motor interface, IMU connector, Raspberry Pi UART connector, USB programming port, battery-monitoring inputs, and power circuitry into one compact board. The ESP32 module was placed near the board edge for antenna clearance, and the connectors were arranged around it so each subsystem could route to nearby pins with less trace crossover.

![Final two-flywheel PCB schematic.](pcbschematics.png)
*Final two-flywheel PCB schematic.*



# 2026-04-02: Started the Control System Loop Design

Started the control-system design from the reduced physical model. Split the controller into pitch, roll, and yaw channels instead of treating the robot as one large coupled system. This matched the hardware layout better: the drive wheel has the strongest authority over pitch and forward velocity, while the two flywheels generate body reaction torque for roll and yaw.

Set the first design goal as Task 1, which is stand-still self-balancing. The goal for this stage was not driving or turning yet, but only keeping the robot near the unstable upright position. Used PD-dominant feedback as the starting point because the proportional term gives restoring action from angle error and the derivative term damps the angular-rate response from the IMU.

Separated the control authority as:

- Pitch control: drive wheel command
- Roll control: differential flywheel command
- Yaw control: common-mode flywheel command, added later in Task 2

Kept integral action out of the first inner balance loop because windup could easily make the robot overshoot while falling. Planned to only add integral terms later in slower outer loops, such as velocity regulation, after the basic balance loop worked.

# 2026-04-03: Getting the Equations for the Control Loop

Converted the modeling equations into controller-side equations. For pitch balance, used the drive wheel as the actuator and wrote the stand-still pitch reference as zero:

```math
\alpha^\ast = 0
```

The first pitch control law was written as:

```math
u_p = K_{p,\alpha}(\alpha^\ast - \alpha) - K_{d,\alpha}\dot{\alpha}
```

Here the proportional term reacts to pitch angle error, and the derivative term reacts to pitch rate. This equation was kept simple because pitch behaves like an inverted pendulum, so the drive wheel must quickly move the contact point under the center of mass.

For roll control, used the differential flywheel torque. Started from a feedback-plus-feedforward form:

```math
\tau_{fd}
=
K_{p,\beta}(\beta^\ast-\beta)
-
K_{d,\beta}\dot{\beta}
+
\tau_G
```

For Task 1, the roll reference is also zero:

```math
\beta^\ast = 0
```

Derived the gravity compensation term from the roll model. If roll acceleration is held near zero, the flywheel differential torque has to cancel the gravity moment:

```math
\tau_G
=
k_g g\sin\beta'
\frac{(m_b+2m_f)(r+R)+m_wR}{\sqrt{2}}
```

Kept the compensation scaled by the tuning factor $k_g$ instead of trying to exactly cancel gravity. This should make tuning safer because feedback still handles model error, motor delay, and real mechanical asymmetry.

Also organized the flywheel mixing idea. Differential flywheel action should control roll, and common-mode flywheel action should control yaw:

```math
u_0 = \tau_{fc}+\tau_{fd},\qquad
u_1 = \tau_{fc}-\tau_{fd}
```

At this stage, treated yaw as a later extension because Task 1 mainly needed pitch and roll stabilization.

# 2026-04-04: Finalizing the Task 1 Control Design

Finalized the Task 1 stand-still balancing architecture. The controller was separated into a pitch channel and a roll channel. The pitch channel sends commands to the drive wheel, and the roll channel sends differential commands to the two flywheels.

For pitch, used the IMU pitch angle and pitch angular rate as feedback. The drive wheel command is generated from the pitch error and pitch-rate damping. This loop is responsible for moving the wheel forward or backward to keep the body upright.

For roll, used the IMU roll angle and roll angular rate as feedback. The roll controller combines PD feedback with a gravity compensation term. The result is converted into a differential flywheel command, so the two flywheels react in opposite directions to create a roll correction torque.

Added this Task 1 block diagram to document the control structure:

![Task 1 control architecture](task1_control.jpg)

*Figure: Task 1 stand-still balance controller. The drive wheel handles pitch stabilization, while the two flywheels use differential action for roll stabilization.*

Main Task 1 control structure:

- Pitch reference fixed at zero
- Roll reference fixed at zero
- Drive wheel used for pitch correction
- Differential flywheel command used for roll correction
- No forward velocity command yet
- No yaw steering command yet

Kept Task 1 intentionally simple so the first tuning target is only upright balance. This makes debugging easier because motor direction, IMU sign convention, pitch response, and roll response can be checked before adding motion commands.

# 2026-04-08:Code Design: Subsystem Integration

![Overall firmware architecture](Overall_firmware_architecture.png)

Refactored the firmware into a cleaner subsystem-based structure around `main.cpp`. The control file now only coordinates the main runtime behavior, while the lower-level hardware details are separated into `IMU`, `Encoders`, `Comms`, `PIDController`, and `NidecMotor`.

Integrated the MPU6050 IMU through the custom `IMU` class. The IMU setup scans both 0x68 and 0x69, configures the sensor for 200 Hz sampling, ±250 dps gyro, ±2 g accel, and a DLPF setting. Startup calibration averages 200 samples to calculate roll offset, pitch offset, and gyro bias. The board mounting correction is handled in code by swapping the sensor X/Y axes before computing roll and pitch.

Integrated the encoder interface using interrupt-based count updates. Each encoder ISR triggers on channel A rising edge and reads channel B to determine sign. RPM is recalculated every 50 ms from count delta and PPR. This gives the control loop updated flywheel RPM and drive wheel RPM without blocking the 200 Hz loop.

Integrated UART2 communication through `Comms`. The parser supports two packet types: `P,axis,kp,ki,kd` for live PID tuning and `D,vx,vz` for drive and turn commands. Telemetry is sent as `S,roll,pitch,yaw,driveRPM,flywheelL,flywheelR` at 50 Hz, which keeps the external controller updated without flooding serial bandwidth.

Mapped the motor outputs to fixed ESP32-S3 pins. The drive motor uses L298N inputs on GPIO15 and GPIO16 with LEDC channels 0 and 1. The front and back Nidec flywheels use the `NidecMotor` wrapper, which starts PWM allocation from channel 2 to avoid channel conflict. The wrapper also handles direction changes by stopping first, setting the direction pin, then applying PWM.

# 2026-04-10: Code Design: Main Loop Runtime Flow

![Main loop flow](Main_loop_flow.png)

Implemented the main loop as a gated real-time control path instead of directly writing motor commands every iteration. Each loop first reads IMU data, updates encoder RPM, polls UART commands, and applies any received command before control output is allowed.

The loop has three main protection gates. If IMU data is invalid, `stopAll()` is called and the firmware prints a wait message once per second. If roll or pitch exceeds the safety thresholds, motors are stopped immediately. The current limits are 45 degrees for pitch and 60 degrees for roll. A startup arm delay is also used so the IMU can settle before any motor command is applied.

UART commands are handled before the control update. PID update packets are routed by axis name, such as `pspd`, `pang`, `roll`, `yawr`, `drive`, or `yaw`. Drive command packets update `driveVx` and `driveVz` after constraining both to -1 to 1. This makes it possible to tune gains and send motion commands without reflashing the ESP32.

The loop computes the COM speed estimate before running the controller. The estimate combines drive wheel RPM and pitch angular velocity:

`VCOM = wheelOmega * R + alphaDot * (R + r * cos(alpha))`

Small deadbands are applied to wheel RPM, pitch gyro rate, and final VCOM so encoder noise and IMU drift do not create small unwanted drive commands.

Control execution is rate-limited with `micros()` using `CONTROL_HZ = 200`. If the control tick is ready, the firmware runs either `runTask1()` or `runTask2()` depending on `CONTROL_TASK`. Motor commands then pass through deadzone logic, slew-rate limiting, flywheel shaping, and finally the hardware output functions.



# 2026-04-13: Finalizing the Task 2 Control Design

Extended the controller from stand-still balance to motion control. Task 2 adds forward velocity regulation, turning, yaw-rate control, and flywheel command allocation. Used a cascaded structure because angle stabilization needs to be fast, while speed and steering commands change more slowly.

For forward motion, added an outer velocity loop that generates a pitch reference. Instead of directly commanding drive wheel speed, the controller first compares the desired center-of-mass velocity with the estimated center-of-mass velocity:

```math
\alpha^\ast
=
K_{p,v}(V_{\mathrm{COM}}^\ast - V_{\mathrm{COM}})
+
K_{i,v}\int (V_{\mathrm{COM}}^\ast - V_{\mathrm{COM}})\,dt
```

Used the center-of-mass velocity estimate instead of raw wheel speed:

```math
V_{\mathrm{COM}}
=
\omega'R+\dot{\alpha}(R+r\cos\alpha)
```

This is more useful during balancing because body pitching also contributes to the actual forward motion.

For turning, changed the roll controller from zero-roll regulation to lean-angle tracking. During a turn, the robot should lean into the turn instead of staying perfectly vertical. Used the feedforward lean command:

```math
\theta_l
=
k_l\arctan\left(\frac{\omega_{zp}V_{\mathrm{COM}}}{g}\right)
```

Then used the lean angle as the roll reference:

```math
\beta^\ast = \theta_l
```

Added yaw control using the common-mode flywheel command. Used yaw rate instead of absolute yaw angle for the first version because yaw rate is directly measured from the IMU and avoids heading drift during early testing:

```math
\tau_{fc}
=
K_{p,\gamma}(\dot{\gamma}^\ast-\dot{\gamma})
```

Added this Task 2 block diagram to document the full control structure:

![Task 2 control architecture](task2_control.jpg)

*Figure: Task 2 full controller. The design adds velocity-to-pitch control, lean-angle generation for turning, yaw-rate control, and flywheel command allocation.*

Main Task 2 control structure:

- Outer velocity loop generates pitch reference
- Inner pitch loop drives the wheel motor
- Turning command generates lean-angle reference
- Roll loop tracks the lean angle using differential flywheel torque
- Yaw-rate loop uses common-mode flywheel torque
- Flywheel commands are mixed into left and right motor commands
- Roll authority is prioritized over yaw when the flywheel commands saturate

The final design kept Task 1 as the minimum balance controller and Task 2 as the full motion controller. This made the implementation easier to debug because pitch balance, roll balance, forward motion, and turning could be tested step by step instead of all at once.

# 2026-04-16: Code Design for Task 1 and 2 Control Flow

![Control flow](Control_flow.png)

Completed the two-mode control structure. Task 1 is stand-still balance, while Task 2 extends the same balance code with drive and yaw commands.

For Task 1, `targetPitch`, `targetRoll`, and `targetYawRate` are all set to zero. The drive wheel command comes from the pitch angle PID. The roll correction does not use the drive wheel; it is converted into a differential flywheel command through `computeRollFlywheelCommand()`.

The roll controller uses asymmetric gains depending on roll direction. Positive and negative roll errors use different `KP` and `KD` values, and the proportional gain is increased again when the absolute roll error passes the far and very-far thresholds. A quiet zone is also used, so the flywheels stay off when both roll error and roll rate are small.

The flywheel command is shaped after slew limiting. `shapeFlywheelCmd()` raises small nonzero commands to a minimum effective command because the Nidec motors do not respond reliably to tiny PWM values. The minimum command is also increased when the roll angle is farther from zero. This keeps the flywheel output from getting stuck below the motor’s effective response range.

For Task 2, `driveVx` adds a direct drive PWM term, and `driveVz` becomes the yaw-rate target. The pitch controller still stabilizes the robot while driving. Turning also adds lean feedforward:

`targetRoll = LEAN_K * atan(yawRate * VCOM / g)`

Task 2 mixes flywheel commands using differential roll control plus common-mode yaw control. Roll gets priority first. The code limits the differential roll command, calculates remaining flywheel authority, then limits the yaw common-mode command to that remaining budget. This prevents yaw control from stealing flywheel authority when roll balance needs the full output range.


# 2026-04-17: Finalize the PCB design: Layouts & Ordered on JLCPCB
The layout separated high-current power routing from lower-current signal routing. The 12 V battery and motor traces were made wider, about 60 mil, while the 5 V and 3.3 V rails used about 25 mil traces and normal signal traces used about 10 mil. The USB D$+$ and D$-$ lines were routed as a differential pair to the ESP32 native USB pins. The board also includes a 5 V to 3.3 V regulator, local ESP32 decoupling, BOOT and RESET circuitry, battery-sense resistor dividers, and top and bottom ground pours with stitching vias. Some protection footprints were kept in the design but left as DNP parts for the prototype.

![Final two-flywheel PCB layout font view.](pcblayout_front.png)

*Final front-side PCB layout for the two-flywheel RailRider board. The ESP32-S3-WROOM-1 is placed near the board edge for antenna clearance, with subsystem connectors arranged around it for cleaner routing*


# 2026-04-20: Tuning the Robot Before the Arrival of PCB

Started tuning the self-balancing control code before the custom PCB arrived. The robot was still running from bench wiring, so the main goal was to tune the controller logic and actuator response before moving everything onto the PCB.

Focused on two balance directions first:

- Roll balance through the two Nidec flywheels
- Pitch balance through the drive wheel and L298N

Used the current `main.cpp` and `NidecMotor.h` values as the baseline. Roll tuning was treated as the first priority because the flywheels were the least predictable actuators. The Nidec motors had a minimum useful command, asymmetric response between positive and negative correction, and a delay from spin-up and braking. Because of that, tuning only the PID gains was not enough. The command shaping, small-command cutoff, quiet zone, and slew rate also had to be checked together.

## Roll and Flywheel Balance Tuning

| Variable | Current value | What it does | Increase | Decrease |
| --- | ---: | --- | --- | --- |
| ROLL_ZERO_DEG | 3.0 | Roll equilibrium point. relRoll = roll - rollZero | Shifts balance point one way | Shifts balance point the other way |
| ROLL_KP_POS | 30.0 | Roll angle gain for positive roll error | Stronger correction, stiffer balance | Weaker, softer correction |
| ROLL_KP_NEG | 40.0 | Roll angle gain for negative roll error | Stronger correction on negative side | Weaker negative-side correction |
| ROLL_KD_POS | 0.12 | Roll-rate damping for positive side | More damping, less overshoot | Less damping, more oscillation |
| ROLL_KD_NEG | 0.18 | Roll-rate damping for negative side | More damping on negative side | More oscillation on negative side |
| ROLL_QUIET_DEG | 2.0 | Roll angle quiet zone near equilibrium | Less jitter, but more drift before correction | More active near upright, but more jitter |
| ROLL_QUIET_DPS | 5.0 | Roll angular-speed quiet zone | Motor turns off more easily near stillness | Motor keeps correcting slow motion |
| ROLL_FAR_DEG | 4.0 | Angle where extra roll gain begins | Boost starts later | Boost starts earlier |
| ROLL_VERY_FAR_DEG | 6.0 | Angle where stronger boost begins | Strong boost starts later | Strong boost starts earlier |
| ROLL_CMD_SOFT_MAX | 380.0 | Max roll command before final clipping | More max authority, up to about 400 | Less max authority |
| ROLL_CONTROL_SIGN | 1 | Overall roll correction sign | Flip only if correction direction is wrong | Flip only if correction direction is wrong |
| ROLL_FLYWHEEL_MIX_SIGN | -1 | Makes two flywheels act differentially for roll | Do not tune normally | Only change if flywheel mixing direction is wrong |

## Flywheel Command Shaping and Deadzone

| Variable | Current value | What it does | Increase | Decrease |
| --- | ---: | --- | --- | --- |
| FLY_MIN_EFFECTIVE_CMD_POS | 55 | Minimum useful command for positive flywheel correction | Stronger small-error response | Gentler, but may not overcome motor deadzone |
| FLY_MIN_EFFECTIVE_CMD_NEG | 85 | Minimum useful command for negative flywheel correction | Stronger small-error response on negative side | Gentler, but may be too weak |
| FLY_SMALL_CMD_CUTOFF | 20 | Kills tiny flywheel commands | Less jitter, but more dead/lazy near upright | More sensitive, but more jitter |
| FLY_DEADZONE | 0 | Generic flywheel command deadzone before shaping | Forces minimum command earlier | More direct raw command |
| SLEW_RATE_FLY | 80 | Max flywheel command change per control loop | Faster flywheel command ramp, more aggressive | Smoother, but slower response |
| NIDEC_MAX | 400 | Max software command to Nidec flywheel | Should not go above 400 right now | Reduces max authority |
| NIDEC_PWM_FULL_SCALE | 400 | Full-scale command passed into Nidec wrapper | Usually keep same as NIDEC_MAX | Usually keep same as NIDEC_MAX |

## Pitch and Drive-Wheel Balance Tuning

| Variable | Current value | What it does | Increase | Decrease |
| --- | ---: | --- | --- | --- |
| pidPitchAngle Kp | 10.0 | Pitch angle correction gain for drive wheel | Stronger pitch correction, drive wheel reacts harder | Weaker pitch correction |
| pidPitchAngle Ki | 0.0 | Pitch angle integral correction | Can remove steady bias, but risky | Less drift correction |
| pidPitchAngle Kd | 0.30 | Pitch angular-rate damping | Less pitch overshoot | More pitch oscillation |
| pidPitchSpeed Kp | 4.0 | COM speed loop gain, sets target pitch from speed error | More aggressive speed/position holding | Softer speed correction |
| pidPitchSpeed Ki | 0.0 | Speed loop integral correction | Can reduce slow drift, but may wind up | Less long-term correction |
| pidPitchSpeed Kd | 0.0 | Speed loop damping | Usually not needed first | Usually keep 0 first |
| MAX_PITCH_CMD | 10.0 | Max target pitch angle from speed loop | Allows more lean/drive correction | Limits pitch command, safer but weaker |
| MAX_VCOM_CMD | 0.35 | Max COM velocity command in Task 2 | Faster driving target | Slower driving target |
| DRIVE_DEADZONE | 20 | Minimum drive-wheel command if nonzero | Helps overcome motor deadzone | Gentler but may not move motor |
| SLEW_RATE_DW | 5 | Max drive-wheel command change per loop | Faster drive-wheel response | Smoother but slower |
| DRIVE_SIGN | 1 | Drive command sign | Flip only if drive direction is wrong | Flip only if drive direction is wrong |
| DRIVE_INVERTED | true | Swaps forward/reverse PWM outputs | Change only if drive motor direction is wrong | Change only if drive motor direction is wrong |

## Physical Constants Used in Pitch Speed Estimate

| Variable | Current value | What it does | Increase | Decrease |
| --- | ---: | --- | --- | --- |
| WHEEL_RADIUS_M | 0.070 | Wheel radius used in COM velocity estimate | Larger estimated wheel speed contribution | Smaller estimated wheel speed contribution |
| COM_OFFSET_M | 0.068 | COM offset used in pitch-rate velocity estimate | Larger body pitch contribution to vCom | Smaller body pitch contribution |
| G_CONST | 9.81 | Gravity constant | Do not tune normally | Do not tune normally |

## Task 2 Yaw and Turning Values

| Variable | Current value | What it does | Increase | Decrease |
| --- | ---: | --- | --- | --- |
| pidYawRate Kp | 3.0 | Yaw-rate correction gain | Stronger turning/yaw correction | Weaker yaw correction |
| pidYawRate Ki | 0.03 | Yaw-rate integral correction | More steady yaw correction, but can wind up | Less long-term yaw correction |
| pidYawRate Kd | 0.0 | Yaw-rate damping | Usually not needed first | Usually keep 0 first |
| MAX_ROLL_CMD | 10.0 | Max roll target from lean compensation | More lean allowed in turns | Less lean allowed |
| MAX_YAW_RATE_CMD | 80.0 | Max yaw-rate command | Faster turning | Slower turning |
| LEAN_K | 0.70 | Lean-angle feedforward scale | More lean during turns | Less lean during turns |

## Nidec Motor Wrapper Values

| Variable | Current value | What it does | Increase | Decrease |
| --- | ---: | --- | --- | --- |
| kPwmFreq | 25000 Hz | PWM frequency sent to Nidec control pin | May change motor response/noise | May change motor response/noise |
| kPwmRes | 10 bit | PWM duty resolution | Usually do not tune | Usually do not tune |
| brakePin behavior | brake LOW in stop() | Actively brakes flywheel when stopped or direction changes | Stronger stopping, but can kill flywheel momentum | Releasing brake may keep flywheel spinning smoother |

## Safety and Control Loop Values

| Variable | Current value | What it does | Increase | Decrease |
| --- | ---: | --- | --- | --- |
| CONTROL_HZ | 200 | Control loop frequency | Faster control, more CPU/load | Slower control |
| MAX_SAFE_PITCH_DEG | 45.0 | Pitch safety cutoff | Allows larger pitch before shutdown | Safer, shuts down earlier |
| MAX_SAFE_ROLL_DEG | 60.0 | Roll safety cutoff | Allows larger roll before shutdown | Safer, shuts down earlier |

Tuning order used for the bench setup:

1. Adjust ROLL_ZERO_DEG until relRoll is near zero when the robot is physically upright.
2. Tune ROLL_KP_POS and ROLL_KP_NEG so small roll errors around 1 to 3 degrees produce a clear correction.
3. Tune ROLL_KD_POS and ROLL_KD_NEG to reduce shaking and overshoot.
4. Adjust ROLL_QUIET_DEG, ROLL_QUIET_DPS, FLY_SMALL_CMD_CUTOFF, and FLY_MIN_EFFECTIVE_CMD_POS/NEG to reduce jitter without making the robot too lazy near upright.
5. Tune the pitch loop using pidPitchAngle Kp and Kd, then pidPitchSpeed Kp, DRIVE_DEADZONE, and SLEW_RATE_DW.
6. Leave yaw and turning for later, since standing balance needs to work before Task 2 driving can be meaningful.

The main tuning issue before the PCB arrived was that the flywheel behavior was not only a gain problem. The Nidec motors had a command threshold and asymmetric response, so the controller needed both feedback tuning and command shaping. Roll zero, minimum effective command, and slew rate were treated as equally important as the actual roll PD gains.

# 2026-04-24: Initialization of Running 
Starting the test and run the robot again after pcb arrived.

![Initialization of Running](initialization.mov)


# 2026-04-28: IMU Correction
After the Pi died, we moved the back to breadboard for programming the esp32.
Finally after replacing back to MPU6050, solved the IMU issue, and made progress on IMU correction with all the pitch-roll-yall angles
![Testing IMU](IMU_Correction.mov)

# 2026-04-29: Fried PCB, soldering a new one
Moving the back to breadboard for programming the esp32, but we still want to use the pcb board as a power distribution, so we insert jumper wires into the JST connectors.
While I try to debug the reason flywheel not moving, I accidentally short two 12V pin together, ending up fried the pcb board we had.

![Fried PCB](pcb_real1.jpeg)

*Figure: 12v power trail on the right got burned*

![Fried PCB](pcb_real2.jpeg)

*Figure: Making a new one with battery input and JST connectors*

# 2026-04-30: Testing Moving Forward
Finally got the motors and IMU all working sort of normally after integrating pcb, and made the bot moving forward.
![Testing moving forward](moving_forward.mov)