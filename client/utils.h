#pragma once

#include <string>

struct NetworkUsage
{
    unsigned long rx_bytes;
    unsigned long tx_bytes;
};

// Cumulative byte counters for `iface`, or for every interface except loopback
// when `iface` is empty. `procPath` is overridable for testing.
NetworkUsage getNetworkUsage(const std::string &iface,
                             const std::string &procPath = "/proc/net/dev");

void getSignalStrength(int &rssi, int &snr);

std::string getServingCellInfo();
