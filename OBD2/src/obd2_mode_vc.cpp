#include <iostream>
#include <vector>
#include <algorithm>
#include "pid_table.h"

int main() {
    std::cout << "OBD-II Mode  - Full PID Table Demo" << std::endl;
    auto table = build_full_pid_table();
    std::cout << "Total PIDs: " << table.size() << " (should cover 0x00..0xA0)" << std::endl;

    // sample decodes
    std::vector<std::pair<uint8_t, std::vector<uint8_t>>> samples = {
        {0x00, {0xBE,0x1F,0xA0,0x00}},
        {0x01, {0x81,0x07,0x65,0x84}},
        {0x05, {90}},
        {0x0C, {0x1F,0x40}},
        {0x0D, {88}},
        {0x10, {0x02,0x58}},
        {0x6E, {0x03,0xE8}} // fuel rate example
    };

    for (auto &s : samples) {
        auto it = std::find_if(table.begin(), table.end(), [&](const PIDInfo& p){ return p.pid == s.first; });
        if (it == table.end()) continue;
        std::cout << "PID 0x" << std::hex << int(s.first) << " [" << it->name << "] -> " << it->decode(s.second) << std::endl;
    }

  

    return 0;
}
