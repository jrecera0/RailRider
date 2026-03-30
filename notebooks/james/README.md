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

# 2026-02-27: Design Finalized; Design Outline Notes
The following is the copy-paste of the design outline notes I forwarded to Joshua and Varun after working extensively on the design for a few days straight. It outlines more specifics as to why certain components were selected and the thresholds/requirements they introduced in terms of fitment and current draw.

[Document](https://docs.google.com/document/d/10we26uiOBatc1iK6GjqkWpC-ua5rh6_0FLaqQ2bXjqY/edit?pli=1&tab=t.0)

Key constraints of note:
- Max mass 3kg
- Max height 0.3m (30cm)
- Max angle displacement of $\pm 10 \degree$

Also updated block diagram for design submission:
![BlockDesign](imgs/02-27-26_newblckdiag.png)

## Power System

### Components
- LiFePO4 Battery
- LiFePO4 Capable Charger
- Buck Converters
- XT60 Connectors
- Fuse Holder + Fuses
- Capacitors

## Overview
There were a couple constraints here, namely:
- Weight
- Cost
- Current Output
- Safety
There are a lot of different battery chemistries available to us, each with their own benefits and drawbacks and it was tricky finding something that would give us the most amount of performance without breaking the bank. An initial consideration was NiMH batteries because I already have 3 6V packs, but the issue with these is that they’re heavy, bulky, and can’t supply a ton of current. Not to mention - to get anywhere near reasonable power delivery, we would’ve needed a 2S2P configuration, which would’ve meant buying another 6V pack… but then there would’ve been a new issue of having 3 “older” packs and 1 newer pack, leading to cell voltage imbalances which can be dangerous and not great for general battery performance. Overall, not ideal. So after trying to save money by trying to reuse old components I had sitting around, I eventually decided to scrap trying to use these NiMH batteries because they just do NOT provide enough current for our design. The max continuous current they can give is about 2.7A per pack, and even with two in parallel, the 5.4A continuous draw doesn’t satisfy the current draw of our motors so I had to switch course.

Next consideration was LiPO since I know they’re capable of delivering loads of current, but the scare with using LiPO is that I have not personally used LiPOs before and there’s a huge concern about safety. For starters, none of us own a LiPO charger that could safely charge the battery, so a decent, SAFE balance charge would set us back a decent amount of cash (we’d need to have a safe, reputable charger, a battery bag and/or box, and not to mention, a safety plan should the battery malfunction), and not to mention, this would also likely introduce the need to have a safe BMS within our robot as well. While for the weight, these batteries are extremely capable of delivering a lot of current and very very powerful, I don’t want to risk a battery fire from charging or not treating the battery correctly. And the lack of experience of working with these types of batteries makes me a bit uncomfortable so I’ve opted to exclude these as an option, both out of safety and due to cost in order to utilize them safely.

Going back to the constraints - we need something that can output enough current for our motors, doesn’t cost a fortune, and that won’t pose a huge hazard to us without weighing a ton. LiPO is off the table, but there is a “next-best” option: LiFEPO4 batteries. LiFePO4 is a nice middle ground - they’re not quite as capable in spitting out a ton of current like LiPOs are, but they are still very powerful, and not to mention, MUCH safer to use and charge. It’s to my understanding they’re the “safer” version of LiPO batteries. They’re not too expensive, and while they do weigh a little bit, they’re far more capable than the NiMH batteries we were starting out with. The [battery](https://www.amazon.com/Lithium-LiFePO4-Rechargeable-Maintenance-Free-Lighting/dp/B097BRKCQP) I selected on the BOM is capable of 20A peak output so long as it's less than 5 seconds and 10A continuous draw, and given the current draw of our motors (peak 7A and 9A I believe), this is well within spec. Plus, it only weighs about 1.2kg which isn’t super bad… takes up about a third of our weight but this is to be expected - usually the battery tends to be one of the heaviest parts on a robot, and for the performance, this is more than okay. Therefore, we pick LiFePO4 for its high current output, safer battery chemistry, reasonable cost for a safe battery and charger, and its not-so-terrible weight.

The other components are just… standard (ish). XT60 connectors are readily available on DigiKey which should provide an easy interface to connect the battery to everything else within our system (and they’re able to handle high current and are easy to solder cables to), fuses for safety, capacitors for smoothing out voltage dips, and buck converters so that other parts can get 3.3V and 5V (ESP32, RPi, Encoders, IMU)

Note on the buck converters: These ones were specifically selected because they’re capable of delivering a decent amount of current for our use-case, but not horribly overspecced. We can set the output voltage to 3.3V or 5V with just bridging some connections, and without a heatsink, each buck converter is capable of supplying 3A which is more than enough to power either our Pi or our ESP32. These components should not draw a ton of current, and if we do need more than 3A on any given voltage line, we just have to add a heatsink, and the system is capable of doing 5A. The nice thing about using off the shelf buck converters too is that they have additional safety features. For these boards, they have overtemperature detection (70C) and overload protection which is good for our use case if anything goes wrong, reducing complications from if we were to try and include our own buck converters on our own custom PCB.
## Motors + Drivers
Three main parts are selected here:
- Motor for the Flywheel
- Motor for the Drive wheel
- Motor Controller(s) for the motors
For the drive wheel: We need something with a decent bit of torque since it's in contact with the ground and needs to be able to pivot the entire robot. We had a couple of design considerations, including whether or not to use a BLDC or a brushed motor, how much it would cost to get a corresponding motor driver to control said motor, whether or not we needed a gearmotor, and how much torque we needed overall. I’ve opted not to select using a BLDC because they’re a little pricey and if the motor isn’t super expensive… the trouble ends up sourcing a motor controller that doesn’t cost a fortune. This leaves us with brushed motors to select from, ideally from digikey so we can order through ECE. The FIT0186 was selected for this because 1.) it’s available on DigiKey, 2.) Its gear reduction makes it capable of almost 1.8Nm before adding the mechanical advantage of using a belt drive (and with that being said - yes I selected a geared motor because… more torque), 3.) it’s not super expensive 4.) It has an encoder built in which makes it easy to measure the rotational speed of our drive wheel. Overall, it fit our requirements for how heavy and tall we anticipated the robot being, and wasn’t super expensive. Also, the maximum current draw wasn’t super high, with a stall current of 7A, so it fit our use case well. Especially in terms of the output interface too - it uses a 6 mm D-Shaft which turns out, is VERY important. goBILDA has pulleys that interface with this perfectly, so it works well with our final selected ecosystem for the mechanical parts.

As for the Flywheel motor, the key consideration with this is that we needed something that was… again, 1.) cheap, but more importantly, 2.) capable of producing a high RPM. Initially I had considered using a 775 motor - while not super readily available on DigiKey, these motors are sorta… magic. They can spin really fast, can go for as cheap at $15, and are very very versatile. There’s a ton of these available on Amazon and I was trying to make a mechanical system work with these motors for a while. Here’s the problem with them though… Firstly, they can have a pretty high peak current draw, sometimes going up to 15A at stall which would still be within spec for our battery, but uncomfortably high considering our first motor already takes up 7A, which exceeds our 20A-ish cap for the battery. The bigger issue though… is the shaft. You wouldn’t think this is an issue, except 5mm D-Shaft pulleys just do NOT exist. If I looked around enough on Amazon there might’ve been one or two, but their quality would be questionable and not to mention, we’d be paying, like, $20-$30 for a PULLEY. When those parts should cost like, $5. I tried making the 775 motor work for a while but unfortunately, the shaft interface was too prohibitive so I had to scrap it.

The flywheel motor was sorta up in the air until I made the decision to use goBILDA to handle a lot of the mechanical parts for the robot. Again - the shaft was really the biggest issue here so… It would make sense to get a motor that has the exact shaft geometry that works with the pulleys that goBILDA sells. This motor ended up being a 5000 series motor from goBILDA was selected for its high RPM, stall current of 9.2A, and most importantly, having a REX shaft that could directly connect to a Flywheel (for context, a REX shaft is just sorta a… hexagonal shaft). Because of the hexagonal shaft, this meant that we could attach it directly to some of the hubs that goBILDA sells, and then the hub to a flywheel. This simplifies the design a LOT because originally I had thought about using another belt-drive mechanism to spin our flywheel, but  again, trying to find pulleys for a 775 motor wasn’t working. By constraining to having to interface with parts compatible with goBILDA, it made the motor selection much easier, and the mechanism easier too since it can just be a direct drive system, instead of a belt drive system that would require an additional REX shaft, more hub interfaces, bearings… basically it made what would’ve been a slightly more complex belt drive system into something more streamlined and manageable.

The motor controller I picked is the DFR0601 which is a dual motor controller… The main benefit with this one though is that it has a max current PER CHANNEL of 12A (which works out given the stall currents of each of these motors is below this 12A… 9.2A for the goBILDA motor, 7A for the FIT motor), and we get the added advantage of having neater wiring just having to get one motor controller that’s specced well for our motors. It also has adequate heatsinks to make sure the bridge drivers stay cool. Also there’s some additional overheating and overcurrent protection which is good - safety for each part is always a huge plus so nothing goes wrong. Truth be told, there are other motor drivers we could’ve gone with - notably, motor driver boards that use the BTS7960. They’re not super expensive and would’ve landed us within the ballpack of the price of this dual motor controller. Not to mention, they’re capable of handling even higher current draw. However - a dual motor controller is just neater, takes up a smaller footprint and it just so happened to perfectly fit the specs of our system. And this one had a heatsink already built in and a lot of other safety features, so I opted for using this board instead.
## Control System
Nothing to really note here… ESP32-S3-WROOM-1 is selected because we need all the GPIO for the motors and sensors and I’d rather have too many pins than too few, it has WiFi for wireless connectivity, and it’s a platform I’m familiar with. Raspberry Pi is selected for Computer Vision because it’s what we had and isn’t super expensive and an easy platform to develop on for CV.

What is of note is the IMU we picked: the Mikroe-4237. What’s important about it is that it has a ICM-42688, which is very precise and accurate for measuring angle and reports back data quickly for us to be able to process within our MCU. Basically, it’s really accurate and performs well from what I gathered. Gotta have an accurate sensor in order to quickly and precisely get feedback about our system. Also it was readily available on DigiKey. There are much cheaper IMUs that we could’ve sourced… but because we want accuracy and close to real-time data being reported back to our MCU, spending more on an IMU that is performant is a good choice so we have accurate data about the state of our robot.
## Mechanical Parts
THIS was the hardest part with trying to put an entire build / design together. Mainly because we need something that wasn’t too hard to construct, but that wouldn’t be overly expensive either. What would keep happening is that after I would decide on certain components, I would hit a roadblock with being unable to source parts that were capable with interfacing with motor shafts, or it would turn out that finding more “generic” parts from Amazon would end up being MORE expensive than trying to purchase parts from a robotics ecosystem like goBILDA. I was originally hoping that maybe we could get away with just using steel rods or something equivalent, and then sourcing pulleys and belts for cheap from Amazon. After all, steel rod stock from there isn’t super expensive, bearings to allow things to actually rotate would be maybe a few cents a piece, and overall, this should’ve kept costs down. However, there would always be the roadblock of a.) timing pulleys not existing, b.) specific parts being overly expensive, and even when trying to look at other vendors for these sorts of parts….. This proved to be more complicated. Misumi is a little too confusing for me to use and I don’t even think I was able to find the timing pulleys I needed, McMasterCarr is always reliable but 1.) I think their timing belt selection was limited and 2.) that would get VERY expensive VERY fast, if not from the part, from the priority shipping time since they’re more of a “get parts to you as quickly as physically possible” company. At some point after searching around different suppliers looking at prices and trying to find the parts I needed, it was getting too complicated for parts I hadn’t even fully designed / specced out in CAD so I needed to settle on an ecosystem.

Ultimately I did just settle with using parts from goBILDA. The drawback is that certain trivial parts like bearings for their proprietary REX shafts end up being $2.50 a piece, and the shafts themselves only come in specific pre-cut lengths. However - in having to pay more for certain parts, this would streamline the entire process of finding the mechanical parts we needed, minus the 775 motor that I ended up swapping out for one that was compatible. We pay more for specialty parts from them, but it helps us in being 1.) easier to assemble and 2.) giving us the confidence that all the parts will work correctly with one another. Anyways, the list of parts is given below:
### Drive Wheel
- 1x Rhino Wheel
- 1x 4 pack of 8mm REX Shafts (probably about 120mm) (we’ll just use one)
- 1x 6mm D-Bore 16T Belt Pulley (it fits our FIT motor since it has a 6mm D-Shaft)
- 1x 8mm REX Bore 24T Belt Pulley (to connect to the Rex Shaft that has our wheel)
- 2x 2 pack of 8mm Flanged REX Bearings (one for either side of our REX Shaft, and extra in case we need to support our flywheel on the other side)
- 2x 4 pack of REX Clamping Collars (Just to hold everything in place)
- 1x 2 pack of 8mm Polycarbonate Hub (it’s a hub so we can secure the wheel to the REX shaft)
- 1x 50ish tooth belt (actual length is to be determined but we need a belt to connect the two pulleys)
Here’s how the Drive Wheel works: We take one REX shaft, and more or less attach everything to it. One of the Polycarbonate hubs gets attached to the Rhino wheel (since the rhino wheel can’t connect to the shaft immediately), and then will… probably get clamped in place with some of the clamping collars if things are moving around. We also put the 24T pulley on the REX shaft as well to provide a place for the belt to slip around so we can drive the wheel. Finally, on either end of the REX shaft, we put bearings, and those bearings will be mounted on the chassis of the robot so the whole thing is supported. From the 24T belt pulley, that will then get connected with the belt we purchase to the pulley on our FIT motor which has a 16T pulley, and that more or less makes up the entire assembly. If any of this is confusing - just look at the CAD screenshots I sent, it should make a bit more sense there.
### Flywheel
- 1x Steel Flywheel (easy to interface with and gives us a starting flywheel)
- 1x 1313 Series REX Hyper Hub (we need this specific hub because the flywheel has a slightly larger interface than what’s used with those polycarbonate hubs with the drive wheel)
This one is less confusing. You have a flywheel, the flywheel gets bolted to the hub. The hub has a REX hole, and our motor has a REX shaft so we put the two together and its assembled. Easy enough.

## Misc.
All remaining parts are just necessities, like filament, M3 or M4 screws, probably some spade connectors so we can connect to the battery… it’s really just general supplies for assembly. Most of it I think we can source from the lab or from the self service shop, but these shouldn’t be too expensive. It’s just things for fastening things down and assembly. We do need to sanity check that we have everything here… I don’t know if we have all the wire gauges we’ll need for the final assembly, and I only have a finite number of jumper wires but all the parts above are the critical ones. Everything else is just sorta… “glue” if that makes sense. 

## Final CAD Assembly
![frontCADA](imgs/02-27-26_cadfront.png)
![backCADA](imgs/02-27-26_cadback.png)

# 2026-03-02: Team Meeting - Design Document Review
Ironed out specific design details with the team to make sure everyone is on the same page. Assigned who will talk about what for individual sections of the design before our presentation, as well as made sure everyone had a general understanding of what the design was. Also made some notes about next step actions for the project, namely:
- We should try to talk to Professor Kim afterwards, as he has a lot of background in robotics that we don't necessarily have and could give us some invaluable feedback to our project.
- Need to figure out a why how we'll manufacture a custom flywheel, the one from GoBILDA is far too undersized to confidently balance the robot so... we want to be able to make a larger one for our design hopefully.
- Breadboard demo, what are we doing? Parts for our robot will not arrive nearly quickly enough so we will need to put something together from scratch... we were thinking we could use the RPi, set up a basic interface for us to connect to running computer vision, and then using the ECE110 kit, make a very basic self balancing robot of some sort with just two wheels? At the very least we could try for something basic with the 110 kit since those had motors even if it's not what we'll be using for the final product.

# 2026-03-03: Design Presentation Feedback + Brainstorming
Post presentation, feedback from Professor Kim revealed that there was a critical flaw with our robot design. Namely, holonomic drive was not possible with our robot design with the flywheel configuration, and that the robot turning at all actually wouldn't be possible at all due to the flat wheel, as a unicycle's ability to turn actually relies on the wheel footprint being curved. This introduced a few new requirements into our design that we had to think about:
- How do we get the robot to tilt so that we can actually steer the robot around?
- How can we achieve true holonomic turning? Professor Kim had recommended another flywheel but at least with our currrent BOM, this would require much more money and trying to fit in the flywheel someplace would also prove challenging. 

We looked to Professor Kim's research and projects and tried to take some inspiration from them - namely, power solution, how he manufactured some of the mechanical components (looks like primarily 3D printing, using TPU for the drivewheel, and gluing / screwing in sections for the wheelbot). At this point we hadn't made a decision yet on how we would modify the design but we knew that we wanted to definitely enable holonomic drive so we could more easily manuver the robot around, as well as fix the wheel footprint so it would be able to traverse around much more easily too.

Some solutions:
- Print the Rhino wheel ourselves, or at least use a custom rim while using the same mounting hardware with the rex shaft. Model would be easy enough to tweak, and we could fix the footprint at least to be curved for our usecase.
    - Problem: Printing with TPU is hard! And I don't have a lot of experience printing with TPU even if I've been 3D printing for the past 7 years! 
    - Also I don't know if my printer can hold up to it currently since it's currently falling apart, it has yet to completely fail but it's worrying enough to where I'd be iffy trying to learn how to work with TPU on the fly.
    - Also also I don't have a filament drying box which would make TPU printing marginally harder.
- Other solution: Keep the wheel the same, and turn the flywheel towards an entirely different axis. See the below image:
![horzfly](imgs/03-03-26_horzfly.png)
    - The idea here is that the fact that the flat footprint of the drive wheel is wide enough so that the robot won't even tilt to begin with... and then we could just leverage the flywheel laying flat with the horizon to turn in place. This would introduce some maneuverability issues because we wouldn't be able to tilt the robot at all, but at least turning in place would be then made possible. It seems like a dumb solution but it would technically work.

Professor Kim Papers:
- ece.illinois.edu/news/monocycle-robot
- https://ieeexplore.ieee.org/document/10423226

# 2026-03-04: Breadboard Demo Assembly
IMU, ESP32, and RPi were all already owned and/or shipped for us to work on a demo so we met up in the lab to put together a breadboard demo. We realized our initial idea of trying to make a two-wheeled self balancing ECE 110 car wasn't going to work simply because of the chassis assembly, and trying to tape/secure the motors or wheels to one another wasn't going to work. However, in the interest of time, we decided to try creating some sort of basic control loop where a car made out of parts from an ECE 110 kit would try to drive itself to a specific set distance away from a detected AprilTag that would be put on a box for the robot to view. The general outline is as follows:

- ECE 445 Demo Project
    - Two Systems: Computer Vision, Control
    - Computer Vision
        - Handled by Raspberry Pi
        - Camera options:
            - Borrow* from InSPIRE
            - Use Phone as Camera
        - General Logic...
            - Take input camera stream into code
            - Find specific object or tag
            - Depending on how large or small that object is within the frame, it is either classified as "close" or "far" from the robot (and the speed of the robot should be scaled accordingly)
        - UART Communication
            - Data goes FROM Pi TO ESP32
            - Reported data from pi should be:
                - Current Camera Frame dimensions
                - Current dimensions of bounding box of detected object (math gets handled on ESP32)
        - (Need to do all installation for Raspberry Pi OS)
    - ESP32 
        - Control Loop
            - High level: Based on how "close" the detected object is, we will either speed up or slow down the car.
        - To vary speed, need to vary the PWM signal from the microcontroller.
        - Just need to control the H-Bridge.

In short, use CV to find tag, determine how far away robot is from tag, and use robot to position itself accordingly based on how close or far it thinks the tag is. Use both the RPi and ESP32 to split apart tasks between vision and control loop.

Logistics-wise, I reached out to the team regarding trying to find a specific time to meet weekly since work was still sporadic from team members due to inconsistent availability between all three of us, and schedules not lining up. 

Important links (already in previous entries):
- https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html
- ArUco marker tracking tutorial: https://www.geeksforgeeks.org/computer-vision/detecting-aruco-markers-with-opencv-and-python-1/
- Pin Layout of DevKitC1: ![devkit](imgs/03-04-26_devkit.png)

# 2026-03-05: DevBoard PCB Design + Breadboard Demo Work
I'm taking over work for the PCB so that it can get submitted in time before the round two orders close. Problems:
- Devkit can only exclusively be powered from the micro-b port, 3.3V via GPIO, or 5V via GPIO. This is a little problematic depending if we wanted this version of the PCB to be usable for the final version of our robot because all power would have to come externally from the battery... so trying to troubleshoot this was tricky.
- Removed requirement for accepting external power... It's just a breakout board specifically for our devkit now just so we can get our PCB in and ordered sooner rather than later.
- PCB Images:
![schem](imgs/03-05-26_pcbsch.png)
![layout](imgs/03-05-26_pcblay.png)

Additional PCB Board Notes taken:
## PCB Design
Need to be mindful of:
- Bootstrapping Pins:
    - GPIO0 - Controls boot mode after the reset button is released. By default GPIO0 is HELD WEAKLY HIGH and has a logical value of 1, unless a pull-up resistor is used.
    - GPIO46 - By default is HELD LOW. Also used to control the boot mode after the reset button is released. By default, it is allowed to hold any value on boot UNLESS GPIO0 is ALSO HELD LOW. Then GPIO46 should NOT BE HELD LOW AS WELL UNLESS we want to boot in an alternative mode.
    - GPIO45 - Responsible for controlling SPI voltage - by default is HELD LOW on boot, NEEDS to be kept at 0 at boot so SPI functions at 3.3V (see page 15 on WROOM docs)
    - GPIO3 - Selects JTAG signal source… By default it has a FLOATING VALUE (could be bad if we need it to be held low or high to a connected component, or we just don’t use this pin period). In terms of JTAG - by default it is ignored with the default EFUSE values on the board.
    - GPIO35, GPIO36, GPIO37 - Unusable on the dev-kit because they’re connected to PSRAM… Not really bad in terms of needing to hold to a specific value on boot, I just don’t think we can use them at least with our devkit.

Specific Interfaces needed:
- 1x SPI: To communicate with the IMU
- 1x UART: To communicate with the Raspberry Pi
- 4x GPIO for ISR: 4 GPIO pins capable of system interrupts; these are used for detecting the rising and falling edges of the encoders on each of the motors
- 2x PWM: Each PWM signal control the output current/power fed to the motors at the motor controller
- 4x GPIO: 4 GPIO pins capable of just basic digital HIGH/LOW output in order to control the direction in which the motors should be spinning.
    - The 2X PWM and 4X GPIO should be grouped together for the motor driver
- 1x ADC Pin: One pin capable of reading a floating voltage from a resistor divider circuit to roughly measure the current charge of our battery.

Might need some additional breakout for distributing the 3.3V and 5V to all of our different sensors?


Breadboard Demo Work: Worked on the computer vision code for getting ArUco tag detection fully functional, code was mostly trivial as dictionary is build into OpenCV and isn't computationally intense for most computers to accomplish. Camera feed was set up with a python Flask server, and pi was configured to broadcast its own AP for us to connect to the car wirelessly. Once computer vision was confirmed to be functional, UART communication was tested between the ESP32 and the Raspberry Pi, which was mostly trivial to get working as well as long as a common baud rate was set between the two devices.

Code upload test to ensure PlatformIO setup was working correctly:
![basicWork](imgs/03-05-26_basicwork.png)

UART Test:
![uart](imgs/03-05-26_uart.png)

Flask Server Test:
![flask](imgs/03-05-26_flask.png)

Computer Vision Test with ArUco Tag:
![alt text](imgs/03-05-26_cv.png)

As this is already a decent portion of the work required for the computer vision / RPi side of things, all that was left was basic motor controls on the ESP32 side so I left that for my teammates to work on. UART will send a bounding box of where the tag is located in the camera frame and I'll leave it for my teammates to parse later.

Potential issues:
- Camera kept focusing and defocusing
- The vibrations from the car seem to make tag detection much more unreliable at distance, only when the car is close to the tag does it reliably pick it up with OpenCV.
- General packaging of everything is... a little loose but held together enough to work for a demo.

# 2026-03-08: Breadboard demo supervision + supplies
Dropped off a power bank and tape for teammates in the lab for teammates to use for putting together the demo. Same issues still arose for detection not being the most reliable... troubleshooting process included:
- Dropping resolution of camera
- Lighting up the tag more
- Stabilizing the camera (although that was hard to do because the car itself was very rattly)
- Increasing the shutter speed of the camera

Unfortunately after sending said feedback to my team it doesn't seem it helped much, and I do think it's just because the car shakes so much. Either way it still appears to be working well as a proof of concept.

Sceenshot of video showing car driving towards tag: ![aaa](imgs/03-08-26_bbdemo.png)

# 2026-03-09: Potential Design Pivot
Joshua sent some videos of some alternative unicycle robot designs that other people have worked on before as inspiration for our own design, since there's some uncertainty with the feasability of our robot... Seems promising. Links:
- https://b23.tv/05AZ1Zu
- https://b23.tv/f1pti6o

These kits are actually openly sold on Aliexpress and at the very least... it looks like we could potentially reverse engineer some of the parts that they've used and use it as inspiration for our own design? Will need to look into later when I have more time but overall, seems like something that has a lot of promise to shrink down the overall package of our robot design, while addressing a lot of the issues we were looking at before with holonomic drive not being possible, as well as the drive wheel having the wrong footprint. There is also the benefit too that unlike some of the previous robots designs we were looking at before, these have more documentation with a limited BOM of parts they used, as well as papers on how specifically they designed the control loop for their specific system.

# 2026-03-15: Design Overhaul, move to RailRider V2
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

I'm also generally worried about time, since we need to order parts and get moving and settled with a final design. The fact that things are up in the air is a little scary but if we can settle on something that would greatly benefit us all. Will discuss more with Joshua about specific design decisions we want to make for our robot.

# 2026-03-17: Pin Layout Decisions + BOM Overview
Joshua did some work trying to put together the new design with parts and subsystems, and we needed to verify the shipping time and functionality of each individual component. However, most of them seem sound. Selected parts include: 
- Nidec 24H Motor: Has some missing documentation but are cheap, spin up to 3000RPM which should be fast enough for our specific system, and seems to have build in feedback control which should be very helpful for our usecase of being able to determine the speed and state of our system.
- JGB37-520 Motor: Very reasonable gearmotor at a decent price, provides a lot of torque while not taking up a huge footprint which works out very nicely for our specific usecase. Just need to figure out what gearing to purchase at so that the robot isn't too fast or too slow.
- 60T:20T GT2 Timing Belts: Gives us an additional 3:1 mechanical advantage for the robot so if motor itself doesn't provide a lot of torque, we'll be able to generate more at a third of the speed.

Full updated BOM is [here](https://docs.google.com/spreadsheets/d/1sFnDso7tgOdbd58a5hjKX7LBYJGWcuUHLRq4kBJvxSA/edit?gid=1628364029#gid=1628364029)

Key benefit of the updated list of parts is that all parts interface with one another a lot more straightforward than the initial GoBILDA design we went with, so there's a lot of promise to this design. Not to mention, the overall packaging can be a lot simpler as well, where the motors take up a lot of the internal volume of the robot. Generally I feel like this is a step in the right direction, we just need to order parts sooner rather than later and start considering how we're going to redesign the pinout for each subsystem since those Nidec motors have a lot of different wires.

Mechanical question, will need to think about this: How in the world did they get the drive wheel to spin with the shaft?

## Pin Layout / Subsystems
- Drive Wheel
    - One Motor: 1 PWM Signal, 2 DOUT pins to control direction
    - Encoder: Really just hall effect sensors with A/B wires. 2 DIN Pins
- Flywheel(s)
    - ~~Front Motor: 1 PWM Signal, 2 DOUT pins to control direction~~
    - ~~Back Motor: 1 PWM Signal, 2 DOUT pins to control direction~~
    - ~~Encoder(s): assume each motor has an encoder, 2 DIN Pins each, totaling 4 DIN Pins~~
    - CHECK PIN-OUT OF THE NEW MOTORS - THEY HAVE SLIGHTLY DIFFERENT WIRING WHICH RESULTS IN DIFFERENT PIN CONFIGURATIONS. However, it is important that the pins connect to MCPWM capable pins since they're attached to specific hardware on the ESP32 to deliver a signal with the right frequency. See Aliexpress listing for details.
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

# 2026-03-18: Part Check + Call with Joshua
Sanity checked a bunch of parts over VC while I was in Flordia, verified part selection to be parts that we believed would work mostly okay with our design. Fitment checks were done just to sorta sanity check that the shaft diameters matched all of the gears and that the linear rod for the drive shaft would fit all the other components. Generally speaking, napkin math seemed to work out for the drive motor for the torque and general constraints we had from before, so we went ahead and ordered a good number of parts from Aliexpress so they could start shipping sooner rather than later.

Problem: Flywheels seemed to be hard to source and we didn't exactly have any specific math to verify whether or not they would be effective for our final implementation? And Aliexpress being aliexpress there wasn't a lot of information regarding these flywheels. But we went ahead and ordered some that we thought would be viable just because of shipping times.

Drive Wheel Torque Table:
![torque](imgs/03-18-26_torque.png)

## Drive Wheel Parts
Parts needed off the top of my head:
- Primary screw shaft
- Scooter wheel that will have the bearing be replaced
- Nuts / shaft collars to hold the wheel in place once the bearing has been replaced with a custom "hub"

## Brainstorming for Battery
Side Problem: Redesign will change power requirements. And battery will be very heavy potentially forcing a switch to LiPo which is bad.
- LiPo brainstorming: LiPo is usable, we'll just include 3 more ADC pins to monitor each of the cell voltages for safety, include a panel for general safety to make sure that generally things are safe... We might not have temperature monitoring with the battery but I mean. It should be fine.
- Charger and battery combo can still sit around $60, so totally affordable.
- Even if it becomes a new safety concern, tradeoff of lighter overall system is important so I think we will make the pivot to LiPo.

Joshua is taking over the final PCB from this point forward, reference for a standard devkit board will be the easiest starting point for our design since we just mostly need to breakout the GPIO to connect to all our other compoennts. Important URLS:
- https://documentation.espressif.com/esp32-s3_datasheet_en.html
- https://documentation.espressif.com/esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf
- https://documentation.espressif.com/esp32-s3_technical_reference_manual_en.pdf
- https://dl.espressif.com/dl/schematics/SCH_ESP32-S3-DevKitC-1_V1.1_20221130.pdf
- https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html#related-documents

Varun is also assigned the code for the most part by this point since I'm handling most of the mechanical design and Joshua is handling PCB / electronics.

# 2026-03-19: Updated BOM, more design discussion
Updated BOM: https://docs.google.com/spreadsheets/d/1sFnDso7tgOdbd58a5hjKX7LBYJGWcuUHLRq4kBJvxSA/edit?gid=1556023638#gid=1556023638

More discussion between myself and Joshua is done regarding the flywheel as sourcing one is tricky and we don't know if it'll be underspecced... we decided that talking to the machine shop would be best and that we will order as many of the other Aliexpress parts as we can. I also sanity checked the LiPo switch with him and Joshua is okay with the power system overhaul so it's mostly a matter of finalizing parts and getting them shipped ASAP.

# 2026-03-20: Finalizing Parts + Calculating Robot Constraints
Fun fact, SlimeVR trackers are a good resource for finding gyroscopes that are very performant and don't drift over an extended period of time. Currently the IMU of choice would've been a sensor that costs around $30, but that was also known to drift and have some generally slow performance. However, after looking more into the IMUs used for VR FBT, We started to consider:
- ICM-45686
- LSM6DSV
- LSD6DSR
- LSD6DSO
Technically the MPU6050s we had were perfectly workable but are known to return bad data that would have to be filtered, so pivoting to a IMU that doesn't drift over time and that returns good data was a priority.

New theoretical constraints for robot:
- 1.5kg mass (closer to 1kg if possible)
- Height: ~125mm
- Napkin math (see equations from earlier entries) says ~0.16Nm for the drive wheel torque when offset by $\pm 10 \degree$ in either direction so... in theory, this should be more than feasible.
    - Stall torque of motor is 2.6kg*Nm = 0.25Nm.
    - Belt drive gives 3x mechanical advantage which means we're closer to an output of ~0.75Nm. So we're clear.

Rough CAD Layout:
![aa](imgs/03-20-26_cadv2.png)

This will be the rough placement of each of the motors to make the most of the space of the robot, with all electronics going on top. CAD will be iterated upon the next few days.

Public CAD: https://a360.co/3PoHnrV

# 2026-03-25: Team Organization
Since the final final design is only coming together now and there's less than a month to get everything done, an annoucement is sent to all members giving final specific assignments as to who is doing what for the coming weeks. In short, roles are:
- **Joshua**: PCB / Electronics / Wiring
- **Varun**: Software / Code
- **James**: Mechnical / Everything Else

The following announcement was sent out:
![efkwjef](imgs/03-25-26_ann1.png)
![alt wefuihwef](imgs/03-25-26_ann2.png)

As robot tuning and troubleshooting oftentimes comes with... a lot of integration issues, keeping things organized especially as parts come in and keeping a streamlined workflow for testing and debugging is imparative, especially when under a time constraint. So the more organized things are and the more team members come in to do their assigned work, the higher the likelihood of success in getting the robot working.

# 2026-03-26: Part Ordering
Not all required parts were ordered over Spring Break so the remaining ones are ordered out of pocket for quicker shipping, as well as from the CFOP for components where we could afford to wait a bit for parts to arrive.
![ammmamaozon](imgs/03-26-26_amzn.png)

# 2026-03-27: Online Meeting
Touched base with members to ensure everyone was on the same page with deliverables for the next coming weeks and tasks that we had to get done for the robot. Made sure members were able to ask any clarifying questions on the new trapezoidal design.

# 2026-03-28: V2 CAD Completion
CAD was being worked on throughout the course of the week and at this point, was finally finshed and ready for printing. Parts also arrived so mechanical assembly would be able to begin soon in order to allow for testing to take place in the next coming days. 3D Printing begins on my personal printer and is expected to finish printing by Sunday or Monday.

CAD and slicing:
![wewef](imgs/03-28-26_cadfront.png)
![erafiu9h](imgs/03-28-26_cadback.png)
![awefawyuefhuiawergu9ihawef](imgs/03-28-26_internal.png)
![ergiujhwey](imgs/03-28-26_slicer.png)

Rough electronics layout was done as well, and a basic flat top was chosen mostly just to make manufacturing as easy as possible. Usually boards and 3D parts have to get reiterated on more than once so just having a simple flat board made this easy to reprint and replace if needed.
![awiejhuf](imgs/03-28-26_top.png)

# 2026-03-29: Parts Printed!
The parts were printed :)
![parts](image-1.png)

