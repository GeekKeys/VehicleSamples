#pragma once
// pid_table.h — Expanded Mode 01 PID table (0x00..0xA0)
// This file provides PID metadata and decoding lambdas for common Mode 01 PIDs.
// Many PIDs use standard formulas; bitfield/enum PIDs handled by special_decode().
// Unknown/manufacturer-specific PIDs fall back to raw hex.

#include <cstdint>
#include <string>
#include <vector>
#include <functional>
#include <sstream>
#include <iomanip>
#include <algorithm>

struct PIDInfo {
    uint8_t pid;
    std::string name;
    uint8_t bytes; // expected number of data bytes (0 = variable/unknown)
    std::string units;
    std::function<std::string(const std::vector<uint8_t>&)> decode;
};

inline uint16_t be16(const std::vector<uint8_t>& b, size_t off) {
    if (off + 1 >= b.size()) return 0;
    return (uint16_t(b[off]) << 8) | uint16_t(b[off+1]);
}
inline uint32_t be32(const std::vector<uint8_t>& b, size_t off) {
    if (off + 3 >= b.size()) return 0;
    return (uint32_t(b[off]) << 24) | (uint32_t(b[off+1]) << 16) |
           (uint32_t(b[off+2]) << 8) | uint32_t(b[off+3]);
}

static std::string bytes_to_hex(const std::vector<uint8_t>& A) {
    std::ostringstream ss;
    ss << std::hex << std::uppercase << std::setfill('0');
    for (size_t i = 0; i < A.size(); ++i) {
        ss << std::setw(2) << int(A[i]);
        if (i+1 < A.size()) ss << ' ';
    }
    return ss.str();
}

// ----------------- special_decode (bitfields / enums) -----------------
static std::string decode_supported_mask(const std::vector<uint8_t>& A) {
    if (A.size() < 4) return "invalid";
    std::ostringstream ss;
    ss << "mask=0x" << std::hex << std::setw(2) << int(A[0])
       << std::setw(2) << int(A[1]) << std::setw(2) << int(A[2]) << std::setw(2) << int(A[3]);
    return ss.str();
}

static std::string special_decode(uint8_t pid, const std::vector<uint8_t>& A) {
    std::ostringstream ss;
    ss << std::dec;

    auto bitstr = [](uint8_t v) {
        std::string s;
        for (int i = 7; i >= 0; --i) s += ((v>>i)&1) ? '1' : '0';
        return s;
    };

    switch (pid) {
        case 0x00: case 0x20: case 0x40: case 0x60: case 0x80:
            return decode_supported_mask(A);

        case 0x01: { // Monitor status since DTCs cleared
            if (A.size() < 4) return "invalid";
            bool MIL = (A[0] & 0x80) != 0;
            int DTC_count = A[0] & 0x7F;
            ss << "MIL=" << (MIL? "ON":"OFF") << ", DTCs=" << DTC_count
               << ", B=" << bitstr(A[1]) << ", C=" << bitstr(A[2]) << ", D=" << bitstr(A[3]);
            return ss.str();
        }

        case 0x03: { // Fuel system status (2 bytes enum)
            if (A.size() < 2) return "invalid";
            auto dec = [](uint8_t v)->std::string {
                switch (v) {
                    case 0: return "Off";
                    case 1: return "Open loop - insufficient engine temp";
                    case 2: return "Closed loop - using oxygen sensor feedback";
                    case 4: return "Open loop - engine load or fuel cut";
                    case 8: return "Open loop - system fault";
                    case 16: return "Closed loop - fault in feedback";
                    default: return "Unknown(" + std::to_string(v) + ")";
                }
            };
            ss << "FuelSys1=" << dec(A[0]) << ", FuelSys2=" << dec(A[1]);
            return ss.str();
        }

        case 0x12: {
            if (A.empty()) return "invalid";
            switch (A[0]) {
                case 1: return std::string("Upstream");
                case 2: return std::string("Downstream of catalytic converter");
                case 4: return std::string("From outside air or off");
                case 8: return std::string("Pump commanded on for diagnostics");
                default: ss << "Unknown(" << int(A[0]) << ")"; return ss.str();
            }
        }

        case 0x13: { // O2 sensors present (in 4 banks / 2 banks mapping)
            if (A.empty()) return "invalid";
            uint8_t b = A[0];
            bool any=false;
            ss << "Bank1:";
            for (int i=0;i<4;++i) { if (b & (1<<i)) { if (any) ss<<","; ss<<"S"<<(i+1); any=true; } }
            if (!any) ss<<"(none)";
            any=false; ss << "; Bank2:";
            for (int i=4;i<8;++i) { if (b & (1<<i)) { if (any) ss<<","; ss<<"S"<<(i-3); any=true; } }
            if (!any) ss<<"(none)";
            return ss.str();
        }

        case 0x1C: { // OBD standard enumeration
            if (A.empty()) return "invalid";
            switch (A[0]) {
                case 1: return "OBD-II (CARB)";
                case 2: return "OBD (EPA)";
                case 3: return "OBD & OBD-II";
                case 4: return "OBD-I";
                case 5: return "Not OBD compliant";
                case 6: return "EOBD (Europe)";
                case 7: return "EOBD & OBD-II";
                case 8: return "EOBD & OBD";
                case 9: return "EOBD, OBD & OBD-II";
                case 10: return "JOBD (Japan)";
                case 30: return "KOBD (Korea)";
                default: ss << "Unknown("<<int(A[0])<<")"; return ss.str();
            }
        }

        case 0x1D: { // O2 sensors present (8 bits => B1S1..B4S2)
            if (A.empty()) return "invalid";
            uint8_t b = A[0]; bool any=false;
            for (int i=0;i<8;++i) {
                if (b & (1<<i)) {
                    if (any) ss << ", ";
                    ss << "B" << (i/2 + 1) << "S" << (i%2 + 1);
                    any = true;
                }
            }
            if (!any) ss << "(none)";
            return ss.str();
        }

        case 0x41: { // Monitor status this drive cycle (same format as 0x01)
            if (A.size() < 4) return "invalid";
            return special_decode(0x01, A);
        }

        default:
            return "(raw) " + bytes_to_hex(A);
    }
}

// ----------------- numeric decoders -----------------
static std::string dec_percent_A(const std::vector<uint8_t>& A) {
    if (A.empty()) return "invalid";
    std::ostringstream ss; ss << (A[0] * 100.0 / 255.0); ss << " %"; return ss.str();
}
static std::string dec_temp_Aminus40(const std::vector<uint8_t>& A) {
    if (A.empty()) return "invalid";
    std::ostringstream ss; ss << (int(A[0]) - 40); ss << " °C"; return ss.str();
}
static std::string dec_rpm_AB(const std::vector<uint8_t>& A) {
    if (A.size() < 2) return "invalid";
    std::ostringstream ss; ss << (be16(A,0) / 4.0); ss << " rpm"; return ss.str();
}
static std::string dec_speed_A(const std::vector<uint8_t>& A) {
    if (A.empty()) return "invalid";
    std::ostringstream ss; ss << int(A[0]); ss << " km/h"; return ss.str();
}
static std::string dec_maf_AB(const std::vector<uint8_t>& A) {
    if (A.size() < 2) return "invalid";
    std::ostringstream ss; ss << (be16(A,0) / 100.0); ss << " g/s"; return ss.str();
}
static std::string dec_voltage_AB(const std::vector<uint8_t>& A) {
    if (A.size() < 2) return "invalid";
    std::ostringstream ss; ss << (be16(A,0) / 1000.0); ss << " V"; return ss.str();
}
static std::string dec_u16_scaled(const std::vector<uint8_t>& A, double scale, const char* unit) {
    if (A.size() < 2) return "invalid";
    std::ostringstream ss; ss << (be16(A,0) * scale); if (unit && unit[0]) ss << " " << unit; return ss.str();
}

// ----------------- build_full_pid_table -----------------
inline std::vector<PIDInfo> build_full_pid_table() {
    std::vector<PIDInfo> tbl;
    tbl.reserve(0xA1);

    auto push = [&](uint8_t pid, const char* name, uint8_t bytes, const char* units,
                    std::function<std::string(const std::vector<uint8_t>&)> fn) {
        tbl.push_back(PIDInfo{pid, name, bytes, units ? units : "", fn});
    };
    auto push_special = [&](uint8_t pid, const char* name, uint8_t bytes){
        push(pid, name, bytes, "", [pid](const std::vector<uint8_t>& A){ return special_decode(pid, A); });
    };

    // Standard/common Mode 01 PIDs with decoders
    push_special(0x00, "PIDs supported [01-20]", 4);
    push_special(0x01, "Monitor status since DTCs cleared", 4);
    push(0x04, "Calculated engine load", 1, "%", dec_percent_A);
    push(0x05, "Engine coolant temperature", 1, "°C", dec_temp_Aminus40);
    push_special(0x03, "Fuel system status", 2);
    push(0x0C, "Engine RPM", 2, "rpm", dec_rpm_AB);
    push(0x0D, "Vehicle speed", 1, "km/h", dec_speed_A);
    push(0x0F, "Intake air temperature", 1, "°C", dec_temp_Aminus40);
    push(0x10, "MAF air flow rate", 2, "g/s", dec_maf_AB);
    push(0x11, "Throttle position", 1, "%", dec_percent_A);
    push_special(0x12, "Commanded secondary air status", 1);
    push_special(0x13, "O2 sensors present (2 banks)", 1);
    push_special(0x1C, "OBD standards this vehicle conforms to", 1);
    push_special(0x1D, "Oxygen sensors present (4 banks)", 1);
    push_special(0x20, "PIDs supported [21-40]", 4);

    // More PIDs (illustrative; many others use raw fallback)
    push(0x21, "Distance traveled with MIL on", 2, "km", [](const std::vector<uint8_t>& A){
        if (A.size()<2) return std::string("invalid"); std::ostringstream ss; ss << be16(A,0) << " km"; return ss.str();
    });
    push(0x22, "Fuel rail pressure (absolute)", 2, "kPa", [](const std::vector<uint8_t>& A){
        if (A.size()<2) return std::string("invalid"); std::ostringstream ss; ss << (be16(A,0) / 10.0) << " kPa"; return ss.str();
    });
    push(0x2F, "Catalyst temperature B2S2", 2, "°C", [](const std::vector<uint8_t>& A){
        if (A.size()<2) return std::string("invalid"); std::ostringstream ss; ss << (be16(A,0)/10.0 - 40.0) << " °C"; return ss.str();
    });
    push_special(0x30, "PIDs supported [31-40]", 4);
    push_special(0x40, "PIDs supported [41-60]", 4);
    push_special(0x41, "Monitor status this drive cycle", 4);
    push(0x42, "Control module voltage", 2, "V", dec_voltage_AB);
    push(0x43, "Absolute load value", 2, "%", [](const std::vector<uint8_t>& A){
        if (A.size()<2) return std::string("invalid"); std::ostringstream ss; ss << (be16(A,0) * 100.0 / 255.0) << " %"; return ss.str();
    });
    push(0x46, "Ambient air temperature", 1, "°C", dec_temp_Aminus40);
    push(0x4D, "Time since engine start", 2, "min", [](const std::vector<uint8_t>& A){ if (A.size()<2) return std::string("invalid"); std::ostringstream ss; ss << be16(A,0) << " min"; return ss.str(); });
    push_special(0x50, "PIDs supported [51-70]", 4);
    push_special(0x60, "PIDs supported [61-80]", 4);
    push(0x6C, "Engine oil temperature", 1, "°C", dec_temp_Aminus40);
    push(0x6E, "Engine fuel rate", 2, "L/h", [](const std::vector<uint8_t>& A){ if (A.size()<2) return std::string("invalid"); std::ostringstream ss; ss << (be16(A,0) / 20.0) << " L/h"; return ss.str(); });
    push_special(0x70, "PIDs supported [71-90]", 4);
    push_special(0x80, "PIDs supported [81-A0]", 4);

    // Fill remaining PIDs up to 0xA0 with generic raw decoders if not present
    for (int pid = 0x00; pid <= 0xA0; ++pid) {
        bool found = false;
        for (const auto &e : tbl) if (e.pid == (uint8_t)pid) { found = true; break; }
        if (!found) {
            std::ostringstream nm; nm << "PID 0x" << std::uppercase << std::hex << pid;
            tbl.push_back(PIDInfo{(uint8_t)pid, nm.str(), 0, "", [](const std::vector<uint8_t>& A){ return "(raw) " + bytes_to_hex(A); }});
        }
    }

    std::sort(tbl.begin(), tbl.end(), [](const PIDInfo& a, const PIDInfo& b){ return a.pid < b.pid; });
    return tbl;
}
