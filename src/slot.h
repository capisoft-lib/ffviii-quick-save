#pragma once
#include <stdint.h>
#include <string.h>

namespace quick {
using Byte = uint8_t;
constexpr unsigned Size = 0x13a4;
struct Save {
    Byte data[Size];
    uint16_t get(unsigned offset) const {
        return uint16_t(data[offset] | (unsigned(data[offset+1]) << 8));
    }
    void put(unsigned offset, uint16_t value) {
        data[offset] = Byte(value);
        data[offset+1] = Byte(value >> 8);
    }
    uint16_t module() const { return get(0xd40); }
    uint16_t field() const { return get(0xd42); }
    bool plausible() const {
        if (memcmp(data + 0xd60, "FF-8", 4) != 0 ||
            data[0xe2c] < 1 || data[0xe2c] > 4) return false;
        if (module() != 2 && !(module() == 1 && field() > 0 && field() < 1000 && field() != 75)) return false;
        bool party = false;
        for (unsigned i = 0xaf4; i < 0xaf7; ++i) {
            if (data[i] == 255) continue;
            if (data[i] > 10) return false;
            party = true;
        }
        return party;
    }
    // Same 255-entry lookup as FF8 PC. Index FF is deliberately zero.
    uint16_t nativeCrc() const {
        uint16_t crc = 0xffff;
        for (unsigned i=0x50; i<0x13a0; ++i) {
            unsigned idx = (crc >> 8) ^ data[i];
            unsigned v = idx == 0xff ? 0 : idx << 8;
            for (int j=0; j<8; ++j) v = (v << 1) ^ ((v & 0x8000) ? 0x1021 : 0);
            crc = uint16_t((crc << 8) ^ v);
        }
        return uint16_t(~crc);
    }
};
inline uint32_t crc32(const Byte* data, unsigned size) {
    uint32_t c = ~0u;
    for (unsigned i=0; i<size; ++i) {
        c ^= data[i];
        for (int j=0; j<8; ++j) c = (c>>1) ^ ((c&1) ? 0xedb88320u : 0u);
    }
    return ~c;
}
struct Slot {
    char magic[8];
    uint32_t checksum;
    Save save;
    void seal() {
        memcpy(magic,"FF8QS01",8);
        save.put(2,0x08ff);
        const auto crc = save.nativeCrc();
        save.put(0,crc);
        save.put(0x13a0,crc);
        checksum = crc32(save.data,Size);
    }
    bool valid() const {
        return !memcmp(magic,"FF8QS01",8) && checksum == crc32(save.data,Size)
            && save.plausible() && save.get(2)==0x08ff && save.get(0)==save.get(0x13a0)
            && save.get(0)==save.nativeCrc();
    }
};
static_assert(sizeof(Slot)==Size+12);
}
