# James's Worklog

[[_TOC_]]

# 2026-02-19: Design Discussion with Team
Add entries here

# 2026-02-20: ESP32 Selection
<<<<<<< HEAD
<<<<<<< HEAD
This was on my desktop for some reason... might have to tweak.
=======
>>>>>>> 3cff58e (esp32 selection)
=======
This was on my desktop for some reason... might have to tweak.
>>>>>>> d5c7f0f (esp32 selection)

# 2026-03-15: Design Overhaul
After receiving some feedback from Professor Kim, we realized a design overhaul would be needed. Two main notes were given:
- Use two flywheels for holonomic robot control
- Use a rounded wheel so that the unicycle robot is capable of tilting left and right, enabling the ability to turn

Joshua was able to find some additional research online regarding other people who have tried to create a self-balancing unicycle robot similar to ours. Documentation is very limited, as people typically don't try creating a single wheeled robot, but an interesting commonality we saw with other people's approaches was that they all typically used two flywheels, angled at 45 degrees towards the "front" and "back" of the robot (insert diagram here)

There are some pros and cons to going with this sort of approach if we're to overhaul our design. Benefits include:
- Smaller flywheels needed
- Flywheels easier to drive
- Increased steering control allowing for true holonomic driving capability
- Potential easier tuning?

However... some immediate cons are:
- MUCH more expensive, each flywheel assembly is $39.99 + $16.99 + $8.99, or something along those lines. Somewhere around $60 and we'd need to get a SECOND one of these.
- Need to make a new motor mount (admittedly not the end of the world)
- Need to get another motor driver
- EXTREMELY TOP HEAVY (at least with current envisioned cad design)

We could definitely introduce another flywheel, install them at 45 degrees each and allow for much finer turning control and this would work... pretty well. The biggest issue is the fact that this is going to jack up the price of an already overbudget project, as well as create more requirements for us to be capable of driving all the motors. Not to mention... three motors means more current draw which is an additional load for our battery that already isn't super capable. ALSO not to mention, because the assembly can become very top heavy this way (because the drive wheel motor will need much more room), this means that the drive wheel needs MORE torque to balance out the robot which means HIGHER current draw which means more strain on the battery. It's a cascading effect that would essentially fascilitate a very substantial overhaul of a lot of components on the robot.

With that being said, there was a list of supplies and parts given from one person's design and I think it would be beneficial getting an exact list of parts and noting down what specifically is in use. We really want to cut down on cost if at all possible, and if we can get a better idea of a more balanced list of parts in terms of current draw, RPM capability, and motor torque, this would be much preferred.

Some random initial ideas:
- Go back to magical 775 motors, pray we can limit current, figure out how to interface with the 5mm D-Shaft / Pulley
- Use cheaper singular motor drivers (ICM... Something somethings)
- Pivot to LiPo and also pray we can charge safely without causing any dangerous issues... although I think even in the lab there's some safety precautions against using LiPo just because of how volatile they are. And none of us are formally trained in handling these, which is why I had made the switch to LiFePO4 batteries

Idea: what if we used 775 motors for the flywheels specifically? We could current limit them to 12A each from the motor driver... contraint then becomes the battery which only allows for 5 seconds max of 20A current draw. And assuming each motor is running at the allowed maximum current each channel can provide... that's 24A = battery says goodbye after 5 seconds of continuous draw.
- Q: is there a more powerful battery we can use?
- A: LiPo. But requires BMS and is extremely volatile.
- Q: is there a more powerful LiFePO4 battery we can use for cheap?
- A: probably not
- Q: Can we abuse the LiFePO4 battery we have because I think the BMS is questionable at best and just overdraw current?
- A: maybe? It would.... be very, iffy and potentially unsafe

# 2026-03-17: Pin Layout Decisions
## Subsystems
- Drive Wheel
    - One Motor: 1 PWM Signal, 2 DOUT pins to control direction
    - Encoder: Really just hall effect sensors with A/B wires. 2 DIN Pins
- Flywheel(s)
    - ~~Front Motor: 1 PWM Signal, 2 DOUT pins to control direction~~
    - ~~Back Motor: 1 PWM Signal, 2 DOUT pins to control direction~~
    - ~~Encoder(s): assume each motor has an encoder, 2 DIN Pins each, totaling 4 DIN Pins~~
    - CHECK PIN-OUT OF THE NEW MOTORS - THEY HAVE SLIGHTLY DIFFERENT WIRING WHICH RESULTS IN DIFFERENT PIN CONFIGURATIONS. However, it is important that the pins connect to MCPWM capable pins since they're attached to specific hardware on the ESP32 to deliver a signal with the right frequency.
- Battery
    - 3x ADC pin for VRef from the voltage divider to monitor the voltage of each cell
- Rasp. Comms
    - UART1 TX Pin
    - UART1 RX Pin
    - USE THE SPECIFIC HARDWARE PINS
- IMU
    - SPI Communication - USE DEDICATED PINS for SPI2
- Additional Notes
    - IMU needs power input and ground
    - Each flywheel motor needs power input and ground

# 2026-03-18: Part Check
## Drive Wheel
Parts needed off the top of my head:
- Primary screw shaft
- Scooter wheel that will have the bearing be replaced
- Nuts / shaft collars to hold the wheel in place once the bearing has been replaced with a custom "hub"

Side Problem: Redesign will change power requirements. And battery will be very heavy potentially forcing a switch to LiPo which is bad.
- LiPo brainstorming: LiPo is usable, we'll just include 3 more ADC pins to monitor each of the cell voltages for safety, include a panel for general safety to make sure that generally things are safe... We might not have temperature monitoring with the battery but I mean. It should be fine.
- Charger and battery combo can still sit around $60, so totally affordable.