#pragma once
#include <windows.h>
#include "encounter.h"
#include "inventory.h"

namespace quick {
// AddMoreItems redirects these operands in the supported US Nvidia executable.
// The storage is private to FFNx, so confirm the redirects and the backing
// module before touching it. All calls run on the FF8 game thread.
struct InventoryBinding {
    enum class Mode { unknown, native, extended };
    Mode mode=Mode::unknown;
    Byte* items=nullptr;
    Byte* battle=nullptr;
    Byte* pendingRows=nullptr;
    static constexpr unsigned BattleRows=96;
    static constexpr unsigned BattleBytes=BattleRows*5;

    static InventoryBinding find(Scene scene) {
        constexpr uintptr_t add=0x47ed00;
        if (!opcode(add+0x10,"\xb8",1) || !opcode(add+0x2b,"\xb8",1) ||
            !opcode(add+0x24,"\x81\xfe",2) || !opcode(add+0x3c,"\x81\xf9",2)) return {};
        const auto items=operand(add+0x10);
        const auto slots=operand(add+0x24);
        if (items!=operand(add+0x2b) || slots!=operand(add+0x3c)) return {};
        if (items==0x1cfe79c && slots==198) return {Mode::native};
        if (slots!=255 || items==0x1cfe79c) return {};

        MEMORY_BASIC_INFORMATION memory{};
        if (!VirtualQuery(reinterpret_cast<const void*>(items),&memory,sizeof(memory))) return {};
        const auto driver=static_cast<HMODULE>(memory.AllocationBase);
        if ((driver!=GetModuleHandleW(L"eax.dll") && driver!=GetModuleHandleW(L"AF3DN.P")) ||
            !driver || !GetProcAddress(driver,"new_dll_graphics_driver") ||
            !writable(driver,items,sizeof(Inventory))) return {};

        InventoryBinding result{Mode::extended,reinterpret_cast<Byte*>(items)};
        if (scene!=Scene::battle) return result;

        // Battle exit writes these item rows back to the main inventory.
        // The item list also keeps a separate byte per row for pending actions.
        constexpr uintptr_t writeback=0x4868c0;
        constexpr uintptr_t listUpdate=0x4fdd90;
        constexpr uintptr_t listInit=0x4ff0c0;
        if (!opcode(writeback+0x68,"\xbf",1) || !opcode(writeback+0xb7,"\x81\xff",2) ||
            !opcode(listUpdate+0x523,"\x8b",1) || !opcode(listInit+0xc9,"\xc6\x80",2))
            return {};
        const auto battle=operand(writeback+0x68);
        const auto rows=operand(listInit+0xc9);
        if (!writable(driver,battle,BattleBytes) || !writable(driver,rows,BattleRows) ||
            operand(writeback+0xb7)!=battle+BattleBytes ||
            operand(writeback+0x79)!=items || operand(writeback+0x94)!=items ||
            operand(listUpdate+0x523)!=rows ||
            overlaps(items,sizeof(Inventory),battle,BattleBytes) ||
            overlaps(items,sizeof(Inventory),rows,BattleRows) ||
            overlaps(battle,BattleBytes,rows,BattleRows)) return {};
        result.battle=reinterpret_cast<Byte*>(battle);
        result.pendingRows=reinterpret_cast<Byte*>(rows);
        return result;
    }

private:
    static bool opcode(uintptr_t operandAddress,const char* prefix,unsigned size) {
        return !memcmp(reinterpret_cast<const void*>(operandAddress-size),prefix,size);
    }

    static uintptr_t operand(uintptr_t address) {
        uintptr_t value;
        memcpy(&value,reinterpret_cast<const void*>(address),sizeof(value));
        return value;
    }

    static bool writable(HMODULE driver,uintptr_t address,unsigned size) {
        MEMORY_BASIC_INFORMATION m{};
        // FFNx 1.25.2 leaves the page containing the battle lists executable.
        if (!VirtualQuery(reinterpret_cast<const void*>(address),&m,sizeof(m)) ||
            m.AllocationBase!=driver || m.State!=MEM_COMMIT || m.Type!=MEM_IMAGE ||
            (m.Protect!=PAGE_READWRITE && m.Protect!=PAGE_EXECUTE_READWRITE)) return false;
        const auto offset=address-reinterpret_cast<uintptr_t>(m.BaseAddress);
        return offset<m.RegionSize && size<=m.RegionSize-offset;
    }

    static bool overlaps(uintptr_t a,unsigned sizeA,uintptr_t b,unsigned sizeB) {
        return a<b ? b-a<sizeA : a-b<sizeB;
    }
};

struct EncounterInventory {
    InventoryBinding binding{};
    Inventory items;
    Byte battle[InventoryBinding::BattleBytes];
    Byte pendingRows[InventoryBinding::BattleRows];

    void capture(const InventoryBinding& current) {
        binding=current;
        if (current.items) memcpy(&items,current.items,sizeof(items));
        if (current.battle) {
            memcpy(battle,current.battle,sizeof(battle));
            memcpy(pendingRows,current.pendingRows,sizeof(pendingRows));
        }
    }

    bool matches(const InventoryBinding& current) const {
        return current.mode!=InventoryBinding::Mode::unknown && binding.mode==current.mode &&
            binding.items==current.items && binding.battle==current.battle &&
            binding.pendingRows==current.pendingRows;
    }

    void restore(const InventoryBinding& current) const {
        if (current.items) memcpy(current.items,&items,sizeof(items));
        if (current.battle) {
            memcpy(current.battle,battle,sizeof(battle));
            memcpy(current.pendingRows,pendingRows,sizeof(pendingRows));
        }
    }
};
}
