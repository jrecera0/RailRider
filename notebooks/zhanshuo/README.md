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

