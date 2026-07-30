# Masina client on a Raspberry Pi 5

The upstream client runs on an OpenIPC camera built around a SigmaStar SoC. This
directory holds the pieces needed to run the same CRSF-over-4G bridge on a
Raspberry Pi 5 acting as the drone's companion computer, built natively instead
of cross-compiled.

## What the port changes

| Concern | OpenIPC / SigmaStar | Raspberry Pi 5 |
| --- | --- | --- |
| Toolchain | `arm-linux-gnueabihf-g++`, armv7 Cortex-A9 hard-float | native `g++`, `-mcpu=cortex-a76` (aarch64) |
| CRSF UART | `/dev/ttyS2` | `/dev/ttyAMA0` (GPIO 14/15) |
| ELRS switch | `gpio clear N` helper binary | `/dev/gpiochip*` character device on RP1 |
| SoC temperature | `/sys/devices/virtual/mstar/msys/TEMP_R` | `/sys/class/thermal/thermal_zone0/temp` |
| Startup | BusyBox `S97masinaclient` + `start-stop-daemon` | `masinaclient.service` under systemd |
| Config file | `/root/config.txt` | `/etc/masina/config.txt` |
| Throughput counters | sum of all non-loopback interfaces | `NET_IFACE`, defaulting to the modem |

Everything platform-specific lives behind `client/platform.h`, with one
implementation per target, so the original camera firmware build is unaffected:
`make` still cross-compiles for OpenIPC and `make PLATFORM=rpi5` builds for the
Pi. GPIO uses the kernel's character-device interface directly, so no libgpiod
development package is required.

## Setup

### 1. Enable the CRSF UART

`/dev/ttyAMA0` is not present by default on a Pi 5. Add the overlay to
`/boot/firmware/config.txt` and reboot:

```
dtoverlay=uart0-pi5
```

Note that `/dev/ttyAMA10` already exists but is the dedicated debug connector,
not the GPIO header UART, so it is not a substitute.

### 2. Wire the flight controller

Connect GPIO 14 (TXD, header pin 8) to the flight controller's CRSF RX, GPIO 15
(RXD, pin 10) to its TX, and share a ground. The link runs at 420000 baud 8N1,
which the client configures through `termios2`.

### 3. Install runtime dependencies

```
sudo apt install wireguard-tools libqmi-utils
```

`wireguard-tools` provides `wg`/`wg-quick` for the tunnel; `libqmi-utils`
provides `qmicli`, used for modem signal reporting. Neither is needed to build.

### 4. Build and install

```
cd client
make PLATFORM=rpi5
sudo make PLATFORM=rpi5 install
```

This installs `masinaclient` and `at_command` into `/usr/bin`, the systemd unit
into `/lib/systemd/system`, and an initial `/etc/masina/config.txt` if none
exists. An existing config is never overwritten.

### 5. Configure and start

Edit `/etc/masina/config.txt` (see the comments in that file), then:

```
sudo systemctl enable --now masinaclient
journalctl -u masinaclient -f
```

The client prints its resolved settings on startup and exits non-zero with a
diagnostic if the configured UART cannot be opened.

## Video

This is the significant hardware difference and it is not solved by this port.
The OpenIPC camera encodes H.265 in hardware via `majestic`. The Pi 5 has no
hardware H.264 or H.265 **encoder** — its VideoCore VII block only does HEVC
decode — so video has to be encoded in software on the CPU, or sourced from a
camera that encodes on-board. Software encoding at the resolutions this project
targets is achievable on four Cortex-A76 cores, but it costs CPU headroom and
adds latency compared with the camera's hardware encoder, so plan for a
measurement pass before flying.

## Untested on this machine

The code builds cleanly and the platform paths were verified against this Pi's
sysfs, but the following could not be exercised because the hardware was not
attached: the CRSF UART (the overlay is not yet enabled, so `/dev/ttyAMA0` does
not exist), the EC25 modem (`/dev/ttyUSB2`, `wwan0`), the ELRS GPIO line, and
end-to-end video. Confirm each on the bench before a flight test.
