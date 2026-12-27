#!/bin/sh
# Load the PRU firmware and start XCLK for the OV7670
set -e

FW=pru-cam.elf                  # must be in /lib/firmware
PWM=/sys/class/pwm/pwmchip0     # P9_14 (ehrpwm1A)

# find PRU0
PRU=$(dirname "$(grep -l 4a334000 /sys/class/remoteproc/remoteproc*/name)")

# load and start the firmware
[ "$(cat $PRU/state)" = running ] && echo stop > $PRU/state
echo $FW > $PRU/firmware
echo start > $PRU/state

# XCLK: 100 ns period, 50 ns high = 10 MHz
[ -d $PWM/pwm0 ] || echo 0 > $PWM/export
echo 100 > $PWM/pwm0/period
echo 50 > $PWM/pwm0/duty_cycle
echo 1 > $PWM/pwm0/enable

echo "PRU: $(cat $PRU/state), XCLK: 10 MHz"
