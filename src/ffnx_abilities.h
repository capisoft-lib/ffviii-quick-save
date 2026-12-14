#pragma once
#include "slot.h"

namespace quick {
inline bool nativeGfAbilityLayout(const Byte* stats) {
    // On the supported US Nvidia executable, FFNx AddMoreAbility replaces
    // this routine when learned abilities use a separate table (IDs 128+).
    // Require the native entry and native mask size before snapshotting.
    constexpr Byte entry[]={0x83,0xec,0x0c,0x53,0x8b,0x5c,0x24,0x14};
    constexpr Byte mask[]={0xc7,0x44,0x24,0x14,0x02,0x00,0x00,0x00};
    return !memcmp(stats,entry,sizeof(entry)) && !memcmp(stats+0x59,mask,sizeof(mask));
}
}
