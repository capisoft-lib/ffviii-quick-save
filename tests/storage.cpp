#include "../src/storage.h"
#include "../src/ffnx_abilities.h"
#include <cassert>
using namespace quick;
int main() {
    wchar_t dir[MAX_PATH],root[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,root));
    swprintf_s(dir,L"%sFF8QuickTest-%lu",root,GetCurrentProcessId());
    Files files;
    assert(!files.configured());
    files.note("No disk log without opt-in");
    assert(!files.init(L"."));
    assert(!files.init(L"C:relative"));
    assert(files.init(dir));
    assert(files.configured() && GetFileAttributesW(dir)==INVALID_FILE_ATTRIBUTES);
    files.note("The specified folder does not exist yet");
    assert(GetFileAttributesW(dir)==INVALID_FILE_ATTRIBUTES);
    Checkpoint a{},b{},loaded{};
    assert(!Files::read(files.current,loaded));
    assert(!files.write(a));
    assert(GetFileAttributesW(dir)==INVALID_FILE_ATTRIBUTES);
    a.slot.save.put(0xd40,1);
    a.slot.save.put(0xd42,165);
    memcpy(a.slot.save.data+0xd60,"FF-8",4);
    a.slot.save.data[0xe2c]=1;
    a.slot.save.data[NativeInventoryOffset]=1;
    a.slot.save.data[NativeInventoryOffset+1]=12;
    a.slot.seal();
    assert(a.slot.valid());
    assert(files.write(a));
    b=a;
    b.extended=true;
    b.inventory=Inventory::fromNative(a.slot.save);
    b.inventory.items[198]={199,3};
    b.inventory.items[254]={255,100};
    b.inventory.project(b.slot.save);
    b.slot.save.put(0xd40,2);
    b.slot.seal();
    assert(files.write(b));
    assert(Files::read(files.current,loaded) && loaded.extended && loaded.slot.save.module()==2);
    assert(!memcmp(&loaded.inventory,&b.inventory,sizeof(Inventory)));
    assert(Files::read(files.backup,loaded) && !loaded.extended && loaded.slot.save.module()==1);
    assert(!memcmp(&loaded.slot,&a.slot,sizeof(Slot)) && loaded.inventory.items[198].id==0);
    for (size_t n=0;n<sizeof(Slot);++n) {
        Slot bad=a.slot;
        reinterpret_cast<Byte*>(&bad)[n]^=1;
        assert(!bad.valid());
    }
    const ExtendedSlot good(b);
    for (size_t n=0;n<sizeof(good);++n) {
        ExtendedSlot bad=good;
        reinterpret_cast<Byte*>(&bad)[n]^=1;
        assert(!bad.decode(loaded));
    }
    auto invalid=b;
    invalid.inventory.items[199]={199,1};
    assert(!files.write(invalid)); // Duplicate ID with a valid payload checksum.
    invalid=b;
    invalid.inventory.items[0].amount=13;
    assert(!files.write(invalid)); // Native and extended views disagree.
    invalid.inventory.items[0]={1,99};
    invalid.inventory.items[1]={1,8};
    invalid.inventory.items[2]={5,0};
    invalid.inventory.normalize();
    assert(invalid.inventory.valid() && invalid.inventory.items[0].amount==100);
    assert(!invalid.inventory.items[1].id && !invalid.inventory.items[2].id);
    HANDLE file=CreateFileW(files.current,GENERIC_WRITE,0,nullptr,TRUNCATE_EXISTING,0,nullptr);
    assert(file!=INVALID_HANDLE_VALUE);CloseHandle(file);
    assert(!Files::read(files.current,loaded));
    assert(files.write(b));
    assert(Files::read(files.backup,loaded) && !loaded.extended && loaded.slot.save.module()==1);
    assert(files.write(a));
    assert(Files::read(files.backup,loaded) && loaded.extended && loaded.inventory.items[254].id==255);
    b.slot.save.put(0xd40,3); b.slot.seal();
    assert(!files.write(b));
    assert(Files::read(files.current,loaded) && !loaded.extended && loaded.slot.save.module()==1);
    assert(DeleteFileW(files.current) && DeleteFileW(files.backup) && RemoveDirectoryW(dir));
    puts("PASS - legacy and extended saves, 10592 corruptions, validation, rotation and recovery");
    Byte gfStats[0x61]{0x83,0xec,0x0c,0x53,0x8b,0x5c,0x24,0x14};
    const Byte mask[]={0xc7,0x44,0x24,0x14,0x02,0x00,0x00,0x00};
    memcpy(gfStats+0x59,mask,sizeof(mask));
    assert(nativeGfAbilityLayout(gfStats));
    gfStats[0x5d]=4;
    assert(!nativeGfAbilityLayout(gfStats));
    gfStats[0x5d]=2;
    gfStats[0]=0xe9;
    assert(!nativeGfAbilityLayout(gfStats));
    puts("PASS - explicit disk storage and rejection of changed GF ability layouts");
}
