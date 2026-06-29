#ifndef OS_CPU_H
#define OS_CPU_H

#include "core_v5.h"
#include "ae350.h"
#include "interrupt.h"


/*
 * *********************************************************************************************************
 * *                                              DATA TYPES
 * *                                         (Compiler Specific)
 * *********************************************************************************************************
 * */
typedef unsigned char   BOOLEAN;
typedef unsigned char   INT8U;                  /* Unsigned  8 bit quantity                           */
typedef signed   char   INT8S;                  /* Signed    8 bit quantity                           */
typedef unsigned short  INT16U;                 /* Unsigned 16 bit quantity                           */
typedef signed   short  INT16S;                 /* Signed   16 bit quantity                           */
typedef unsigned int    INT32U;                 /* Unsigned 32 bit quantity                           */
typedef signed   int    INT32S;                 /* Signed   32 bit quantity                           */
typedef float           FP32;                   /* Single precision floating point                    */
typedef double          FP64;                   /* Double precision floating point                    */

typedef unsigned long   OS_STK;                 /* Each stack entry is 32-bit wide                    */
typedef unsigned long   OS_CPU_SR;              /* Define size of CPU status register (PSR = 32 bits) */

void OS_CPU_IRQ_ISR(void);			/* See OS_CPU_A.S */
void OS_CPU_IRQ_ISR_Handler(void);		/* See BSP code */


//#define  GET_SP_REG(stack)     {__asm__ __volatile__ ("\tori\t%0, $sp, #0\n" : "=r" (stack));}

/* Helper Macros */
#define ALWAYS_INLINE				inline __attribute__((always_inline))


/**
  \brief   Get SP
  \details Returns the content of the SP Register.
  \return               SP Register value
 */
static ALWAYS_INLINE unsigned long __get_SP(void)
{
    unsigned long result;

    __asm__ volatile("mv %0, sp" : "=r"(result));
    return (result);
}

/**
  \brief   Set SP
  \details Writes the given value to the SP Register.
  \param [in]    sp  SP Register value to set
 */
static ALWAYS_INLINE void __set_SP(unsigned long sp)
{
    __asm__ volatile("mv sp, %0" : : "r"(sp) : "sp");
    //__asm__ volatile("mv sp, %0" : : "r"(sp) );not warning
}

static  void inline  GIE_ENABLE(void)
{
    __asm volatile("csrs mstatus, 8");
}

static void inline  GIE_DISABLE(void)
{
    __asm volatile("csrc mstatus, 8");
}
/* Critical section APIs */
static ALWAYS_INLINE void GIE_SAVE(unsigned long* var)
{
    /* Disable global interrupt for core */
    *var= clear_csr(NDS_MSTATUS, MSTATUS_MIE)& MSTATUS_MIE;
}
/* Critical section APIs */
static ALWAYS_INLINE unsigned long GET_GIE_SAVE()
{
    /* Disable global interrupt for core */
    return clear_csr(NDS_MSTATUS, MSTATUS_MIE) & MSTATUS_MIE;
}


static ALWAYS_INLINE unsigned long __get_IPC(void)
{
    unsigned long result;

    __asm__ volatile("mv %0, ra" : "=r"(result));
    return (result);
}
static ALWAYS_INLINE void GIE_RESTORE(unsigned long var)
{
    set_csr(NDS_MSTATUS, var);
}
#define GET_PSW()  __nds__csrr(NDS_MSTATUS)

//#define  GET_SP_REG(stack)     {(stack)=__get_SP();}
#define  GET_SP_REG(stack)     {(stack)=(unsigned long*) __get_SP();}

#define HAL_INTERRUPT_ENABLE(vector)                    __nds__plic_enable_interrupt(vector)
#define HAL_INTERRUPT_DISABLE(vector)                   __nds__plic_disable_interrupt(vector)
#define HAL_INTERRUPT_THRESHOLD(threshold)              __nds__plic_set_threshold(threshold)
#define HAL_INTERRUPT_SET_LEVEL(vector, level)          __nds__plic_set_priority(vector, level)
/**
  \brief   Instruction Synchronization Barrier
  \details Instruction Synchronization Barrier flushes the pipeline in the processor,
           so that all instructions following the ISB are fetched from cache or memory,
           after the instruction has been completed.
 */
static ALWAYS_INLINE void __ISB(void)
{
	__asm__ volatile("fence");
}
#define __nds32__clz __builtin_clz
#define __nds32__isb __ISB
typedef void (*isr_t)(unsigned int vector);
#endif
