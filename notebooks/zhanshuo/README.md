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

# Week of 2026-03-16 (Spring Break Modeling): Physical Modeling and Derivation

Started organizing the physical model for the new two-flywheel RailRider direction during spring break. Treated the robot as a single-wheel underactuated system with one drive wheel and two angled reaction flywheels. Instead of writing one full multibody model, separated the robot motion into pitch, roll, and yaw channels so the model could be used later for controller design.

Defined the main generalized coordinates as pitch angle $\alpha$, roll angle $\beta$, and yaw angle $\gamma$. The drive wheel radius is $R$, and the distance from the wheel axle to the body/flywheel center of mass is $r$. Combined the body mass and two flywheels into one body-side mass term,

$$
M = m_b + 2m_f
$$

Used the no-slip wheel condition for the pitch model,

$$
x = R\phi,\qquad \dot{x}=R\dot{\phi}=R\omega
$$

Then wrote the body center of mass position as

$$
x_c = x + r\sin\alpha,\qquad z_c = R + r\cos\alpha
$$

Differentiating gives

$$
\dot{x}_c = \dot{x} + r\dot{\alpha}\cos\alpha,\qquad
\dot{z}_c = -r\dot{\alpha}\sin\alpha
$$

so the center of mass speed becomes

$$
v_c^2
=
\dot{x}_c^2+\dot{z}_c^2
=
\dot{x}^2+2r\dot{x}\dot{\alpha}\cos\alpha+r^2\dot{\alpha}^2
$$

Used this to write the body-side kinetic energy,

$$
T_b
=
\frac{1}{2}M
\left(
\dot{x}^2+2r\dot{x}\dot{\alpha}\cos\alpha+r^2\dot{\alpha}^2
\right)
+
\frac{1}{2}I_{bx}\dot{\alpha}^2
$$

and the drive wheel kinetic energy,

$$
T_w
=
\frac{1}{2}m_w\dot{x}^2
+
\frac{1}{2}I_{wx}\omega^2
=
\frac{1}{2}(m_wR^2+I_{wx})\omega^2
$$

The potential energy term was written as

$$
V = Mgr\cos\alpha
$$

From these energy terms, wrote the reduced pitch dynamics in the wheel-body inverted pendulum form:

$$
(I_{bx}+Mr^2)\ddot{\alpha}
+
MrR\cos\alpha\,\dot{\omega}
-
Mgr\sin\alpha
=
-\tau_w
$$

$$
(I_{wx}+m_wR^2+MR^2)\dot{\omega}
+
MrR\cos\alpha\,\ddot{\alpha}
-
MrR\sin\alpha\,\dot{\alpha}^2
=
\tau_w
$$

These equations were useful because they show that the drive wheel torque $\tau_w$ affects both wheel speed and body pitch. This matches the control problem: the same wheel motor has to handle forward/backward motion and pitch balance at the same time.

Also started deriving the flywheel torque decomposition for the two-flywheel design. Defined differential and common flywheel torque as

$$
\tau_{fd}=\frac{\tau_0-\tau_1}{2},\qquad
\tau_{fc}=\frac{\tau_0+\tau_1}{2}
$$

With the two flywheels mounted symmetrically at about $45^\circ$, projected the reaction torques into roll and yaw:

$$
\tau_{roll}=-\sqrt{2}\tau_{fd}
$$

$$
\tau_{yaw}=-\sqrt{2}\tau_{fc}
$$

This matched the physical idea of the new design: opposite flywheel action mainly controls roll, while same-direction flywheel action mainly controls yaw.

# Week of 2026-03-23: Deriving Roll, Yaw, and Control-Oriented Equations

Continued the modeling work by deriving the roll, yaw, and controller-side equations for the two-flywheel RailRider design. Focused on equations that could later be translated into ESP32 control logic instead of keeping the model purely theoretical.

For roll motion, modeled the robot as tipping about the ground contact line. The gravity torque was written using the body/flywheel mass and wheel mass:

$$
\tau_{g,\mathrm{roll}}
=
g\sin\beta\left[M(r+R)+m_wR\right]
$$

Used the parallel-axis theorem to collect the effective roll inertia:

$$
J_{\mathrm{roll}}
=
I_{by}+M(r+R)^2+I_{wy}+m_wR^2
$$

Then wrote the roll moment balance as

$$
J_{\mathrm{roll}}\ddot{\beta}
=
-\sqrt{2}\tau_{fd}
+
g\sin\beta\left[M(r+R)+m_wR\right]
$$

so

$$
\ddot{\beta}
=
\frac{
-\sqrt{2}\tau_{fd}
+
g\sin\beta\left[M(r+R)+m_wR\right]
}{
I_{by}+M(r+R)^2+I_{wy}+m_wR^2
}
$$

This equation showed the main roll-control requirement: the differential flywheel torque has to overcome the gravity moment when the robot leans.

For yaw motion, used the common-mode flywheel torque as the main steering input. Wrote the effective yaw inertia as

$$
J_{\mathrm{yaw}}
=
I_{bz}+I_{wz}+2m_fl_{cf}^2
$$

Then wrote the yaw moment balance with an extra ground interaction term $\tau_\mu$:

$$
J_{\mathrm{yaw}}\ddot{\gamma}
=
-\sqrt{2}\tau_{fc}
+
\tau_\mu
$$

so

$$
\ddot{\gamma}
=
\frac{
-\sqrt{2}\tau_{fc}+\tau_\mu
}{
I_{bz}+I_{wz}+2m_fl_{cf}^2
}
$$

This was used to justify the common-mode flywheel command for steering. The term $\tau_\mu$ was kept as a lumped uncertainty term because the real yaw behavior depends on wheel-ground contact and friction.

Also derived the center of mass velocity estimate for the pitch/speed loop. Since the encoder measures wheel speed relative to the body, wrote the absolute wheel speed as

$$
\omega = \omega' + \dot{\alpha}
$$

Then the wheel-center velocity is

$$
\dot{x}=R(\omega'+\dot{\alpha})
$$

and the body/flywheel center of mass velocity becomes

$$
V_{\mathrm{COM}}
=
\dot{x}+r\dot{\alpha}\cos\alpha
=
\omega'R+\dot{\alpha}(R+r\cos\alpha)
$$

This estimate is better than using encoder speed alone because it includes the motion caused by body pitching.

Derived the lean feedforward term for turning. For forward speed $V$ and desired yaw rate $\omega_z$, the lateral acceleration is

$$
a_c = \omega_z V
$$

so the ideal lean angle satisfies

$$
\tan\theta = \frac{\omega_zV}{g}
$$

and

$$
\theta = \arctan\left(\frac{\omega_zV}{g}\right)
$$

Used a scaled version for implementation:

$$
\theta_l
=
k_l\arctan\left(\frac{\omega_{zp}V_{\mathrm{COM}}}{g}\right)
$$

Also wrote the roll gravity-compensation term from the roll equation by setting $\ddot{\beta}=0$:

$$
0
=
-\sqrt{2}\tau_{fd}
+
g\sin\beta\left[M(r+R)+m_wR\right]
$$

so

$$
\tau_{fd}
=
\frac{
g\sin\beta\left[M(r+R)+m_wR\right]
}{
\sqrt{2}
}
$$

For tuning, wrote the practical compensation form as

$$
\tau_G
=
k_g g\sin\beta'
\frac{
M(r+R)+m_wR
}{
\sqrt{2}
}
$$

These equations gave the main structure for the later controller: drive wheel for pitch and forward velocity, differential flywheel torque for roll, common flywheel torque for yaw, and extra feedforward terms for turning and gravity compensation.