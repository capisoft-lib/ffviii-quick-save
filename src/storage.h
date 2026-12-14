#pragma once
#include <windows.h>
#include <stdio.h>
#include "inventory.h"

namespace quick {
struct Files {
    wchar_t current[MAX_PATH]{}, backup[MAX_PATH]{}, temp[MAX_PATH]{}, log[MAX_PATH]{};
    bool init(const wchar_t* folder) {
        if (wcslen(folder)>MAX_PATH-30) return false;
        if (!CreateDirectoryW(folder,nullptr) && GetLastError()!=ERROR_ALREADY_EXISTS) return false;
        swprintf_s(current,L"%s\\quick.ff8qs",folder);
        swprintf_s(backup,L"%s\\previous.ff8qs",folder);
        swprintf_s(temp,L"%s\\quick.%lu.tmp",folder,GetCurrentProcessId());
        swprintf_s(log,L"%s\\QuickSave.log",folder);
        return true;
    }
    static bool read(const wchar_t* path, Checkpoint& result) {
        HANDLE f = CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,nullptr,
                                OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if (f==INVALID_HANDLE_VALUE) return false;
        LARGE_INTEGER size{};
        bool ok=false;
        if (GetFileSizeEx(f,&size)) {
            DWORD n=0;
            if (size.QuadPart==sizeof(Slot)) {
                Slot slot{};
                ok=ReadFile(f,&slot,sizeof(slot),&n,nullptr) && n==sizeof(slot) && slot.valid();
                if (ok) result={slot,{},false};
            } else if (size.QuadPart==sizeof(ExtendedSlot)) {
                ExtendedSlot slot{};
                ok=ReadFile(f,&slot,sizeof(slot),&n,nullptr) && n==sizeof(slot) && slot.decode(result);
            }
        }
        CloseHandle(f);
        return ok;
    }
    bool write(const Checkpoint& point) const {
        if (!point.slot.valid()) return false;
        const ExtendedSlot extended(point);
        Checkpoint check{};
        if (point.extended && !extended.decode(check)) return false;
        const void* bytes=point.extended ? static_cast<const void*>(&extended) : &point.slot;
        const DWORD size=point.extended ? sizeof(extended) : sizeof(point.slot);
        HANDLE f = CreateFileW(temp,GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        if (f==INVALID_HANDLE_VALUE) return false;
        DWORD n=0;
        bool ok=WriteFile(f,bytes,size,&n,nullptr) && n==size && FlushFileBuffers(f);
        CloseHandle(f);
        ok=ok && read(temp,check) && check.extended==point.extended &&
            !memcmp(&check.slot,&point.slot,sizeof(Slot)) &&
            (!point.extended || !memcmp(&check.inventory,&point.inventory,sizeof(Inventory)));
        if (ok && read(current,check)) {
            // Make the last verified file the backup before installing the new one.
            ok = CopyFileW(current,backup,FALSE)!=FALSE;
        }
        if (ok) ok = MoveFileExW(temp,current,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=FALSE;
        if (!ok) DeleteFileW(temp);
        return ok;
    }
    void note(const char* message) const {
        SYSTEMTIME t; GetLocalTime(&t);
        WIN32_FILE_ATTRIBUTE_DATA a{};
        bool rotate = GetFileAttributesExW(log,GetFileExInfoStandard,&a) && a.nFileSizeLow>65536;
        FILE* f=nullptr;
        if (_wfopen_s(&f,log,rotate?L"wb":L"ab")==0) {
            fprintf(f,"%04u-%02u-%02u %02u:%02u:%02u %s\r\n",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,message);
            fclose(f);
        }
    }
};
}
