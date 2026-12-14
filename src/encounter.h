#pragma once
#include "slot.h"

namespace quick {
// These structures include links between engine task pools. Only restore
// within the lifetime of the owning module. Never serialize process pointers.
enum class Scene { none, battle, cards };
struct GameMemory {
    static void* address(uintptr_t value) { return reinterpret_cast<void*>(value); }
};

template<class Memory=GameMemory>
class Encounter {
    template<uintptr_t Begin, uintptr_t End>
    struct Region {
        static_assert(End > Begin);
        Byte bytes[End-Begin];
        void transfer(bool restore) {
            auto p = Memory::address(Begin);
            if (restore) memcpy(p,bytes,sizeof(bytes));
            else memcpy(bytes,p,sizeof(bytes));
        }
    };
    Scene kind=Scene::none;
    Region<0x1cfdc58,0x1cfdc58+Size> live;
    Region<0x1a78c88,0x1a79088> scratch; // UI work area from 403E00
    Region<0x1d2b330,0x1d2b51d> windows; // choice text and selection
    // Party, battle director, combatants, command queues, ATB and AI.
    Region<0x1cff000,0x1cff6f8> party;
    Region<0x1d277c4,0x1d2a27c> combat;
    Region<0x1d74e98,0x1d76aa0> hud;
    Region<0x1d96a88,0x1d9b2c4> tasks; // leave FFNx's draw buffer index alone
    // Triple Triad's state machine, card inventory, task lists and table.
    Region<0xb96a08,0xb96a5c> dialogs;
    Region<0x1dcd6f0,0x1dce450> match;
    Region<0x1dee450,0x1dee684> board;
    Region<0x1dee6a0,0x1deedac> cardTasks;
    Region<0x1dfe904,0x1dff43c> cardUI;

    void transfer(bool restore) {
        live.transfer(restore);
        scratch.transfer(restore);
        windows.transfer(restore);
        if (kind==Scene::battle) {
            party.transfer(restore);
            combat.transfer(restore);
            hud.transfer(restore);
            tasks.transfer(restore);
        } else if (kind==Scene::cards) {
            dialogs.transfer(restore);
            match.transfer(restore);
            board.transfer(restore);
            cardTasks.transfer(restore);
            cardUI.transfer(restore);
        }
    }
public:
    void capture(Scene scene) {
        kind=scene;
        if (kind!=Scene::none) transfer(false);
    }
    bool contains(Scene scene) const { return scene!=Scene::none && scene==kind; }
    bool restore(Scene scene) {
        if (!contains(scene)) return false;
        transfer(true);
        return true;
    }
    void release() { kind=Scene::none; }
};
}
