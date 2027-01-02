/* SPDX-License-Identifier: LGPL-2.1-or-later
 * Optional Linux/glibc physical CR3 allocation-event audit, no performance timing.
 * Build with -Wl,--export-dynamic -ldl -pthread, linked to the exact candidate.
 */
#define _GNU_SOURCE
#include <assert.h>
#include <dlfcn.h>
#include <errno.h>
#include <malloc.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <unistd.h>
#include "lamaraw.h"
// Linux/glibc audit-only. Interpose dynamic allocations in one decode, after
// caller input/output/ref/context already allocated. Static bounded tracking
// table does not allocate and is reset before each call. Cumulative requested
// and usable sizes deliberately charge every allocation/reallocation event.
extern void *__libc_malloc(size_t);extern void *__libc_calloc(size_t,size_t);extern void *__libc_realloc(void*,size_t);extern void __libc_free(void*);extern void *__libc_memalign(size_t,size_t);
#define CAP (1u<<17)
static struct entry{void*p;size_t n;}tab[CAP];static atomic_flag guard=ATOMIC_FLAG_INIT;static _Atomic int active=0;
static uint64_t allocs,requests,usable,live,peak,largest,mmaps,mapped,threads,unknown_frees,overflows;
static void lock(void){while(atomic_flag_test_and_set_explicit(&guard,memory_order_acquire)){} }static void unlock(void){atomic_flag_clear_explicit(&guard,memory_order_release);}
static size_t hashp(void*p){return ((uintptr_t)p>>4)&(CAP-1u);}
static void put(void*p,size_t req){if(!p||!atomic_load(&active))return;size_t n=malloc_usable_size(p);lock();size_t k=hashp(p);for(size_t i=0;i<CAP;i++,k=(k+1)&(CAP-1u)){if(!tab[k].p||tab[k].p==(void*)1){tab[k].p=p;tab[k].n=n;allocs++;requests+=req;usable+=n;live+=n;if(live>peak)peak=live;if(n>largest)largest=n;unlock();return;}}overflows++;unlock();}
static void del(void*p){if(!p||!atomic_load(&active))return;lock();size_t k=hashp(p);for(size_t i=0;i<CAP&&tab[k].p;i++,k=(k+1)&(CAP-1u)){if(tab[k].p==p){live-=tab[k].n;tab[k].p=(void*)1;tab[k].n=0;unlock();return;}}unknown_frees++;unlock();}
void *malloc(size_t n){void*p=__libc_malloc(n);put(p,n);return p;}
void *calloc(size_t n,size_t s){void*p=__libc_calloc(n,s);put(p,n*s);return p;}
void free(void*p){del(p);__libc_free(p);}
void *realloc(void*p,size_t n){if(atomic_load(&active)&&p){ // Remove before realloc, restore on nonzero failure.
 del(p);void*q=__libc_realloc(p,n);if(q)put(q,n);else if(n)put(p,0);return q;}void*q=__libc_realloc(p,n);put(q,n);return q;}
int posix_memalign(void**p,size_t a,size_t n){if(a<sizeof(void*)||a&(a-1u))return EINVAL;void*q=__libc_memalign(a,n);if(!q)return ENOMEM;*p=q;put(q,n);return 0;}
void* aligned_alloc(size_t a,size_t n){if(!a||a&(a-1u)||n%a){errno=EINVAL;return NULL;}void*q=__libc_memalign(a,n);put(q,n);return q;}
void* memalign(size_t a,size_t n){void*q=__libc_memalign(a,n);put(q,n);return q;}
void *mmap(void*a,size_t n,int prot,int flags,int fd,off_t off){void*p=(void*)syscall(SYS_mmap,a,n,prot,flags,fd,off);if(p!=MAP_FAILED&&atomic_load(&active)){lock();mmaps++;mapped+=(n+4095u)&~UINT64_C(4095);unlock();}return p;}
int munmap(void*a,size_t n){return (int)syscall(SYS_munmap,a,n);}
static int (*real_pthread_create)(pthread_t*,const pthread_attr_t*,void*(*)(void*),void*);
int pthread_create(pthread_t*t,const pthread_attr_t*a,void*(*f)(void*),void*p){if(!real_pthread_create)real_pthread_create=dlsym(RTLD_NEXT,"pthread_create");if(atomic_load(&active)){lock();threads++;unlock();}return real_pthread_create(t,a,f,p);}
static void begin(void){memset(tab,0,sizeof(tab));allocs=requests=usable=live=peak=largest=mmaps=mapped=threads=unknown_frees=overflows=0;atomic_store(&active,1);}
static void end(unsigned frame,uint64_t limit,int rc){atomic_store(&active,0);printf("%u\t%llu\t%d\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\n",frame,(unsigned long long)limit,rc,(unsigned long long)allocs,(unsigned long long)requests,(unsigned long long)usable,(unsigned long long)peak,(unsigned long long)live,(unsigned long long)largest,(unsigned long long)mmaps,(unsigned long long)mapped,(unsigned long long)threads,(unsigned long long)unknown_frees,(unsigned long long)overflows);}
int main(int argc,char**argv){if(argc!=4)return 2;unsigned frame=strtoul(argv[2],0,10);uint64_t limit=strtoull(argv[3],0,10);FILE*f=fopen(argv[1],"rb");if(!f||fseek(f,0,SEEK_END))return 2;long n=ftell(f);if(n!=161309192||fseek(f,0,SEEK_SET))return 2;uint8_t* src=malloc(n);if(!src||fread(src,1,n,f)!=(size_t)n||fclose(f))return 2;const size_t count=(size_t)6188*4120;uint16_t*out=malloc((count+1)*2);if(!out)return 2;for(size_t i=0;i<=count;i++)out[i]=0xcafe;lamaraw_context ctx=lamaraw_context_create(1,limit,0,0,0,LAMARAW_FLAG_SAFE_MODE);if(!ctx)return 3;real_pthread_create=dlsym(RTLD_NEXT,"pthread_create");
 begin();int rc=lamaraw_decode_cr3_memory_frame_u16_v1(ctx,src,n,frame,out,count+1);end(frame,limit,rc);if(lamaraw_check_trap()||out[count]!=0xcafe||overflows)return 4;if(rc==LAMARAW_ERR_LIMIT){for(size_t i=0;i<=count;i++)if(out[i]!=0xcafe)return 5;}else if(rc==0){uint64_t h=UINT64_C(14695981039346656037);for(size_t i=0;i<count;i++){h=(h^(out[i]&255u))*UINT64_C(1099511628211);h=(h^(out[i]>>8))*UINT64_C(1099511628211);}fprintf(stderr,"FNV=%016llx\n",(unsigned long long)h);}else return 6;lamaraw_context_destroy(ctx);free(out);free(src);return 0;}
