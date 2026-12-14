#pragma once
#include "slot.h"

namespace quick {
constexpr unsigned NativeInventoryOffset = 0xb44;
constexpr unsigned NativeInventorySize = 198 * 2;

struct Inventory {
    struct Item { Byte id, amount; };
    Item items[255];

    bool valid() const {
        bool seen[256]{};
        for (const auto& item : items) {
            if (!item.id && !item.amount) continue;
            if (!item.id || !item.amount || item.amount > 100 || seen[item.id]) return false;
            seen[item.id] = true;
        }
        return true;
    }

    // Apply the same stack limits and empty-slot rules as FFNx's normal save.
    void normalize() {
        Item* first[256]{};
        for (auto& item : items) {
            if (!item.id || !item.amount) {
                item={};
                continue;
            }
            auto& previous=first[item.id];
            if (previous) {
                const int amount=previous->amount+item.amount;
                previous->amount=Byte(amount>100 ? 100 : amount);
                item={};
            } else {
                if (item.amount>100) item.amount=100;
                previous=&item;
            }
        }
    }

    static Inventory fromNative(const Save& save) {
        Inventory inventory{};
        memcpy(inventory.items,save.data+NativeInventoryOffset,NativeInventorySize);
        inventory.normalize();
        return inventory;
    }

    void project(Save& save) const {
        memcpy(save.data+NativeInventoryOffset,items,NativeInventorySize);
    }
};
static_assert(sizeof(Inventory)==510);

struct Checkpoint {
    Slot slot{};
    Inventory inventory{};
    bool extended=false;
};

struct ExtendedSlot {
    char magic[8];
    uint32_t checksum;
    struct Payload {
        Save save;
        Inventory inventory;
        Byte reserved[2];
    } payload;

    uint32_t payloadCrc() const {
        return crc32(reinterpret_cast<const Byte*>(&payload),sizeof(payload));
    }

    explicit ExtendedSlot(const Checkpoint& point)
        : magic{'F','F','8','Q','S','0','2','\0'}, checksum(0),
          payload{point.slot.save,point.inventory,{}} {
        checksum=payloadCrc();
    }
    ExtendedSlot()=default;

    bool decode(Checkpoint& result) const {
        if (memcmp(magic,"FF8QS02",8) || checksum!=payloadCrc() ||
            payload.reserved[0] || payload.reserved[1] || !payload.inventory.valid() ||
            memcmp(payload.save.data+NativeInventoryOffset,payload.inventory.items,NativeInventorySize))
            return false;
        Slot native{"FF8QS01",crc32(payload.save.data,Size),payload.save};
        if (!native.valid()) return false;
        result={native,payload.inventory,true};
        return true;
    }
};
static_assert(sizeof(ExtendedSlot)==5552);
}
