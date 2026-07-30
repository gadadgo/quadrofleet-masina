#include "platform.h"

#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <fstream>
#include <iostream>
#include <linux/gpio.h>
#include <sys/ioctl.h>
#include <unistd.h>

// /dev/ttyAMA0 is the GPIO 14/15 UART and needs "dtoverlay=uart0-pi5" in
// /boot/firmware/config.txt; ttyAMA10 is the separate debug connector.
const char *platform_default_serial_port() { return "/dev/ttyAMA0"; }

const char *platform_default_config_path() { return "/etc/masina/config.txt"; }

// A Pi 5 typically has eth0, wlan0 and wg0 up alongside the modem, and wg0
// traffic is counted twice if every interface is summed, so report the modem.
const char *platform_default_net_iface() { return "wwan0"; }

int platform_cpu_temperature()
{
    std::ifstream file("/sys/class/thermal/thermal_zone0/temp");
    if (!file.is_open())
    {
        std::cerr << "Error: Unable to open temperature file." << std::endl;
        return -1;
    }

    long millidegrees = 0;
    if (!(file >> millidegrees))
    {
        std::cerr << "Error: Unexpected temperature file format." << std::endl;
        return -1;
    }

    return static_cast<int>(millidegrees / 1000);
}

namespace
{

// The 40-pin header is driven by RP1; the remaining chips are internal to the
// SoC. Match on the label rather than a fixed /dev/gpiochipN, as the numbering
// has changed between kernel releases.
constexpr const char *kGpioChipLabel = "pinctrl-rp1";
constexpr int kMaxGpioChips = 16;

int open_header_chip()
{
    for (int i = 0; i < kMaxGpioChips; ++i)
    {
        char path[32];
        std::snprintf(path, sizeof(path), "/dev/gpiochip%d", i);

        int fd = open(path, O_RDWR | O_CLOEXEC);
        if (fd < 0)
            continue;

        struct gpiochip_info info = {};
        if (ioctl(fd, GPIO_GET_CHIPINFO_IOCTL, &info) == 0 &&
            std::strcmp(info.label, kGpioChipLabel) == 0)
            return fd;

        close(fd);
    }

    std::cerr << "Error: GPIO chip " << kGpioChipLabel << " not found." << std::endl;
    return -1;
}

int request_output_line(int pin)
{
    int chip_fd = open_header_chip();
    if (chip_fd < 0)
        return -1;

    struct gpio_v2_line_request request = {};
    request.offsets[0] = static_cast<__u32>(pin);
    request.num_lines = 1;
    request.config.flags = GPIO_V2_LINE_FLAG_OUTPUT;
    std::snprintf(request.consumer, sizeof(request.consumer), "masinaclient");

    int rc = ioctl(chip_fd, GPIO_V2_GET_LINE_IOCTL, &request);
    close(chip_fd);

    if (rc < 0)
    {
        perror("Failed to request GPIO line");
        return -1;
    }

    return request.fd;
}

} // namespace

void platform_gpio_write(int pin, int value)
{
    // The kernel reverts a line once its request is released, so the request
    // is held open for the lifetime of the process.
    static int line_fd = -1;
    static int line_pin = -1;

    if (line_fd < 0 || line_pin != pin)
    {
        if (line_fd >= 0)
            close(line_fd);

        line_fd = request_output_line(pin);
        line_pin = pin;

        if (line_fd < 0)
            return;
    }

    struct gpio_v2_line_values values = {};
    values.mask = 1;
    values.bits = value ? 1 : 0;

    if (ioctl(line_fd, GPIO_V2_LINE_SET_VALUES_IOCTL, &values) < 0)
        perror("Failed to set GPIO value");
}
