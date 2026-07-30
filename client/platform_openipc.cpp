#include "platform.h"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>

const char *platform_default_serial_port() { return "/dev/ttyS2"; }

const char *platform_default_config_path() { return "/root/config.txt"; }

const char *platform_default_net_iface() { return ""; }

int platform_cpu_temperature()
{
    std::ifstream file("/sys/devices/virtual/mstar/msys/TEMP_R");
    if (!file.is_open())
    {
        std::cerr << "Error: Unable to open temperature file." << std::endl;
        return -1;
    }

    std::string line;
    std::getline(file, line);
    file.close();

    const std::string prefix = "Temperature ";
    size_t pos = line.find(prefix);
    if (pos == std::string::npos)
    {
        std::cerr << "Error: Unexpected file format." << std::endl;
        return -1;
    }

    try
    {
        return std::stoi(line.substr(pos + prefix.size()));
    }
    catch (const std::exception &e)
    {
        std::cerr << "Error: Failed to parse temperature: " << e.what() << std::endl;
        return -1;
    }
}

void platform_gpio_write(int pin, int value)
{
    std::string command = (value ? "gpio set " : "gpio clear ") + std::to_string(pin);
    std::system(command.c_str());
}
