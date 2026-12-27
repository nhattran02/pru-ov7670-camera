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

Power off the board before wiring.

### Data bus

| OV7670 | BBB | PRU0 R31 bit | AM335x pad |
|---|---|---|---|
| D0 | P9_31 | 0 | mcasp0_aclkx |
| D1 | P9_29 | 1 | mcasp0_fsx |
| D2 | P9_30 | 2 | mcasp0_axr0 |
| D3 | P9_28 | 3 | mcasp0_ahclkr |
| D4 | P9_42 | 4 | mcasp0_aclkr |
| D5 | P9_27 | 5 | mcasp0_fsr |
| D6 | P9_41 | 6 | mcasp0_axr1 |
| D7 | P9_25 | 7 | mcasp0_ahclkx |

### Sync, control and power

| OV7670 | BBB | Note |
|---|---|---|
| PCLK | P8_16 | PRU0 R31 bit 14 |
| VSYNC | P8_15 | PRU0 R31 bit 15 |
| HREF | P9_24 | PRU0 R31 bit 16 |
| XCLK | P9_14 | 10 MHz from ehrpwm1a |
| SIOC | P9_19 | I2C2 SCL |
| SIOD | P9_20 | I2C2 SDA |
| RESET | P9_4 | 3.3 V |
| PWDN | P9_2 | GND |
| 3V3 | P9_3 | 3.3 V only |
| GND | P9_1 | Ground |

## Device tree

Changes to `am335x-boneblack.dts`.

Add inside the root `/ { }` node to reserve 1 MB for the frame:

```dts
reserved-memory {
	#address-cells = <1>;
	#size-cells = <1>;
	ranges;

	cam_buf: buffer@9f000000 {
		reg = <0x9f000000 0x100000>;	/* 1 MB */
		no-map;
	};
};
```

Add at the top level. Note that `pinctrl-0` replaces the list from
`am335x-bone-common.dtsi`, so `clkout2_pin` is dropped:

```dts
&am33xx_pinmux {
	pinctrl-0 = <&cam_xclk_pins &cam_bus_pins>;

	cam_xclk_pins: cam-xclk-pins {
		pinctrl-single,pins = <
			AM33XX_PADCONF(AM335X_PIN_GPMC_A2, PIN_OUTPUT, MUX_MODE6)
		>;
	};

	cam_bus_pins: cam-bus-pins {
		pinctrl-single,pins = <
			AM33XX_PADCONF(AM335X_PIN_MCASP0_ACLKX,  PIN_INPUT_PULLDOWN, MUX_MODE6) /* D0 */
			AM33XX_PADCONF(AM335X_PIN_MCASP0_FSX,    PIN_INPUT_PULLDOWN, MUX_MODE6) /* D1 */
			AM33XX_PADCONF(AM335X_PIN_MCASP0_AXR0,   PIN_INPUT_PULLDOWN, MUX_MODE6) /* D2 */
			AM33XX_PADCONF(AM335X_PIN_MCASP0_AHCLKR, PIN_INPUT_PULLDOWN, MUX_MODE6) /* D3 */
			AM33XX_PADCONF(AM335X_PIN_MCASP0_ACLKR,  PIN_INPUT_PULLDOWN, MUX_MODE6) /* D4 */
			AM33XX_PADCONF(AM335X_PIN_MCASP0_FSR,    PIN_INPUT_PULLDOWN, MUX_MODE6) /* D5 */
			AM33XX_PADCONF(AM335X_PIN_MCASP0_AXR1,   PIN_INPUT_PULLDOWN, MUX_MODE6) /* D6 */
			AM33XX_PADCONF(AM335X_PIN_MCASP0_AHCLKX, PIN_INPUT_PULLDOWN, MUX_MODE6) /* D7 */
			AM33XX_PADCONF(AM335X_PIN_GPMC_AD14,     PIN_INPUT_PULLDOWN, MUX_MODE6) /* PCLK */
			AM33XX_PADCONF(AM335X_PIN_GPMC_AD15,     PIN_INPUT_PULLDOWN, MUX_MODE6) /* VSYNC */
			AM33XX_PADCONF(AM335X_PIN_UART1_TXD,     PIN_INPUT_PULLDOWN, MUX_MODE6) /* HREF */

			/* P9_42 and P9_41 also connect to these pads: keep as inputs */
			AM33XX_PADCONF(AM335X_PIN_ECAP0_IN_PWM0_OUT, PIN_INPUT, MUX_MODE7)
			AM33XX_PADCONF(AM335X_PIN_XDMA_EVENT_INTR1,  PIN_INPUT, MUX_MODE7)
		>;
	};
};

&epwmss1 {
	status = "okay";
};

&ehrpwm1 {
	status = "okay";
};

/* HDMI shares the camera pins */
&lcdc {
	status = "disabled";
};

&mcasp0 {
	status = "disabled";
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
