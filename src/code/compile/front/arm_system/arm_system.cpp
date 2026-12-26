#include "code/compile/front/arm_system/arm_system.h"

const char code::arm_system_text [ ] = R"(
extern "C" {
#define __lathe_own static __inline
#define __lathe_order( __end, __size, __type ) \
	__lathe_own __type _InterlockedExchange##__size##__end ( __type volatile* __a, __type __v ) { return _InterlockedExchange##__size ( __a, __v ); } \
	__lathe_own __type _InterlockedExchangeAdd##__size##__end ( __type volatile* __a, __type __v ) { return _InterlockedExchangeAdd##__size ( __a, __v ); } \
	__lathe_own __type _InterlockedAnd##__size##__end ( __type volatile* __a, __type __v ) { return _InterlockedAnd##__size ( __a, __v ); } \
	__lathe_own __type _InterlockedOr##__size##__end ( __type volatile* __a, __type __v ) { return _InterlockedOr##__size ( __a, __v ); } \
	__lathe_own __type _InterlockedXor##__size##__end ( __type volatile* __a, __type __v ) { return _InterlockedXor##__size ( __a, __v ); } \
	__lathe_own __type _InterlockedCompareExchange##__size##__end ( __type volatile* __a, __type __v, __type __w ) { return _InterlockedCompareExchange##__size ( __a, __v, __w ); }
#define __lathe_step( __end, __size, __type ) \
	__lathe_own __type _InterlockedIncrement##__size##__end ( __type volatile* __a ) { return _InterlockedIncrement##__size ( __a ); } \
	__lathe_own __type _InterlockedDecrement##__size##__end ( __type volatile* __a ) { return _InterlockedDecrement##__size ( __a ); }
#define __lathe_sum( __end ) \
	__lathe_own long _InterlockedAdd##__end ( long volatile* __a, long __v ) { return _InterlockedExchangeAdd ( __a, __v ) + __v; } \
	__lathe_own long long _InterlockedAdd64##__end ( long long volatile* __a, long long __v ) { return _InterlockedExchangeAdd64 ( __a, __v ) + __v; }
#define __lathe_ordered( __end ) \
	__lathe_order ( __end, 8, char ) \
	__lathe_order ( __end, 16, short ) \
	__lathe_order ( __end, , long ) \
	__lathe_order ( __end, 64, long long ) \
	__lathe_step ( __end, 16, short ) \
	__lathe_step ( __end, , long ) \
	__lathe_step ( __end, 64, long long ) \
	__lathe_sum ( __end ) \
	__lathe_own void* _InterlockedExchangePointer##__end ( void* volatile* __a, void* __v ) { return _InterlockedExchangePointer ( __a, __v ); } \
	__lathe_own void* _InterlockedCompareExchangePointer##__end ( void* volatile* __a, void* __v, void* __w ) { return _InterlockedCompareExchangePointer ( __a, __v, __w ); } \
	__lathe_own unsigned char _InterlockedCompareExchange128##__end ( long long volatile* __a, long long __high, long long __low, long long* __w ) { return _InterlockedCompareExchange128 ( __a, __high, __low, __w ); } \
	__lathe_own unsigned char _interlockedbittestandset##__end ( long volatile* __a, long __v ) { return _interlockedbittestandset ( ( long* ) __a, __v ); } \
	__lathe_own unsigned char _interlockedbittestandreset##__end ( long volatile* __a, long __v ) { return _interlockedbittestandreset ( ( long* ) __a, __v ); } \
	__lathe_own unsigned char _interlockedbittestandset64##__end ( long long volatile* __a, long long __v ) { return _interlockedbittestandset64 ( ( long long* ) __a, __v ); } \
	__lathe_own unsigned char _interlockedbittestandreset64##__end ( long long volatile* __a, long long __v ) { return _interlockedbittestandreset64 ( ( long long* ) __a, __v ); }
__lathe_ordered ( _acq )
__lathe_ordered ( _rel )
__lathe_ordered ( _nf )
__lathe_sum ( )
#undef __lathe_ordered
#undef __lathe_sum
#undef __lathe_step
#undef __lathe_order
#define __lathe_size( __size, __type, __name ) \
	__lathe_own unsigned __type __ldar##__size ( unsigned __type volatile* __a ) { return __atomic_load_n ( __a, 2 ); } \
	__lathe_own unsigned __type __ldapr##__size ( unsigned __type volatile* __a ) { return __atomic_load_n ( __a, 2 ); } \
	__lathe_own void __stlr##__size ( unsigned __type volatile* __a, unsigned __type __v ) { __atomic_store_n ( __a, __v, 3 ); } \
	__lathe_own unsigned __type __readx18##__name ( unsigned long __n ) { unsigned long long __at; __asm__ ( "mov %0, x18" : "=r" ( __at ) ); return *( unsigned __type volatile* ) ( __at + __n ); } \
	__lathe_own void __writex18##__name ( unsigned long __n, unsigned __type __v ) { unsigned long long __at; __asm__ ( "mov %0, x18" : "=r" ( __at ) ); *( unsigned __type volatile* ) ( __at + __n ) = __v; }
__lathe_size ( 8, char, byte )
__lathe_size ( 16, short, word )
__lathe_size ( 32, int,  )
__lathe_size ( 64, long long, qword )
#undef __lathe_size
__lathe_own unsigned long __readx18dword ( unsigned long __n ) { return __readx18 ( __n ); }
__lathe_own void __writex18dword ( unsigned long __n, unsigned long __v ) { __writex18 ( __n, __v ); }
#define __lathe_hint( __name, __text ) __lathe_own void __name ( void ) { __asm__ volatile ( __text ); }
__lathe_hint ( __nop, "nop" )
__lathe_hint ( __yield, "yield" )
__lathe_hint ( __wfe, "wfe" )
__lathe_hint ( __wfi, "wfi" )
__lathe_hint ( __sev, "sev" )
__lathe_hint ( __sevl, "sevl" )
#undef __lathe_hint
#define __lathe_fence( __name, __text ) __lathe_own void __name ( unsigned int __n ) { __asm__ volatile ( __text : : : "memory" ); }
__lathe_fence ( __dmb, "dmb sy" )
__lathe_fence ( __dsb, "dsb sy" )
__lathe_fence ( __isb, "isb" )
#undef __lathe_fence
__lathe_own void __prefetch ( const void* __a ) { __asm__ volatile ( "prfm pldl1keep, [%0]" : : "r" ( __a ) ); }
__lathe_own unsigned long long __getReg ( int __n ) {
	unsigned long long __v = 0;
	if ( __n == 18 ) __asm__ volatile ( "mov %0, x18" : "=r" ( __v ) );
	else if ( __n == 29 ) __asm__ volatile ( "mov %0, x29" : "=r" ( __v ) );
	else if ( __n == 30 ) __asm__ volatile ( "mov %0, x30" : "=r" ( __v ) );
	else if ( __n == 31 ) __asm__ volatile ( "mov %0, sp" : "=r" ( __v ) );
	else __builtin_trap ( );
	return __v;
}
__lathe_own long long _ReadStatusReg ( int __n ) {
	long long __v = 0;
	if ( __n == 0x5F02 ) __asm__ volatile ( "mrs %0, cntvct_el0" : "=r" ( __v ) );
	else if ( __n == 0x5F00 ) __asm__ volatile ( "mrs %0, cntfrq_el0" : "=r" ( __v ) );
	else if ( __n == 0x5A20 ) __asm__ volatile ( "mrs %0, fpcr" : "=r" ( __v ) );
	else if ( __n == 0x5A21 ) __asm__ volatile ( "mrs %0, fpsr" : "=r" ( __v ) );
	else if ( __n == 0x5E82 ) __asm__ volatile ( "mrs %0, tpidr_el0" : "=r" ( __v ) );
	else if ( __n == 0x5E83 ) __asm__ volatile ( "mrs %0, tpidrro_el0" : "=r" ( __v ) );
	else __builtin_trap ( );
	return __v;
}
__lathe_own void _WriteStatusReg ( int __n, long long __v ) {
	if ( __n == 0x5A20 ) __asm__ volatile ( "msr fpcr, %0" : : "r" ( __v ) );
	else if ( __n == 0x5A21 ) __asm__ volatile ( "msr fpsr, %0" : : "r" ( __v ) );
	else if ( __n == 0x5E82 ) __asm__ volatile ( "msr tpidr_el0, %0" : : "r" ( __v ) );
	else __builtin_trap ( );
}
__lathe_own unsigned int _CountLeadingZeros ( unsigned long __v ) { return __v ? __builtin_clz ( __v ) : 32; }
__lathe_own unsigned int _CountLeadingZeros64 ( unsigned long long __v ) { return __v ? __builtin_clzll ( __v ) : 64; }
__lathe_own unsigned int _CountLeadingOnes ( unsigned long __v ) { return _CountLeadingZeros ( ~__v ); }
__lathe_own unsigned int _CountLeadingOnes64 ( unsigned long long __v ) { return _CountLeadingZeros64 ( ~__v ); }
__lathe_own unsigned int _CountLeadingSigns ( long __v ) { return _CountLeadingZeros ( __v ^ __v >> 31 ) - 1; }
__lathe_own unsigned int _CountLeadingSigns64 ( long long __v ) { return _CountLeadingZeros64 ( __v ^ __v >> 63 ) - 1; }
__lathe_own unsigned int _CountOneBits ( unsigned long __v ) { return __builtin_popcount ( __v ); }
__lathe_own unsigned int _CountOneBits64 ( unsigned long long __v ) { return __builtin_popcountll ( __v ); }
__lathe_own unsigned int _CountTrailingZeros ( unsigned long __v ) { return __v ? __builtin_ctz ( __v ) : 32; }
__lathe_own unsigned int _CountTrailingZeros64 ( unsigned long long __v ) { return __v ? __builtin_ctzll ( __v ) : 64; }
__lathe_own double _CopyDoubleFromInt64 ( long long __v ) { union { long long __a; double __b; } __at; __at.__a = __v; return __at.__b; }
__lathe_own long long _CopyInt64FromDouble ( double __v ) { union { long long __a; double __b; } __at; __at.__b = __v; return __at.__a; }
__lathe_own float _CopyFloatFromInt32 ( int __v ) { union { int __a; float __b; } __at; __at.__a = __v; return __at.__b; }
__lathe_own int _CopyInt32FromFloat ( float __v ) { union { int __a; float __b; } __at; __at.__b = __v; return __at.__a; }
#undef __lathe_own
}
)";