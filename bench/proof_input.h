// SPDX-License-Identifier: LGPL-2.1-or-later
// Read-only input mapping for physical proof tools. No writes or retention.
#pragma once
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#if defined(_WIN32)
#define NOMINMAX
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif
namespace proof {
struct View {
    const uint8_t* p;
    size_t n;
    void range(size_t at,size_t len)const{
        if(at>n||len>n-at)throw std::runtime_error("physical proof range");
    }
    View sub(size_t at,size_t len)const{range(at,len);return {p+at,len};}
    uint64_t get(size_t at,unsigned len,bool le=false)const{
        if(len>8)throw std::runtime_error("physical proof integer length");
        range(at,len);uint64_t v=0;
        for(unsigned i=0;i<len;++i)v=(v<<8)|p[at+(le?len-1-i:i)];
        return v;
    }
};
class MappedInput {
    const uint8_t* p_=nullptr;size_t n_=0;
#if defined(_WIN32)
    HANDLE file_=INVALID_HANDLE_VALUE, map_=nullptr;
    void close(){if(p_)UnmapViewOfFile(p_);if(map_)CloseHandle(map_);if(file_!=INVALID_HANDLE_VALUE)CloseHandle(file_);}
#else
    int fd_=-1;
    void close(){if(p_)munmap(const_cast<uint8_t*>(p_),n_);if(fd_>=0)::close(fd_);}
#endif
public:
    explicit MappedInput(const char* path){
#if defined(_WIN32)
        file_=CreateFileA(path,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        LARGE_INTEGER size{};
        if(file_==INVALID_HANDLE_VALUE||!GetFileSizeEx(file_,&size)||size.QuadPart<=0||uint64_t(size.QuadPart)>SIZE_MAX){close();throw std::runtime_error("input open/size");}
        n_=size_t(size.QuadPart);map_=CreateFileMappingA(file_,nullptr,PAGE_READONLY,0,0,nullptr);
        if(map_)p_=static_cast<const uint8_t*>(MapViewOfFile(map_,FILE_MAP_READ,0,0,0));
#else
        fd_=open(path,O_RDONLY);struct stat st{};
        if(fd_<0||fstat(fd_,&st)||!S_ISREG(st.st_mode)||st.st_size<=0||uint64_t(st.st_size)>SIZE_MAX){close();throw std::runtime_error("input open/size");}
        n_=size_t(st.st_size);void* p=mmap(nullptr,n_,PROT_READ,MAP_PRIVATE,fd_,0);
        if(p!=MAP_FAILED)p_=static_cast<const uint8_t*>(p);
#endif
        if(!p_){close();throw std::runtime_error("input mapping");}
    }
    MappedInput(const MappedInput&)=delete;MappedInput& operator=(const MappedInput&)=delete;
    ~MappedInput(){close();}
    View view()const{return {p_,n_};}
};
}
