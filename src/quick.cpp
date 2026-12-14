// Junction VIII LoadLibrary plugin, for the FFNx 1.25.2 US Nvidia executable.
#define WIN32_LEAN_AND_MEAN
#include "storage.h"
#include "ffnx_abilities.h"
#include "ffnx_inventory.h"
#include <bcrypt.h>

namespace {
using namespace quick;
static_assert(sizeof(void*) == 4, "Build for Win32");
Files files;
Checkpoint pending;
Checkpoint sessionSave;
bool hasSessionSave=false;
bool invalidFolder=false;
Byte* pendingItems;
bool loading = false;
HWND window;
wchar_t before[256], notice[256];
UINT_PTR noticeTimer;
using Callback = void (__cdecl*)(void*);
struct Module {
    DWORD reserved[2];
    Callback enter, exit, loop;
    DWORD unused[2];
};
static_assert(sizeof(Module)==28);
template<typename T> T& at(uintptr_t address) { return *reinterpret_cast<T*>(address); }
template<typename T> T fn(uintptr_t address) { return reinterpret_cast<T>(address); }
using Proc = void (__cdecl*)();
constexpr DWORD Field = 0x46fee0, World = 0x53f0f0, Title = 0x4a24b0;
constexpr DWORD Menu = 0x4a22c0, Fight = 0x47cf60, Rewards = 0x4a2690;
Encounter<> point{};
EncounterInventory pointInventory{};
Callback previousExit;
Scene leaving;
constexpr uintptr_t Live = 0x1cfdc58;
constexpr uintptr_t Game = 0x1a79d88;
bool supported() {
    // All function addresses below are specific to this one LAA-enabled build.
    static constexpr Byte expected[] = {
        0x17,0x25,0xe9,0xf4,0xc3,0x02,0x7b,0xf7,0xb3,0xbb,0x08,0xda,0xe0,0x12,0xc1,0x97,
        0xc1,0xe1,0x9e,0xa2,0x0c,0xaa,0xbb,0x45,0x39,0xad,0x3d,0xf2,0x24,0xf0,0xa6,0x01};
    wchar_t path[MAX_PATH];
    if (uintptr_t(GetModuleHandleW(nullptr))!=0x400000 ||
        !GetModuleFileNameW(nullptr,path,MAX_PATH)) return false;
    HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,nullptr,
                         OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if (f==INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size{};
    HANDLE map=nullptr;
    if (GetFileSizeEx(f,&size) && size.QuadPart==21549056)
        map=CreateFileMappingW(f,nullptr,PAGE_READONLY,0,0,nullptr);
    CloseHandle(f);
    if (!map) return false;
    auto bytes=static_cast<Byte*>(MapViewOfFile(map,FILE_MAP_READ,0,0,0));
    CloseHandle(map);
    if (!bytes) return false;
    BCRYPT_ALG_HANDLE alg=nullptr;
    Byte hash[32]{};
    bool ok = BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)==0 &&
        BCryptHash(alg,nullptr,0,bytes,size.LowPart,hash,sizeof(hash))==0 &&
        !memcmp(expected,hash,sizeof(hash));
    if (alg) BCryptCloseAlgorithmProvider(alg,0);
    UnmapViewOfFile(bytes);
    return ok;
}

void CALLBACK clearNotice(HWND,UINT,UINT_PTR id,DWORD) {
    KillTimer(nullptr,id);
    noticeTimer=0;
    wchar_t text[256]{};
    GetWindowTextW(window,text,256);
    if (wcscmp(text,notice)==0) SetWindowTextW(window,before);
}
void inform(const wchar_t* text,const char* event) {
    files.note(event);
    if (noticeTimer) clearNotice(nullptr,0,noticeTimer,0);
    GetWindowTextW(window,before,256);
    swprintf_s(notice,L"FINAL FANTASY VIII   |   %s",text);
    SetWindowTextW(window,notice);
    noticeTimer=SetTimer(nullptr,0,2400,clearNotice);
}
bool canCapture(DWORD loop) {
    if (loop==Menu) return true; // FF8 has already captured the return position.
    if (loop==World) {
        const auto vehicle=at<DWORD>(0x20409e0);
        return !at<DWORD>(0x203ed2c) && !at<DWORD>(0x203fd50) && !at<DWORD>(0x203fd54)
            && !at<Byte>(0x2036b70) && !at<DWORD>(0x2036ae0)
            && (vehicle<=9 || vehicle==0x80) && at<int>(0xc75d14)==-1
            && at<uintptr_t>(0x20403a4)==Live+0x1260;
    }
    return loop==Field && at<int>(0x1ce4a64)==4 && !at<Byte>(0x1ce4760) &&
        at<uint16_t>(0x1cd2fc0)!=75 && at<uintptr_t>(0x1d9cf88);
}
void capture(DWORD loop) {
    const auto inventory=InventoryBinding::find(Scene::none);
    if (inventory.mode==InventoryBinding::Mode::unknown) {
        inform(L"F5   Inventaire FFNx incompatible","F5 unrecognized inventory runtime");
        return;
    }
    Checkpoint checkpoint{};
    auto& slot=checkpoint.slot;
    auto& save=slot.save;
    // The menu normally snapshots the party only after leaving gameplay.
    // Run that operation on the game thread, restoring its scratch fields.
    auto& live=at<Save>(Live);
    save=live;
    if (loop==Field) {
        Byte original[0x1d];
        memcpy(original,live.data+0xd40,sizeof(original));
        fn<Proc>(0x470250)();
        memcpy(save.data+0xd40,live.data+0xd40,sizeof(original));
        memcpy(live.data+0xd40,original,sizeof(original));
        // Returning from another module can leave ENGINE_STATE set to 2.
        save.put(0xd40,1);
    } else if (loop==World) {
        const auto oldLocation=live.get(4);
        fn<void(__cdecl*)(Byte*,int)>(0x549e80)(save.data+0x1260,5);
        save.put(4,live.get(4));
        live.put(4,oldLocation);
        save.put(0xd40,2);
        save.put(0xd42,at<uint16_t>(0x1cd2fc0));
        save.put(0xd44,at<uint16_t>(0x1ce4880));
    }
    if (inventory.items) {
        checkpoint.extended=true;
        memcpy(&checkpoint.inventory,inventory.items,sizeof(checkpoint.inventory));
        checkpoint.inventory.normalize();
        checkpoint.inventory.project(save);
    }
    slot.seal();
    bool saved=false;
    if (files.configured()) {
        saved=files.write(checkpoint);
    } else if (slot.valid() && (!checkpoint.extended || checkpoint.inventory.valid())) {
        sessionSave=checkpoint;
        hasSessionSave=true;
        saved=true;
    }
    if (saved) {
        fn<void(__cdecl*)(int)>(0x4b92c0)(0x13); // game's save-confirmation sound
        if (files.configured()) {
            inform(L"F5   Sauvegarde rapide sur disque",checkpoint.extended ?
                   "F5 saved with FFNx inventory":"F5 saved");
        } else {
            inform(L"F5   Sauvegarde rapide pour cette session","F5 saved to session memory");
        }
    } else {
        inform(L"Échec de la sauvegarde rapide","F5 invalid state or write failed");
    }
}

// FFHandleModuleChange invokes this once, AFTER the previous module's exit.
// FF8 then executes its normal post-load transition, never a title/menu frame.
void __cdecl enterLoad(void* game) {
    auto& s=pending.slot.save;
    if (leaving==Scene::battle) {
        // Close the battle UI without awarding XP or writing a result.
        fn<Proc>(0x46b440)();
        at<WORD>(0x1cdbfe0)=0;
        fn<Proc>(0x4a92f0)();
    } else if (leaving==Scene::cards) {
        fn<Proc>(0x537db0)();
        fn<Proc>(0x4972a0)();
    }
    leaving=Scene::none;
    at<DWORD>(0x1cff848)=0; // the next fight must initialize its stage
    at<DWORD>(0x1dcd798)=0;
    at<WORD>(0x1cdbfe0)=0;
    at<Byte>(0x1cff6e7)=0;
    at<uint16_t>(0x1ce0758)=0;
    at<Byte>(0x1ce4760)=0;
    at<Byte>(0x1ce4903)=0;
    at<uint16_t>(0x1ce4958)=0;
    at<Byte>(0x1ce4902)=0;
    at<uint16_t>(0x1cdbfe8)=0x49;
    at<DWORD>(0x1cd2ec8)=0;
    at<Save>(Live)=s;
    if (pendingItems) {
        memcpy(pendingItems,&pending.inventory,sizeof(pending.inventory));
        pendingItems=nullptr;
    }
    at<uint16_t>(0x1d2bad2)=uint16_t(s.get(0xcdc)+s.get(0xcd0)+s.get(0xce2)+s.get(0xce0)+s.get(10));
    fn<Proc>(0x495ef0)();  // recompute derived stats
    fn<Proc>(0x4c2ff0)();
    fn<Proc>(0x4c3010)();
    auto& volume=at<Byte>(0x1cfe73b);
    if (volume<20) volume=100;
    fn<void(__cdecl*)(int)>(0x46a390)(volume);
    fn<Proc>(0x4c2fd0)();
    at<Byte>(0x1d8cb4e)=0;
    fn<Callback>(0x470560)(game);
    files.note("F9 entered native load");
    loading=false;
}
void __cdecl endEncounter(void* game) {
    // FFHandleModuleChange calls exit before it installs the next module.
    // Even two consecutive fights against the same group have distinct lives.
    point.release();
    at<Callback>(reinterpret_cast<uintptr_t>(game)+0xb3c)=previousExit;
    previousExit(game);
    files.note("Encounter point released");
}
Scene activeScene() {
    const WORD state=at<WORD>(0x1cd8fc6);
    if (state==8 && at<DWORD>(0x1dcd798)==1) return Scene::cards;
    if (state==3 && at<DWORD>(0x1cff848)==1 && at<DWORD>(0x1d27b04)>=2 &&
        at<WORD>(0x1cdbfe0)==3) return Scene::battle;
    return Scene::none;
}
bool tryKey(WPARAM key) {
    const auto g=at<uintptr_t>(Game);
    if (!g || at<HWND>(g+0x5c)!=window || loading || at<DWORD>(g+0xa64) ||
        at<DWORD>(0x209a798)) return false;
    const auto loop=at<DWORD>(g+0xb40);
    // Let startup and credits finish before checking FFNx's runtime layout.
    // FFNx installs the appropriate ability hooks when it loads the kernel.
    if (loop!=Title && loop!=Menu && loop!=Field && loop!=World && loop!=Fight && loop!=Rewards)
        return false;
    const auto scene=loop==Fight ? activeScene() : Scene::none;
    if (!nativeGfAbilityLayout(reinterpret_cast<const Byte*>(0x495d80))) {
        inform(L"Sauvegarde rapide désactivée : capacités GF incompatibles",
               "Quick save/load refused: unsupported GF ability layout");
        return true;
    }
    if (loop==Fight) {
        if (scene==Scene::none) return false;
        const bool battle=scene==Scene::battle;
        if (key==VK_F5) {
            // F9 can leave as soon as the HUD exists. F5 needs all actors.
            if (battle && (at<DWORD>(0x1d27b04)!=4 || at<Byte>(0x1d280c3) ||
                           at<Byte>(0x1cff6e7))) return false;
            const auto inventory=InventoryBinding::find(scene);
            if (inventory.mode==InventoryBinding::Mode::unknown) {
                inform(L"F5   Inventaire FFNx incompatible","F5 unrecognized encounter inventory");
                return true;
            }
            auto& exit=at<Callback>(g+0xb3c);
            if (!exit) return false;
            if (exit!=endEncounter) {
                previousExit=exit;
                exit=endEncounter;
            }
            point.capture(scene);
            pointInventory.capture(inventory);
            fn<void(__cdecl*)(int)>(0x4b92c0)(0x13);
            inform(battle?L"F5   Combat mémorisé pour cette rencontre":L"F5   Triple Triad mémorisé pour ce match",
                   battle?"F5 battle captured":"F5 cards captured");
            return true;
        }
        if (at<Callback>(g+0xb3c)==endEncounter && point.contains(scene)) {
            const auto inventory=InventoryBinding::find(scene);
            if (!pointInventory.matches(inventory)) {
                inform(L"F9   Inventaire FFNx incompatible","F9 encounter inventory mismatch");
                return true;
            }
            point.restore(scene);
            pointInventory.restore(inventory);
            inform(battle?L"F9   Combat restauré":L"F9   Triple Triad restauré",
                   battle?"F9 battle restored":"F9 cards restored");
            return true;
        }
    } else if (key==VK_F5) {
        if (loop==Title) {
            inform(L"F5   Aucune partie en cours","F5 at title");
            return true;
        }
        if (!canCapture(loop)) return false;
        if (invalidFolder) {
            inform(L"FF8_QUICKSAVE_DIR : chemin absolu invalide","Invalid quicksave directory");
            return true;
        }
        capture(loop);
        return true;
    }
    if (invalidFolder) {
        inform(L"FF8_QUICKSAVE_DIR : chemin absolu invalide","Invalid quicksave directory");
        return true;
    }
    bool backup=false;
    if (!files.configured()) {
        if (!hasSessionSave) {
            inform(L"Aucune sauvegarde rapide pour cette session","F9 no session save");
            return true;
        }
        pending=sessionSave;
    } else if (!Files::read(files.current,pending)) {
        if (!Files::read(files.backup,pending)) {
            inform(L"Aucune sauvegarde rapide valide","F9 no valid file");
            return true;
        }
        backup=true;
    }
    const auto inventory=InventoryBinding::find(Scene::none);
    if (inventory.mode==InventoryBinding::Mode::unknown ||
        (pending.extended && !inventory.items)) {
        inform(L"F9   Inventaire FFNx incompatible","F9 incompatible inventory for disk save");
        return true;
    }
    const bool nativeImport=inventory.items && !pending.extended;
    if (nativeImport) {
        pending.inventory=Inventory::fromNative(pending.slot.save);
        pending.inventory.project(pending.slot.save);
        pending.slot.seal();
    }
    Module mod{{},enterLoad,fn<Callback>(0x56d970),fn<Callback>(0x470630),{}};
    using Switch = int (__cdecl*)(const Module*,void*);
    if (fn<Switch>(0x409a57)(&mod,reinterpret_cast<void*>(g))) {
        pendingItems=inventory.items;
        leaving=scene;
        loading=true;
        if (nativeImport) {
            inform(L"F9   Sauvegarde sans inventaire étendu",backup ?
                   "F9 queued backup, imported native inventory":"F9 queued, imported native inventory");
        } else {
            inform(backup ? L"F9   Restauration de la copie de secours":L"F9   Chargement rapide",
                   backup ? "F9 queued backup":(pending.extended ? "F9 queued with FFNx inventory":"F9 queued"));
        }
        return true;
    }
    return false;
}
UINT_PTR retryTimer;
WPARAM queued;
DWORD since;
void CALLBACK retry(HWND,UINT,UINT_PTR id,DWORD now) {
    if (id!=retryTimer) return;
    if (now-since>=60000) inform(L"Action rapide expirée","Quick action timed out");
    else if (!tryKey(queued)) return;
    KillTimer(nullptr,id);
    retryTimer=0;
}
void onKey(WPARAM key) {
    if (retryTimer) {
        KillTimer(nullptr,retryTimer);
        retryTimer=0;
    }
    if (loading || tryKey(key)) return;
    queued=key;
    since=GetTickCount();
    retryTimer=SetTimer(nullptr,0,16,retry);
    if (retryTimer) inform(key==VK_F5?L"F5   En attente de la fin de la transition":
        L"F9   En attente de la fin de la transition",key==VK_F5?"F5 deferred":"F9 deferred");
    else inform(L"Action rapide indisponible","Quick action timer failed");
}
LRESULT CALLBACK messages(int code,WPARAM mode,LPARAM data) {
    if (code==HC_ACTION && mode==PM_REMOVE) {
        auto& m=*reinterpret_cast<MSG*>(data);
        if (m.hwnd==window && m.message==WM_KEYDOWN && (m.wParam==VK_F5 || m.wParam==VK_F9)) {
            if (!(m.lParam & (1L<<30))) onKey(m.wParam);
            m.message=WM_NULL;
        }
    }
    return CallNextHookEx(nullptr,code,mode,data);
}
DWORD WINAPI start(void*) {
    if (!supported()) {
        OutputDebugStringA("FFVIII Quick Save: unsupported FF8 executable. Disabled.");
        return 0;
    }
    wchar_t folder[MAX_PATH]{};
    // Disk storage is opt-in. With no directory selected, all checkpoints
    // live in memory and the mod never opens a save or log file.
    const DWORD len=GetEnvironmentVariableW(L"FF8_QUICKSAVE_DIR",folder,MAX_PATH);
    invalidFolder=len>=MAX_PATH || (len && !files.init(folder));
    // Only the window thread of this instance; no global hotkeys or game-code patch.
    for (int i=0;i<1200;++i) {
        Sleep(50);
        auto game=at<volatile uintptr_t>(Game);
        if (!game) continue;
        HWND hwnd=at<HWND>(game+0x5c);
        DWORD pid=0, thread=GetWindowThreadProcessId(hwnd,&pid);
        if (!thread || pid!=GetCurrentProcessId()) continue;
        window=hwnd;
        HANDLE owner=OpenThread(SYNCHRONIZE,FALSE,thread);
        if (!owner) { files.note("FF8 window thread not found"); return 0; }
        HHOOK h=SetWindowsHookExW(WH_GETMESSAGE,messages,nullptr,thread);
        files.note(h?"Quick Save 1.12 ready":"Could not register game keys");
        if (h) {
            WaitForSingleObject(owner,INFINITE);
            UnhookWindowsHookEx(h);
        }
        CloseHandle(owner);
        return 0;
    }
    files.note("FF8 window not found");
    return 0;
}
}
BOOL WINAPI DllMain(HINSTANCE self,DWORD reason,LPVOID) {
    if (reason==DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(self);
        HANDLE worker=CreateThread(nullptr,0,start,nullptr,0,nullptr);
        if (worker) CloseHandle(worker);
    }
    return TRUE;
}
