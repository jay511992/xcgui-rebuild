#pragma once
// Helpers for NEW paired-process tests; existing regression sources stay unchanged.
#include <windows.h>
#include <psapi.h>
#include <bcrypt.h>
#include <array>
#include <filesystem>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>
#include "xcgui_rebuild.h"

// Standalone public probes have no comparison input. An unset identity cannot
// match the digest of a file, so a reference file is never loaded by default.
#ifndef XCGUI_REFERENCE_SHA256
#define XCGUI_REFERENCE_SHA256 ""
#endif

namespace test_support {
inline int checks=0;
inline void require(bool value,const char* message) { ++checks; if(!value) { throw std::runtime_error(message); } }
inline bool absent(const wchar_t* name) {
    HMODULE modules[1024]{}; DWORD bytes=0;
    if(!EnumProcessModules(GetCurrentProcess(),modules,sizeof(modules),&bytes) || bytes>sizeof(modules)) { return false; }
    for(DWORD i=0;i<bytes/sizeof(HMODULE);++i) {
        wchar_t path[32768]{};
        if(!GetModuleFileNameW(modules[i],path,32768)) { return false; }
        const wchar_t* base=wcsrchr(path,L'\\');
        if(_wcsicmp(base ? base+1 : path,name)==0) { return false; }
    }
    return true;
}
inline std::string digest_file(const std::filesystem::path& path) {
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    require(bool(file),"open pinned input"); const auto length=file.tellg();
    require(length>0 && static_cast<unsigned long long>(length)<=(std::numeric_limits<ULONG>::max)(),"bounded hash input");
    file.seekg(0); std::vector<BYTE> bytes(static_cast<std::size_t>(length));
    file.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()));
    require(bool(file),"complete hash input");
    std::vector<BYTE> object; // outlives State's BCryptDestroyHash
    struct State {
        BCRYPT_ALG_HANDLE alg=nullptr; BCRYPT_HASH_HANDLE hash=nullptr;
        ~State() { if(hash) { BCryptDestroyHash(hash); } if(alg) { BCryptCloseAlgorithmProvider(alg,0); } }
    } state;
    require(BCryptOpenAlgorithmProvider(&state.alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)==0,"SHA256 provider");
    DWORD size=0,got=0;
    require(BCryptGetProperty(state.alg,BCRYPT_OBJECT_LENGTH,reinterpret_cast<PUCHAR>(&size),sizeof(size),&got,0)==0,"SHA256 buffer size");
    object.resize(size); std::array<BYTE,32> digest{};
    require(BCryptCreateHash(state.alg,&state.hash,object.data(),size,nullptr,0,0)==0,"SHA256 create");
    require(BCryptHashData(state.hash,bytes.data(),static_cast<ULONG>(bytes.size()),0)==0,"SHA256 update");
    require(BCryptFinishHash(state.hash,digest.data(),static_cast<ULONG>(digest.size()),0)==0,"SHA256 finish");
    char result[65]{};
    for(std::size_t i=0;i<digest.size();++i) { sprintf_s(result+i*2,3,"%02x",digest[i]); }
    return result;
}
} // namespace test_support
