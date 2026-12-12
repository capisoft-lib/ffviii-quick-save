#include "../src/storage.h"
#include <cassert>
using namespace quick;
int main() {
    wchar_t dir[MAX_PATH],root[MAX_PATH];
    assert(GetTempPathW(MAX_PATH,root));
    swprintf_s(dir,L"%sFF8QuickTest-%lu",root,GetCurrentProcessId());
    assert(CreateDirectoryW(dir,nullptr));
    Files files;
    assert(files.init(dir));
    Slot a{},b{},loaded{};
    assert(!Files::read(files.current,loaded));
    assert(!files.write(a));
    a.save.put(0xd40,1);
    a.save.put(0xd42,165);
    memcpy(a.save.data+0xd60,"FF-8",4);
    a.save.data[0xe2c]=1;
    a.seal();
    assert(a.valid());
    assert(files.write(a));
    b=a;
    b.save.put(0xd40,2);
    b.seal();
    assert(files.write(b));
    assert(Files::read(files.current,loaded) && loaded.save.module()==2);
    assert(Files::read(files.backup,loaded) && loaded.save.module()==1);
    for (size_t n=0;n<sizeof(a);++n) {
        Slot bad=a;
        reinterpret_cast<Byte*>(&bad)[n]^=1;
        assert(!bad.valid());
    }
    HANDLE file=CreateFileW(files.current,GENERIC_WRITE,0,nullptr,TRUNCATE_EXISTING,0,nullptr);
    assert(file!=INVALID_HANDLE_VALUE);CloseHandle(file);
    assert(!Files::read(files.current,loaded));
    assert(files.write(b));
    assert(Files::read(files.backup,loaded) && loaded.save.module()==1);
    b.save.put(0xd40,3); b.seal();
    assert(!files.write(b));
    assert(Files::read(files.current,loaded) && loaded.save.module()==2);
    assert(DeleteFileW(files.current) && DeleteFileW(files.backup) && RemoveDirectoryW(dir));
    puts("PASS - slot validation, 5040 corruptions, rotation, truncation and recovery");
}
