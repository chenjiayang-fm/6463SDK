#ifndef __STDLIB_H__
#define __STDLIB_H__
#include "type.h"
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include "reloc_defs.h"

#ifndef NULL
#define NULL ((void*)0)
#endif //NULL
//extern NORELOC void *memcpy(void *dest, const void *src, unsigned n);
#ifdef ATBM_PRINT_FLAG
#define iot_printf(...) (printf("[atbm debug]"),printf(__VA_ARGS__))
#define DBG_Printf(...) (printf("[atbm debug]"),printf(__VA_ARGS__))
#define AT_Printf(...) 	(printf("[atbm debug]"),printf(__VA_ARGS__))
#else
#define iot_printf 	printf
#define DBG_Printf  printf
#define AT_Printf 	printf
#endif 
//extern void DBG_Printf(const char * fmt, ...);

//extern  void  RTL_ZeroMemory(void *pMem,int Size);
//extern  void  RTL_CopyMemory(void *pDst, void *pSrc, int Size);
extern void RTL_CopyMemory32(void *pDst, void *pSrc, int Size);

#define GFP_KERNEL 	0x0001
#define GFP_DMA		0x0002
#define GFP_SRAM	0x0004
#define GFP_ATOMIC	0x0008
enum MEM_TYPE{
	MEM_HEAP=0,
	MEM_SRAM=1,
	MEM_PSRAM=2,
	MEM_MAX
};

//extern void *pvPortMalloc( size_t xWantedSize );
extern void vPortFree( void *pv ) INDIRECT_CALL_FUNC;
extern void sys_heapfree( void *pv ) INDIRECT_CALL_FUNC;
//extern void * pvPortHeapMalloc(size_t xWantedSize, enum MEM_TYPE memtype  );
extern void vPortHeapFree( void *pv,enum MEM_TYPE memtype ) INDIRECT_CALL_FUNC;
extern int  vPortHeapBlockSize(void *pv ) INDIRECT_CALL_FUNC;
extern void *pvPortHeapMalloc_DEBUG(size_t xWantedSize, enum MEM_TYPE memtype ,unsigned long call_addr ) INDIRECT_CALL_FUNC;


#define DEBUG_MALLOC_LIST
#define DEBUG_MALLOC

#define os_malloc			malloc
#define os_free				free
#define os_memset 			memset
#define os_memzero(a,b,l) 	bzero((a),(l))
#define os_memcpy 			memcpy
#define os_memcpy32(a,b,l) 	RTL_CopyMemory32(a,b,(l+3)>>2)
#define os_strlen			strlen
#define os_zalloc zalloc
#define pvPortMalloc malloc
//#define os_free   free
#define os_memcmp  			memcmp
#define kmalloc(size)  		malloc(size)
#define kfree(addr)			free(addr)
#define kfree_check(addr)


void * malloc(size_t xWantedSize) INDIRECT_CALL_FUNC;
void free( void *pv ) INDIRECT_CALL_FUNC;
void *zalloc(size_t size) INDIRECT_CALL_FUNC; 
void *scalloc(size_t nmemb, size_t size) INDIRECT_CALL_FUNC;
void *realloc(void *pointer, size_t size) INDIRECT_CALL_FUNC;
void qsort(void *base, size_t nel, size_t width, int (*compar)(const void *, const void *));
extern int	atoi(const char *__nptr);
//void prvHeapInit( enum MEM_TYPE memtype ) INDIRECT_CALL_FUNC;
void sys_heapShow(enum MEM_TYPE memtype) INDIRECT_CALL_FUNC;
extern double strtod(const char* s, char** endptr);
u16_t htons(u16_t n);
u16_t ntohs(u16_t n);
u32_t htonl(u32_t n);
u32_t ntohl(u32_t n);
int is_zero_ether_addr(const u8 *addr);
void *malloc_with_caller_adder(size_t xWantedSize, unsigned long call_addr) INDIRECT_CALL_FUNC;

#endif /* __STDLIB_H__ */