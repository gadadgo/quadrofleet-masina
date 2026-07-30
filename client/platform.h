#pragma once

// Platform abstraction for the Masina client.
//
// The client originally targeted OpenIPC on SigmaStar camera SoCs. Everything
// that differs between that target and a Raspberry Pi 5 companion computer is
// declared here and implemented in platform_openipc.cpp / platform_rpi5.cpp;
// the Makefile compiles exactly one of them.

// Serial port carrying CRSF to/from the flight controller.
const char *platform_default_serial_port();

// Location of the runtime configuration file.
const char *platform_default_config_path();

// Network interface whose counters are reported as link throughput. An empty
// string means "sum every interface except loopback".
const char *platform_default_net_iface();

// SoC temperature in whole degrees Celsius, or -1 when unavailable.
int platform_cpu_temperature();

// Drive the ELRS hand-over switch pin. Clearing it (value 0) returns control
// to the local ELRS receiver.
void platform_gpio_write(int pin, int value);
