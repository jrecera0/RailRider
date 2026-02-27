# James's Worklog

[[_TOC_]]

# 2026-02-12: Initial Brainstorming
[Document](https://docs.google.com/document/d/1QM_x9dYRkb4iBhFCPCjthgmRiEJe831lwzL31uhU8gc/edit?tab=t.0#heading=h.2p7qskylwmcu)

Looking into what are the different design constraints we need to think about for the robot. Mainly, factors include:
- Height / Center of Mass
- Mass / Weight
- Maximum Theoretical Tilt Angle
Question: How should we go about constraining these? Once we set the constraints, this sets up constraints for parts and components we will want to use for our actual robot and design...

Let's go ahead and set a few constraints and do some napkin math:
- Max Height: 30cm, and assuming center of mass is roughly center, then the radius for our torque calculation is about 0.15m.
- Max Mass: 2.5kg, motors aren't super heavy and we don't anticipate having an extremely heavy battery or chassis. However the mass of the flywheel might be a bit of a concern.
- Max Tilt: $\pm 45 \degree$ to ensure the robot is very capable of bringing itself back upright. Although this might lead to the requirements for the roll being quite tricky.

Doing some napkin math:
$\tau = r \cdot F = (0.15)(2.5 * 9.81 * sin(45)) = 3.13\text{ Nm}$

This would mean that the absolute minimum torque needed from the motors would be about 3.13Nm... But for safety, we would want double that to prevent motor burnout. So it's more like 6.26Nm.

Potential motor candidate?: [Motor](https://www.digikey.com/en/products/detail/dfrobot/FIT0186/6588528)
Corresponding motor driver: [Driver](https://www.digikey.com/en/products/detail/dfrobot/DFR0601/10279757)

Only issue with this approach with the current constraints is that we would need four of these to actually hit the safety requirement of 6.26Nm. So not so viable... and not to mention some sort of gearbox would be need to mesh all the motors together.

New constraints: Lower max height with decreased mass?
- Max height: 0.2m (COM 0.1m)
- Max mass: 2.0kg
- Max tilt: $\pm 45 \degree$

Napkin math:
$$
\tau = r \cdot F = (0.1)(2.0 * 9.81 * sin(45)) = 1.387\text{ Nm}
$$

With this constraint it would be possible to use two of the FIT motors linked above for the drive wheel since each have a stall torque of 1.669Nm.

Assuming we went through with this... next challenges would be 1.) the wheel being used and 2.) what does the mechanical construction look like? And how does the wheel actually get driven?

See WheelBot for some inspiration, designw as a little complicated though.

Idea: Motor D-Shaft -> Hex Shaft -> Wheel with Hex Hub <- Hex Shaft <- Motor D-Shaft

Issues: We'd need a wheel that had a hex hub, trying to make room for the motors to make this direct drive work would be tricky and the actual CAD might be odd. Not to mention the wheel might need a hub adapter too.

Other things to consider: BMS? Power Distribution? Computer Vision processor?

At the very least, the constraints above might be workable between the max height, mass, and tilt.

# 2026-02-13: Proposal Document Work
High level block diagram:
![High Level Block Diagram](imgs/02-13-26_blckdiag.png)

Generally speaking, even if specific components haven't been selected yet, this should fit the general requirements of our system. Main systems are the flywheel and drive wheel, which will need to have their own sort of sensing so we know the exact speeds of each motor for our control loops. The control system will be handled with the ESP32 and the IMU for sensing the current orientation and tilt of the robot to know how much it needs to correct itself to put itself upright. Power is a different concern since each motor will need to have likely ~12V each, while the actual control subsystem will need 3.3V for sensors and the MCU. There's also the RPi to worry about with the Computer Vision subsystem so we'll need 5V to be supplied there as well.

Tldr: Block Diagram is pretty self explanatory but more specifically outline the different individual components we'll need for connecting all the different parts of our robot together, minus considering the actual packaging of all the parts of the robot. 

# 2026-02-19: Design Discussion with Team
[Document](https://docs.google.com/document/d/1hXud50kAcZfH0jbo-bc8FCHqAZOl4wBraPSR7IJbeE0/edit?tab=t.0)

Ironing out specific design considerations after brainstorming specific requirements...
- Using BRUSHED motors to cut back on cost, as BLDC motors are rather expensive
- Using H-Bridges for motor control also to cut back on cost, as using PWM makes them straightforward to use
- Main thing to note: Need to make sure selected H-Bridge driver will be capable of handling enough current without burning out while allowing our motors to function at max capacity.
- General target of scale of our robot: Medium, about $300-$400 in terms of budget

Updated constraints / considerations:
- $\pm 30 \degree$ tilt
- Size of robot? Agreed on medium.
- How tight of a package are we going to try for?
- How much are we willing to spend?

Cost benefit analysis between small and big robot:
- Small Robot
    - More basic driver boards
    - Cheaper
    - Smaller torque requirement
    - Could get away with higher tilt angle if we’re smart about the mechanical design and motor selection
    - Arguably safer as James is the only one with experience with mechanical design with robots
    - Might be complicated to fit everything into a small package
- Bigger robot
    - Need more expensive and robust motor controller boards and motors
    - Expensive
    - Will have higher overall torque requirement
    - Would likely have to pretty tightly constrain the tilt angle to cut back on torque requirements and cost
    - Cooler :) but higher risk and very high chance of failure

Other thing of note: Batteries and BMS? I have 6V NiCD batteries but their health is questionable. Using these would cut back on cost but they might not be capable in terms of how much power / current they can provide (2.8A as opposed to LiPos being able of providing loads of current). Would constrain our design. Do we want to go LiPo? Chargers and batteries are a bit expensive and not to mention there is a safety concern and the need to make sure we have a safe battery monitoring system if we do use LiPo. Increases PCB complexity.

Various links:
- https://sites.google.com/view/wheelbot/start
- https://github.com/AndReGeist/wheelbot

TA Meeting:
- Extra credit opportunity to get PCB reviewed
- Ordering parts through my.ece might take a bit so be mindful of shipping
- Talk to the machine shop about manufacturing parts of we need, deadline is passed but we could still talk with Jordan
- TA is available for any questions
- Getting in touch with a professor would be good for trying to get additional help with robotics and design details

# 2026-02-20: ESP32 Selection
Q: Which ESP32 do we select? Because there are... a lot of different types. See image below:
![ESP32 Comparison](imgs/02-20-26_esp32.png)

There are a lot of different platforms we could build on top of, but the main key benefit and justification for going ESP32 is that it's a platform I'm familiar with and that I understand the quirks of. I'm no strager to reading the reference manuals and can take the time to figure out each of the hardware pins. With that being said, what's the focus here?
- Speed / Clock of Processor?
- Concurrency with multiple cores?
- Is WiFi / BLE critical?
- How many GPIO pins do we need?
- How much build in storage do we need for our program?
- How many ADC channels are we realistically going to need?

Resource: [Link](https://www.espboards.dev/blog/esp32-soc-options/)

After some thought I do believe the biggest focus for us is going to be us needing as many GPIO pins as possible to make sure we won't be short with the final design. As the final design is still very much up in the air, just having as many pins available to us will work out best. Therefore the ESP32-S3 will work best. And as it turns out, it appears that the ESP32-S3-WROOM-1 is available for us in the E-Shop as well which makes things much easier.

# 2026-02-21: ESP32 Details
Specific documentation and information for working with ESP32:
- Hardware Design Guidelines: https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32s3/index.html
- Crystal Clock not required for our specific ESP32 unless we need to sychronize sensors or need some form of sleep with our board: https://community.platformio.org/t/using-external-xtal-as-clock-source/41353
- By using this, basically the ESP32 just starts to become a breakout board and we don't have to worry as much about some lower level circuitry to make the MCU work
- Datasheet: https://documentation.espressif.com/esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf
- Example layout for PCB design of how we breakout the pins for the ESP32: ![alt text](imgs/02-21-26_breakout.png)
- Pinout of DevkitC: https://randomnerdtutorials.com/esp32-s3-devkitc-pinout-guide/

# 2026-02-24: Attempt at Finalizing Design
[Document](https://docs.google.com/document/d/13y2IFj0PUBytpsF0ZFtgTyivvGQDUN3C6tDzNuMdhvY/edit?tab=t.0#heading=h.mxrtof33ka8a)

Power: Must be capable of outputting 12V for motors, and a cobination of 5V and 3.3V for PCB and Pi
- Using 6V NiMH packs that I already own, each of them are 2800mAh and we can try to put them in a 2S2P configuration to get more current and a voltage closer to 12V for our main bus
- Safety: Have fuses and some sort of switching / arming system, either an XT60 connector or an actual switch
- Using basic buck converters we can buy from amazon to step down the 12V to 5V and 3.3V.
- Note: Might want or need caps by the driver boards to smooth the input voltages going into the motors.

Control System: Pretty much the MCU and the IMU and that's it.
- Using ESP32-S3-WROOM-1... see documentation on espressif for usage
- IMU of choice: ICM-42688-P for accuracy
- Make sure motor has drive wheel encoder included so we have immediate feedback and don't have to figure out how to install an encoder to our system.

Motors: Need one each for the flywheel and for the drive wheel.
- Drivewheel: Ideally, 12V brushed, at least about 100RPM with a torque around 1.6... FIT motors from previous week and brainstorming should fit.
- Flywheel: Need something with high RPM, 775 motors are a good pick for being cheap very fast at the drawback of unfortunately taking a fair bit of current. Also 12V brushed.
- Motor Drivers: Likely IBT-2, they can handle high current... only catch is with the current power system, we might have to delibrately limit how much power the drivers consume so as to not introduce a ton of voltage sag when the system is under load.


Mecahnical Systems / Belt Drive:
- Focused on using HTD 5M timing belts, with a 9mm width since they're better suited for high torque applications. 
- Find some belt gears that could fit some standard shaft diameter sizing... e.g. 5mm bore for the 775 motors since that's their standard size, and then 8mm bore for linear shaft.
- Gear ratio of somewhere around 1:3 or 2:3 should be enough mecahnical advantage for the drive wheel if necessary
- Off the shelf parts with 608 bearings, linear shafts, and shaft collars should be easy enough source and clamp everything in place.
- PETG for 3D printing parts after CAD is done; heat inserts for screwing in M3 screws for all the parts.

# 2026-02-25: Design issues
So turns out just trying to throw out random dimensions and theoretical parts that could fit together doesn't really work because when you start trying to look for... very specifically sized parts, you run into the issue of these parts not existing. For instance: Trying to find components with a 5mm bore simply don't exist so... trying to find components for the 775 motors was something of a nightmare.

Resources on where to get parts:
- GoBILDA: https://www.gobilda.com/
- ServoCity: https://www.servocity.com/

Main observation between these two sites is that GoBILDA seems to be a lot more heavily focused towards catering to FTC compliant parts, whereas ServoCity is a little bit more general (but still pretty heavily focused on FTC catered components).

Initial BOM can be found here: https://docs.google.com/spreadsheets/d/11F1tzMb60GNuQX-u3eMTeGIETYG70GjJCHKEEeHHZVM/edit?gid=1467253717#gid=1467253717

Parts aren't really coming together though so some design decisions might have to be made to make things better fit together. Perhaps the move might be to use GoBILDA instead so that everything can more easily fit together?

Some components of note:
- Wheel: https://www.gobilda.com/3601-series-rhino-wheel-14mm-bore-96mm-diameter/
- Wheel hub: https://www.gobilda.com/1313-series-hyper-hub-8mm-rex-bore/
- Rex Shaft: https://www.gobilda.com/aluminum-rex-shafting/
- Motor: https://www.gobilda.com/5203-series-yellow-jacket-motor-1-1-ratio-24mm-length-8mm-rex-shaft-6000-rpm-3-3-5v-encoder/
- 16T Pulley: https://www.gobilda.com/3417-series-5mm-htd-pitch-set-screw-pinion-timing-belt-pulley-8mm-rex-bore-16-tooth/
- 24T Pulley: https://www.gobilda.com/3417-series-5mm-htd-pitch-set-screw-pinion-timing-belt-pulley-8mm-rex-bore-24-tooth/

I'm thinking if we go ahead and force ourselves to use the ecosystem with GoBilda, that we can put something together that will work for certain at the expense of... money. But at least if we were to use rex shafts it would greatly simplify some of the complexities and problems I've been running into when it comes to not being able to find parts that fit together nicely.

# 2026-02-26: BOM Design Finalization, Rough CAD Layout
After some work with hopping around a number of different sites to make sure I could fit together generic components with some from the GoBILDA ecosystem, finalized BOM has been put together here: https://docs.google.com/spreadsheets/d/11F1tzMb60GNuQX-u3eMTeGIETYG70GjJCHKEEeHHZVM/edit?pli=1&gid=1467253717#gid=1467253717

Key notes:
- Flywheel from GoBILDA might be undersized, but at least it fits directly on the motor shaft that they have being sold in their store. Also there are holes around the edge so in theory more mass could be added to the rim if we needed to change the moment of inertia of the disc.
- LiFePO4 chosen as the battery... Although saving money with my NiMH batteries might work, the current requirement just wouldn't work out with all the motors. 775s take a lot of current, and considering the max continuous draw for the NiMH batteries would be... at most 2.2A, this isn't nearly enough to satisfy the requirement for the motors that want 10's of amps to run at full power. However there's the question of why not LiPo... really I just don't want to have to worry about safety as much so this is a good middle ground for a high enough current battery that works for our application, that's ligher than using a bunch of NiMH batteries. Not a terrible cost, is mostly light, charging isn't a huge hazard and is 100% workable for our system without having an underspecced power source.
- Cost: Because we're using GoBILDA, this will be expensive. Keep in mind shipping times as parts will take a while to arrive

CAD Model Screenshots, mostly just showing packaging and not quite how the chassis will actually form around all the parts:
![CadBack](imgs/02-26-26_cadbackpkg.png)
![CadFront](imgs/02-26-26_cadpkg.png)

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