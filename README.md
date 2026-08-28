# KALKI OS

<p align="center">

# KALKI OS

### Build for the Next Era.

A lightweight experimental operating system built from scratch for x86.

</p>

<p align="center">

![Version](https://img.shields.io/badge/version-v0.0.1-black)
![Architecture](https://img.shields.io/badge/architecture-x86%20%2F%20i386-black)
![Kernel](https://img.shields.io/badge/kernel-monolithic-black)
![Status](https://img.shields.io/badge/status-experimental-orange)
![License](https://img.shields.io/badge/license-MIT-blue)

</p>

---

## About

**Kalki OS** is an experimental operating system built from scratch with the goal of understanding and eventually developing a complete operating-system environment rather than building a customized Linux distribution.

The project currently targets **32-bit x86 (i386)** systems and boots through **GRUB** using the Multiboot specification.

The current version is:

**Kalki OS v0.0.1**

The project is still in early development.

---

# Vision

Kalki OS is being developed with a long-term focus on:

- Minimal and efficient system design
- Fast boot and execution
- Direct hardware interaction
- Security by default
- Modular architecture
- Native system utilities
- A custom shell
- Future AI-native system capabilities
- Learning operating-system internals by building the system from the ground up

The goal is not to create another Linux distribution.

The goal is to understand what happens underneath one.

---

# Current Status

Kalki OS is currently an **early-stage experimental operating system**.

The system can:

- Boot successfully
- Load through GRUB
- Enter the kernel
- Initialize basic kernel components
- Configure interrupt handling
- Configure the PIC
- Receive keyboard input
- Provide a basic text-mode environment
- Run inside an emulator such as QEMU

Development is ongoing.

---

# Features

## Bootloader

Kalki OS currently uses:

- GRUB
- Multiboot
- x86 boot code
- Custom linker configuration

The boot process loads the Kalki kernel and transfers control to it.

---

## Kernel

Kalki currently uses a **monolithic kernel architecture**.

Core kernel components include:

```text
kernel/
├── main.c
├── idt.c
├── pic.c
├── keyboard.c
└── keyboard.s
