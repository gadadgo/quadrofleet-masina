#include "utils.h"

#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <regex>
#include <sstream>
#include <string>
#include <thread>

NetworkUsage getNetworkUsage(const std::string &iface, const std::string &procPath)
{
    std::ifstream netDevFile(procPath);
    std::string line;
    NetworkUsage usage = {0, 0};

    // Skip the first two lines (header lines)
    std::getline(netDevFile, line);
    std::getline(netDevFile, line);

    while (std::getline(netDevFile, line))
    {
        // Counters are only space-separated until they grow wide enough to run
        // into the name, so split on the colon instead of tokenising.
        size_t colon = line.find(':');
        if (colon == std::string::npos)
            continue;

        std::string name = line.substr(0, colon);
        size_t first = name.find_first_not_of(" \t");
        if (first == std::string::npos)
            continue;
        name = name.substr(first, name.find_last_not_of(" \t") - first + 1);

        if (iface.empty() ? name == "lo" : name != iface)
            continue;

        std::istringstream iss(line.substr(colon + 1));
        unsigned long rx_bytes = 0, tx_bytes = 0;
        iss >> rx_bytes;
        for (int i = 0; i < 7; ++i)
            iss >> tx_bytes; // skip the remaining rx columns
        iss >> tx_bytes;

        usage.rx_bytes += rx_bytes;
        usage.tx_bytes += tx_bytes;
    }

    return usage;
}

void getSignalStrength(int &rssi, int &snr)
{
    const char *command = "qmicli --device=/dev/cdc-wdm0 --nas-get-signal-strength";

    FILE *fp = popen(command, "r");
    if (fp == nullptr)
    {
        std::cerr << "Failed to run command" << std::endl;
        rssi = -1;
        snr = -1;
        return;
    }

    char buffer[256];
    std::string output;
    while (fgets(buffer, sizeof(buffer), fp) != nullptr)
    {
        output += buffer;
    }
    pclose(fp);

    std::regex rssiRegex("RSSI:\\s*.*?([-\\d]+) dBm");
    std::regex snrRegex("SNR:\\s*.*?([\\d\\.]+) dB");
    std::smatch match;

    if (std::regex_search(output, match, rssiRegex) && match.size() > 1)
    {
        rssi = std::stoi(match[1].str());
    }
    else
    {
        std::cerr << "Failed to parse RSSI" << std::endl;
        rssi = -1;
    }

    if (std::regex_search(output, match, snrRegex) && match.size() > 1)
    {
        snr = static_cast<int>(std::stof(match[1].str()));
    }
    else
    {
        std::cerr << "Failed to parse SNR" << std::endl;
        snr = -1;
    }
}

std::string getServingCellInfo()
{
    FILE *fp = popen("at_command", "r");
    if (fp == nullptr)
    {
        std::cerr << "Failed to run command" << std::endl;
        return "";
    }

    char buffer[256];
    std::string output;

    while (fgets(buffer, sizeof(buffer), fp) != nullptr)
    {
        output += buffer;
    }

    pclose(fp);

    return output;
}
