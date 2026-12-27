# PRU OV7670 Camera

Capture video frames from an OV7670 camera on the TI AM335x, using PRU firmware and a Linux V4L2 driver.

The AM335x has no dedicated camera capture interface, so this
project uses a PRU to read the camera's parallel bus and write
frames to DDR memory, where Linux can access them.

## What is the PRU?

The AM335x includes two Programmable Real-Time Units (PRUs).
They are small 32-bit cores running at 200 MHz, separate from
the main Arm core that runs Linux.

## Architecture
![Image description](docs/pru-cam.png)

## Wiring

| OV7670 | BBB | OV7670 | BBB |
|---|---|---|---|
| 3V3 | P9_3 | D0 | P9_31 |
| GND | P9_1 | D1 | P9_29 |
| SIOC | P9_19 | D2 | P9_30 |
| SIOD | P9_20 | D3 | P9_28 |
| XCLK | P9_14 | D4 | P9_42 |
| RESET | P9_4 (3.3 V) | D5 | P9_27 |
| PWDN | P9_2 (GND) | D6 | P9_41 |
| VSYNC | P8_15 | D7 | P9_25 |
| HREF | P9_24 | PCLK | P8_16 |

## Device tree

Changes to `am335x-boneblack.dts`:

- Pinmux: P9_14 as `ehrpwm1a`; data and sync pins as PRU inputs
  (mode 6).
- Enable `epwmss1` and `ehrpwm1`.
- Disable `lcdc` and `mcasp0` (HDMI shares the pins).
- Reserve 1 MB of DDR for the frame:

```dts
reserved-memory {
	#address-cells = <1>;
	#size-cells = <1>;
	ranges;

	buffer@9f000000 {
		reg = <0x9f000000 0x100000>;
		no-map;
	};
};
```


## Build (PC)

```bash
pru-gcc -O2 -o pru-cam.elf pru-cam.c
arm-linux-gnueabihf-gcc -O2 -static -o grab grab.c
sudo cp pru-cam.elf /nfs/bbb/lib/firmware/
sudo cp grab init.sh cam.sh /nfs/bbb/root/
```

## Run (BBB)

```sh
cd /root
./init.sh      # load the firmware, start XCLK
sleep 1
sh cam.sh      # configure the camera
sleep 5
./grab         # saves /frame.raw
```

## View (PC)

```bash
ffmpeg -f rawvideo -pix_fmt uyvy422 -s 320x240 \
       -i /nfs/bbb/frame.raw -y frame.png
```
