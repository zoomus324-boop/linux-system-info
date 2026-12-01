# Linux System Info Tool

A command-line application written in C for collecting
and displaying basic Linux system information.

## Features

- Hostname
- Kernel Information
- OS Distribution
- CPU Information
- Memory Information
- Disk Information
- System Uptime

## Requirements

- Ubuntu Linux
- GCC
- C17

## Build and Run

```bash
cd C

gcc -std=c17 -Wall -Wextra -Wpedantic linux_info.c -o linux_info

./linux_info

