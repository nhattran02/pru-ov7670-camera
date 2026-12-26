# PRU OV7670 Firmware

PRU firmware for capturing video frames from an OV7670 camera
on the TI AM335x.

The AM335x has no dedicated camera capture interface, so this
project uses a PRU to read the camera's parallel bus and write
frames to DDR memory, where Linux can access them.

## What is the PRU?

The AM335x includes two Programmable Real-Time Units (PRUs).
They are small 32-bit cores running at 200 MHz, separate from
the main Arm core that runs Linux.
