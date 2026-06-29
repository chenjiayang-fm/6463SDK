/*
altobeam.inc 

The C++11 Memory Model and GCC
https://gcc.gnu.org/wiki/Atomic/GCCMM
 
Download sample libatomic
https://gcc.gnu.org/wiki/Atomic/GCCMM?action=AttachFile&do=view&target=libatomic.c
*/
//#include <atomic>
//#include <limits>
//#include <new>

extern "C" {

#include <string.h>
#include <stdint.h>
#include <stddef.h>
#include <os_cpu.h>

/* These defines should be defined based on configuration of what the target
   supports.  Changing these #defines is all that is required to use this
   file.  If your target supports unsigned int type of the appropriate
   number of bytes, simply define it as 1.  Note that for I16 you may 
   also have to change the type from __int128_t to int128_t if approriate.  

   Also note that you can expect to see warning from compiler similar to :
warning: conflicting types for built-in function '__atomic_compare_exchange_1'
   This is expected behaviour.  */

#ifndef  __LIBATOMIC_SUPPORTS_I1
#define __LIBATOMIC_SUPPORTS_I1		0
#endif

#ifndef  __LIBATOMIC_SUPPORTS_I2
#define __LIBATOMIC_SUPPORTS_I2		0
#endif

#ifndef  __LIBATOMIC_SUPPORTS_I4
#define __LIBATOMIC_SUPPORTS_I4		0
#endif

#ifndef  __LIBATOMIC_SUPPORTS_I8
#define __LIBATOMIC_SUPPORTS_I8		0
#endif

#ifndef  __LIBATOMIC_SUPPORTS_I16
#define __LIBATOMIC_SUPPORTS_I16	0
#endif

/* Define types for all supported sizes.  */

typedef unsigned char	I1;

typedef unsigned short	I2;
	
typedef unsigned int	I4;

typedef unsigned long long	I8;

#if __LIBATOMIC_SUPPORTS_I16	
typedef __int128_t	I16;
#endif

/* For testing the locked implementation, define this to make all routines use
   locks and run the testsuites.  */

#if __LIBATOMIC_ALWAYS_LOCKED
#define __atomic_always_lock_free(S,P)	false
#endif

/* This defines the number of unqiue locks which are available for mapping
   an address to.  */
#define __LIBATOMIC_N_LOCKS	(1 << 4)

/* Return a pointer to a boolean test_and_set flag for ADDR.  */
static unsigned int pws_0;

/* If the specified memory MODEL can act as a release fence, issue the
   appropriate barrier.  Specify it such that it is a compile time constant.  */

static inline void
maybe_release_fence (int model)
{

}

/* If the specified memory MODEL can act as an acquire fence, issue the
   appropriate barrier.  Specify it such that it is a compile time constant.  */

static inline void
maybe_acquire_fence (int model)
{

}

/* Acquire the spin lock for ADDR, and issue any barrier which might be
   required.  */

static inline void
get_lock (const volatile void  *addr, int model)
{
  GIE_SAVE((long unsigned int*)&pws_0);
 // bool *lock_ptr = __libatomic_flag_for_address (addr);

 // maybe_release_fence (model);
 // while (__atomic_test_and_set (lock_ptr, __ATOMIC_ACQUIRE) == 1)
 //   ;
}

/* Release the spin lock for ADDR, and issue any barrier which might be
   required.  */

static inline void
free_lock (const volatile void  *addr, int model)
{
  //bool *lock_ptr = __libatomic_flag_for_address (addr);

  //__atomic_clear (lock_ptr, __ATOMIC_RELEASE);
  //maybe_acquire_fence (model);
  GIE_RESTORE(pws_0);
}

/* Implement a generic atomic load for an object of SIZE, copying the value
   from MEM into RET using MODEL.  */

void 
__atomic_load (unsigned int size, const volatile void *mem, void *ret, int model)
{

  /* If control gets here, a lock is needed.  */
  get_lock (mem, model);
  memcpy (ret, (void *)mem, size);
  free_lock (mem, model);
}

/* Perform an atomic store for an object of SIZE.  Store VAL into MEM using 
   MODEL.  */

void 
__atomic_store (unsigned int size, volatile void* mem, void* val, int model) 
{

  /* If control gets here, a lock is needed.  */
  get_lock (mem, model);
  memcpy ((void *)mem, val, size);
  free_lock (mem, model);
}

/* Perform an atomic exchange for an object of SIZE.  Store VAL into MEM using 
   MODEL, and return the previous value of MEM in RET.  */

void 
__atomic_exchange(unsigned int size, volatile void* mem, void* val, void* ret, int model) //(size_t size, void *mem, void *val, void *ret, int model)
{

  /* If control gets here, a lock is needed.  */
  get_lock (mem, model);
  memcpy (ret, (void *)mem, size);
  memcpy ((void *)mem, val, size);
  free_lock (mem, model);
}

/* Perform an atomic compare_exchange for an object of SIZE.  If MEM contains
   the value in EXPECT, copy DESIRED into MEM utilizing memory model SUCESS and
   return true.  Otherwise copy the contents of MEM into EXPECT using memory
   model FAILURE and return false.  */

bool __atomic_compare_exchange (unsigned int size, volatile void *mem, void *expect, void *desired, int success, int failure)
{

  /* If control gets here, a lock is needed.  */
  get_lock (mem, success);
  if (memcmp ((void *)mem, expect, size) == 0)
    {
      memcpy ((void *)mem, desired, size);
      free_lock (mem, success);
      return true;
    }
  memcpy ((void *)expect,(void *) mem, size);
  free_lock (mem, failure);
  return false;
}

/* Issue a SIZE specific __atomic_load_N function.  */
#define ATOMIC_LOAD(SIZE) I ## SIZE			\
__atomic_load_ ## SIZE   (const volatile void *mem, int model)	\
{							\
  I ## SIZE ret;					\
  get_lock (mem, model);				\
  ret = *(I ## SIZE *)mem;						\
  free_lock (mem, model);				\
  return ret;						\
}

/* Issue a SIZE specific __atomic_store_N function.  */
#define ATOMIC_STORE(SIZE) void						\
__atomic_store_ ## SIZE ( volatile void *mem, I ## SIZE val, int model)	\
{									\
    {									\
      get_lock (mem, model);						\
      *(I ## SIZE *)mem = val;							\
      free_lock (mem, model);						\
    }									\
}

/* Issue a SIZE specific __atomic_exchange_N function.  */
#define ATOMIC_EXCHANGE(SIZE) I ## SIZE					\
__atomic_exchange_ ## SIZE   ( volatile void  *mem, I ## SIZE val, int model)	\
{									\
  I ## SIZE ret;							\
  get_lock (mem, model);						\
  ret = *(I ## SIZE *)mem;								\
  *(I ## SIZE *)mem = val;								\
  free_lock (mem, model);						\
  return ret;								\
}

/* Issue a SIZE specific __atomic_compare_exchange_N function.
   Note the compiler complains when compiling these since these functions
   do not have the boolean weak parameter, so the params dont match the
   builtin exactly.  */

#define ATOMIC_COMPARE_EXCHANGE(SIZE) bool			\
__atomic_compare_exchange_ ## SIZE   (volatile void *mem, void *expect, I ## SIZE desired, bool weak, int success, int failure)				\
{								\
  bool ret;							\
  get_lock (mem, success);					\
  if (*(I ## SIZE *)mem == *(I ## SIZE *)expect)						\
    {								\
      *(I ## SIZE *)mem = desired;						\
      free_lock (mem, success);					\
      return true;						\
    }								\
  *(I ## SIZE *)expect = *(I ## SIZE *)mem;						\
  free_lock (mem, failure);					\
  return false;							\
}

#define ATOMIC_FETCH(SIZE,OP,SYM) I ## SIZE				\
__atomic_fetch_## OP ## SIZE ( volatile void *mem, I ## SIZE val, int model) \
{									\
  I ## SIZE ret;							\
  get_lock (mem, model);						\
  ret = *(I ## SIZE *)mem;								\
  *(I ## SIZE *)mem SYM ## =  val;							\
  free_lock (mem, model);						\
  return ret;								\
}

#define ATOMIC_FETCH_NAND(SIZE) I ## SIZE				\
__atomic_fetch_nand_ ## SIZE (volatile void  *mem, I ## SIZE val, int model)	\
{									\
  I ## SIZE ret;							\
  get_lock (mem, model);						\
  ret = *(I ## SIZE *)mem;								\
  *(I ## SIZE *)mem =  ~(*(I ## SIZE *)mem & val);						\
  free_lock (mem, model);						\
  return ret;								\
}

#if 1	
ATOMIC_LOAD (1)
ATOMIC_STORE (1)
ATOMIC_EXCHANGE (1)
ATOMIC_COMPARE_EXCHANGE (1)
ATOMIC_FETCH (1, add_, +)
ATOMIC_FETCH (1, sub_, -)
ATOMIC_FETCH (1, and_, &)
ATOMIC_FETCH (1, or_, |)
ATOMIC_FETCH (1, xor_, ^)
ATOMIC_FETCH_NAND (1)
#endif

#if 1	
ATOMIC_LOAD (2)
ATOMIC_STORE (2)
ATOMIC_EXCHANGE (2)
ATOMIC_COMPARE_EXCHANGE (2)
ATOMIC_FETCH (2, add_, +)
ATOMIC_FETCH (2, sub_, -)
ATOMIC_FETCH (2, and_, &)
ATOMIC_FETCH (2, or_, |)
ATOMIC_FETCH (2, xor_, ^)
ATOMIC_FETCH_NAND (2)
#endif

#if 1	
ATOMIC_LOAD (4)
ATOMIC_STORE (4)
ATOMIC_EXCHANGE (4)
ATOMIC_COMPARE_EXCHANGE (4)
ATOMIC_FETCH (4, add_, +)
ATOMIC_FETCH (4, sub_, -)
ATOMIC_FETCH (4, and_, &)
ATOMIC_FETCH (4, or_, |)
ATOMIC_FETCH (4, xor_, ^)
ATOMIC_FETCH_NAND (4)
#endif

#if 0	
ATOMIC_LOAD (8)
ATOMIC_STORE (8)
ATOMIC_EXCHANGE (8)
ATOMIC_COMPARE_EXCHANGE (8)
ATOMIC_FETCH (8, add_, +)
ATOMIC_FETCH (8, sub_, -)
ATOMIC_FETCH (8, and_, &)
ATOMIC_FETCH (8, or_, |)
ATOMIC_FETCH (8, xor_, ^)
ATOMIC_FETCH_NAND (8)
#endif 
}//extern 'C'
