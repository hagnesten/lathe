#include "code/compile/front/exceptions/support/support.h"
#include "code/compile/front/exceptions/pads/pads.h"
#include "code/compile/front/system_layout/images/images.h"
#include "code/compile/front/system_rtti/system_rtti.h"
#include "code/compile/front/calls/calls.h"
#include "code/compile/front/lower/lower.h"
#include "code/compile/front/names/names.h"
#include "code/compile/front/scopes/scopes.h"

const char code::support_frames [ ] = R"(
namespace __lathe_thrown {

	typedef unsigned long long address;

	struct record { unsigned code; unsigned flags; record* next; void* at; unsigned count; address given [ 15 ]; };
	struct landing { address stack; address back; int choice; int spare; record* thrown; char* object; char* pointer; void* frame; };
	struct catching { address stack; record* thrown; void* before; void* before_context; void* frame; char* pointer; };
	struct dispatch { address at; address image; const unsigned* entry; address frame; address target; char* context; void* handler; const int* data; void* history; };

	extern "C" void RtlUnwindEx ( void* frame, void* target, void* record, void* result, void* context, void* history );

	__attribute__ ( ( naked ) ) inline void enter ( const char* pad, char* context, landing* at, address room ) {
		asm ( "movq %rsp, 8(%r8); leaq -8(%rsp), %rax; subq %r9, %rax; movq %rax, (%r8)\n"
			"movups 0x200(%rdx), %xmm6; movups 0x210(%rdx), %xmm7; movups 0x220(%rdx), %xmm8; movups 0x230(%rdx), %xmm9; movups 0x240(%rdx), %xmm10\n"
			"movups 0x250(%rdx), %xmm11; movups 0x260(%rdx), %xmm12; movups 0x270(%rdx), %xmm13; movups 0x280(%rdx), %xmm14; movups 0x290(%rdx), %xmm15\n"
			"movq 0x90(%rdx), %rbx; movq 0xa0(%rdx), %rbp; movq 0xa8(%rdx), %rsi; movq 0xb0(%rdx), %rdi\n"
			"movq 0xd8(%rdx), %r12; movq 0xe0(%rdx), %r13; movq 0xe8(%rdx), %r14; movq 0xf0(%rdx), %r15\n"
			"jmp *%rcx" );
	}

	__attribute__ ( ( naked ) ) inline void clean ( const char* pad, char* context, landing* at, address room, void ( *enters ) ( const char*, char*, landing*, address ) ) {
		asm ( "pushq %rbx; pushq %rbp; pushq %rsi; pushq %rdi; pushq %r12; pushq %r13; pushq %r14; pushq %r15; subq $168, %rsp\n"
			"movaps %xmm6, (%rsp); movaps %xmm7, 16(%rsp); movaps %xmm8, 32(%rsp); movaps %xmm9, 48(%rsp); movaps %xmm10, 64(%rsp)\n"
			"movaps %xmm11, 80(%rsp); movaps %xmm12, 96(%rsp); movaps %xmm13, 112(%rsp); movaps %xmm14, 128(%rsp); movaps %xmm15, 144(%rsp)\n"
			"call *272(%rsp)\n"
			"movaps (%rsp), %xmm6; movaps 16(%rsp), %xmm7; movaps 32(%rsp), %xmm8; movaps 48(%rsp), %xmm9; movaps 64(%rsp), %xmm10\n"
			"movaps 80(%rsp), %xmm11; movaps 96(%rsp), %xmm12; movaps 112(%rsp), %xmm13; movaps 128(%rsp), %xmm14; movaps 144(%rsp), %xmm15\n"
			"addq $168, %rsp; popq %r15; popq %r14; popq %r13; popq %r12; popq %rdi; popq %rsi; popq %rbp; popq %rbx; ret" );
	}

	__attribute__ ( ( naked ) ) inline void resume ( address back, address ) {
		asm ( "movq %rcx, %rsp; ret" );
	}

	struct guarding { address stack; address back; int choice; unsigned code; record* thrown; char* context; };

	inline void visit ( const char* pad, char* frame, guarding* at, address room ) {
		alignas ( 16 ) char context [ 1232 ];
		*( char** ) ( context + 0xa0 ) = frame;
		clean ( pad, context, ( landing* ) at, room, enter );
	}

	inline bool around ( const int* data, int index, int place ) {
		const int* one = data + 3;
		for ( int i = 0; i < data [ 2 ]; i++, one += 5 )
			if ( one [ 2 ] == index && place >= one [ 0 ] && place < one [ 1 ] ) return true;
		return false;
	}

	inline int guard ( record* thrown, char* frame, char* context, dispatch* from ) {
		const int* data = from->data;
		const int* one = data + 3;
		const char* start = ( const char* ) from->image + *from->entry;
		guarding& at = *( guarding* ) ( frame + data [ 0 ] );
		int place = ( int ) ( from->at - ( address ) start ) - ( from->at != ( address ) thrown->at );
		int target = thrown->flags & 0x20 ? ( int ) ( from->target - ( address ) start ) : -1;
		for ( int i = 0; i < data [ 2 ]; i++, one += 5 ) {
			if ( place < one [ 0 ] || place >= one [ 1 ] ) continue;
			if ( thrown->flags & 0x66 ) {
				if ( one [ 3 ] ) continue;
				if ( around ( data, one [ 2 ], target ) ) return 1;
				visit ( start + one [ 4 ], frame, &at, data [ 1 ] );
			} else if ( one [ 3 ] ) {
				at.thrown = thrown;
				at.context = context;
				at.code = thrown->code;
				visit ( start + one [ 3 ], frame, &at, data [ 1 ] );
				if ( at.choice < 0 ) return 0;
				if ( at.choice == 0 ) continue;
				alignas ( 16 ) char room [ 1232 ];
				RtlUnwindEx ( frame, ( void* ) ( start + one [ 4 ] ), thrown, nullptr, room, from->history );
			}
		}
		return 1;
	}

}
)";

const char code::support_arm_frames [ ] = R"(
namespace __lathe_thrown {

	typedef unsigned long long address;

	struct record { unsigned code; unsigned flags; record* next; void* at; unsigned count; address given [ 15 ]; };
	struct landing { address stack; address back; int choice; int spare; record* thrown; char* object; char* pointer; void* frame; };
	struct catching { address stack; record* thrown; void* before; void* before_context; void* frame; char* pointer; };
	struct dispatch { address at; address image; const unsigned* entry; address frame; address target; char* context; void* handler; const int* data; void* history; };

	extern "C" void RtlUnwindEx ( void* frame, void* target, void* record, void* result, void* context, void* history );

	__attribute__ ( ( naked ) ) inline void enter ( const char* pad, char* context, landing* at, address room ) {
		asm ( "str x30, [sp, #-16]!; mov x9, sp; str x9, [x2, #8]; sub x9, x9, x3; str x9, [x2]\n"
			"ldp x19, x20, [x1, #160]; ldp x21, x22, [x1, #176]; ldp x23, x24, [x1, #192]; ldp x25, x26, [x1, #208]; ldp x27, x28, [x1, #224]; ldr x29, [x1, #240]\n"
			"ldr d8, [x1, #400]; ldr d9, [x1, #416]; ldr d10, [x1, #432]; ldr d11, [x1, #448]; ldr d12, [x1, #464]; ldr d13, [x1, #480]; ldr d14, [x1, #496]; ldr d15, [x1, #512]\n"
			"br x0" );
	}

	__attribute__ ( ( naked ) ) inline void clean ( const char* pad, char* context, landing* at, address room, void ( *enters ) ( const char*, char*, landing*, address ) ) {
		asm ( "stp x29, x30, [sp, #-160]!\n"
			"stp x19, x20, [sp, #16]; stp x21, x22, [sp, #32]; stp x23, x24, [sp, #48]; stp x25, x26, [sp, #64]; stp x27, x28, [sp, #80]\n"
			"stp d8, d9, [sp, #96]; stp d10, d11, [sp, #112]; stp d12, d13, [sp, #128]; stp d14, d15, [sp, #144]\n"
			"blr x4\n"
			"ldp x19, x20, [sp, #16]; ldp x21, x22, [sp, #32]; ldp x23, x24, [sp, #48]; ldp x25, x26, [sp, #64]; ldp x27, x28, [sp, #80]\n"
			"ldp d8, d9, [sp, #96]; ldp d10, d11, [sp, #112]; ldp d12, d13, [sp, #128]; ldp d14, d15, [sp, #144]\n"
			"ldp x29, x30, [sp], #160; ret" );
	}

	__attribute__ ( ( naked ) ) inline void resume ( address back, address ) {
		asm ( "mov sp, x0; ldr x30, [sp], #16; ret" );
	}

	struct guarding { address stack; address back; int choice; unsigned code; record* thrown; char* context; };

	inline void visit ( const char* pad, char* frame, guarding* at, address room ) {
		alignas ( 16 ) char context [ 912 ];
		*( char** ) ( context + 240 ) = frame;
		clean ( pad, context, ( landing* ) at, room, enter );
	}

	inline bool around ( const int* data, int index, int place ) {
		const int* one = data + 4;
		for ( int i = 0; i < data [ 3 ]; i++, one += 5 )
			if ( one [ 2 ] == index && place >= one [ 0 ] && place < one [ 1 ] ) return true;
		return false;
	}

	inline int guard ( record* thrown, char* frame, char* context, dispatch* from ) {
		const int* data = from->data;
		const int* one = data + 4;
		const char* start = ( const char* ) from->image + *from->entry;
		guarding& at = *( guarding* ) ( frame + data [ 0 ] );
		int place = ( int ) ( from->at - ( address ) start ) - ( from->at != ( address ) thrown->at );
		int target = thrown->flags & 0x20 ? ( int ) ( from->target - ( address ) start ) : -1;
		for ( int i = 0; i < data [ 3 ]; i++, one += 5 ) {
			if ( place < one [ 0 ] || place >= one [ 1 ] ) continue;
			if ( thrown->flags & 0x66 ) {
				if ( one [ 3 ] ) continue;
				if ( around ( data, one [ 2 ], target ) ) return 1;
				visit ( start + one [ 4 ], frame - data [ 2 ], &at, data [ 1 ] );
			} else if ( one [ 3 ] ) {
				at.thrown = thrown;
				at.context = context;
				at.code = thrown->code;
				visit ( start + one [ 3 ], frame - data [ 2 ], &at, data [ 1 ] );
				if ( at.choice < 0 ) return 0;
				if ( at.choice == 0 ) continue;
				alignas ( 16 ) char room [ 1232 ];
				RtlUnwindEx ( frame, ( void* ) ( start + one [ 4 ] ), thrown, nullptr, room, from->history );
			}
		}
		return 1;
	}

}
)";

const char code::support_text [ ] = R"(
namespace __lathe_thrown {

	extern "C" void _CxxThrowException ( void* object, void* info );
	extern "C" void** __current_exception ( ) noexcept;
	extern "C" void** __current_exception_context ( ) noexcept;
	extern "C" int* __processing_throw ( ) noexcept;
	extern "C" void* _CreateFrameInfo ( void* frame, void* object ) noexcept;
	extern "C" void _FindAndUnlinkFrame ( void* frame ) noexcept;
	extern "C" int _IsExceptionObjectToBeDestroyed ( void* object ) noexcept;
	extern "C" void __DestructExceptionObject ( void* record, unsigned char quiet ) noexcept;
	extern "C" void __std_terminate ( ) noexcept;
	extern "C" void* __RTDynamicCast ( void* object, long table, void* from, void* to, int reference );
	extern "C" void* __RTtypeid ( void* object );

	inline bool is_ours ( const record* one ) { return one->code == 0xE06D7363u && one->count >= 4; }

	inline record* original ( record* one ) {
		if ( one->code == 0x80000029u && one->count >= 9 && one->given [ 8 ] == 0x19930520u ) return ( record* ) one->given [ 6 ];
		if ( is_ours ( one ) && one->given [ 2 ] == 0 ) return ( record* ) *__current_exception ( );
		return one;
	}

	inline bool same_name ( const char* a, const char* b ) {
		while ( *a && *a == *b ) { a++; b++; }
		return *a == *b;
	}

	inline char* adjust ( char* object, const int* by ) {
		char* moved = object + by [ 0 ];
		if ( by [ 1 ] >= 0 ) moved += by [ 1 ] + *( const int* ) ( *( char** ) ( object + by [ 1 ] ) + by [ 2 ] );
		return moved;
	}

	inline bool match ( const record* thrown, address image, const int* wanted, landing& out ) {
		const int* info = ( const int* ) thrown->given [ 2 ];
		const char* base = ( const char* ) thrown->given [ 3 ];
		out.object = ( char* ) thrown->given [ 1 ];
		if ( wanted [ 1 ] & 0x40 ) return true;
		if ( info [ 0 ] & 3 & ~wanted [ 1 ] ) return false;
		const int* kinds = ( const int* ) ( base + info [ 3 ] );
		const char* name = ( const char* ) image + wanted [ 0 ] + 16;

		if ( name [ 1 ] == 'P' && ( name [ 2 ] == '6' || ( name [ 2 ] == 'E' && name [ 3 ] <= 'D' ) ) && same_name ( base + ( ( const int* ) ( base + kinds [ 1 ] ) ) [ 1 ] + 16, ".$$T" ) ) {
			out.object = out.pointer = nullptr;
			return true;
		}
		for ( int i = 1; i <= kinds [ 0 ]; i++ ) {
			const int* kind = ( const int* ) ( base + kinds [ i ] );
			if ( !same_name ( base + kind [ 1 ] + 16, name ) ) continue;
			if ( ( kind [ 0 ] & 2 ) && !( wanted [ 1 ] & 8 ) ) return false;
			if ( !( kind [ 0 ] & 1 ) ) {
				out.object = adjust ( out.object, kind + 2 );
			} else if ( kind [ 2 ] != 0 || kind [ 3 ] >= 0 ) {
				char* pointer = *( char** ) out.object;
				out.pointer = pointer ? adjust ( pointer, kind + 2 ) : pointer;
				out.object = nullptr;
			}
			return true;
		}
		return false;
	}

	inline int handle ( record* thrown, char* frame, char*, dispatch* from ) {
		const int* data = from->data;
		const int* call = data + 3;
		const int* catches = call + data [ 2 ] * 4;
		landing& at = *( landing* ) ( frame + data [ 0 ] );
		int offset = ( int ) ( from->at - from->image - *from->entry );
		while ( call != catches && call [ 0 ] != offset ) call += 4;
		if ( call == catches ) return 1;
		const char* pad = ( const char* ) from->image + *from->entry + call [ 1 ];
		if ( thrown->flags & 0x20 ) {
			++*__processing_throw ( );
			return 1;
		}
		record* seen = original ( thrown );
		if ( thrown->flags & 0x66 ) {
			at.choice = 0;
			at.thrown = seen;
			++*__processing_throw ( );
			clean ( pad, from->context, &at, data [ 1 ], enter );
			--*__processing_throw ( );
			return 1;
		}
		if ( !is_ours ( thrown ) ) return 1;
		if ( !seen ) __std_terminate ( );
		const int* wanted = catches + call [ 2 ] * 3;
		for ( int i = 0; i < call [ 3 ]; i++, wanted += 3 ) {
			if ( wanted [ 1 ] & 0x100 ) {
				*__current_exception ( ) = seen;
				__std_terminate ( );
			}
			if ( !match ( seen, from->image, wanted, at ) ) continue;
			alignas ( 16 ) char context [ 1232 ];
			at.choice = wanted [ 2 ];
			at.thrown = seen;
			at.stack = ( address ) context - data [ 1 ];
			at.frame = context;
			record leaving = *seen;
			leaving.flags &= ~0x66u;
			RtlUnwindEx ( frame, ( void* ) pad, &leaving, nullptr, context, from->history );
		}
		return 1;
	}

	inline char* caught ( catching* here, landing* at ) noexcept {
		void*& current = *__current_exception ( );
		void*& context = *__current_exception_context ( );
		here->stack = at->stack;
		here->thrown = at->thrown;
		here->before = current;
		here->before_context = context;
		here->pointer = at->pointer;
		here->frame = at->frame;
		current = at->thrown;
		context = nullptr;
		_CreateFrameInfo ( here->frame, ( void* ) at->thrown->given [ 1 ] );
		--*__processing_throw ( );
		return at->object ? at->object : ( char* ) &here->pointer;
	}

	inline void caught_end ( catching* here, landing* at ) noexcept {
		void* object = ( void* ) here->thrown->given [ 1 ];
		_FindAndUnlinkFrame ( here->frame );
		*__current_exception ( ) = here->before;
		*__current_exception_context ( ) = here->before_context;
		if ( at && at->thrown && is_ours ( at->thrown ) && ( void* ) at->thrown->given [ 1 ] == object ) return;
		if ( _IsExceptionObjectToBeDestroyed ( object ) ) __DestructExceptionObject ( here->thrown, 1 );
	}

	[[noreturn]] inline void raise ( void* object, void* info ) {
		_CxxThrowException ( object, info );
		__builtin_unreachable ( );
	}

	[[noreturn]] inline void bad_cast ( void* object, void* unrelated ) {
		__RTDynamicCast ( object, 0, unrelated, unrelated, 1 );
		__builtin_unreachable ( );
	}

	[[noreturn]] inline void bad_typeid ( void* nothing, void* ) {
		__RTtypeid ( nothing );
		__builtin_unreachable ( );
	}

}
)";

constinit const code::support_outside code::support_outside_names [ SUPPORT_OUTSIDE_COUNT ] = {

	{ SUPPORT_CATCH, "__cxa_begin_catch", true },
	{ SUPPORT_CATCH_END, "__cxa_end_catch", false },
	{ SUPPORT_CATCH_HELD, "__cxa_get_exception_ptr", true },
	{ SUPPORT_RESUME, "_Unwind_Resume", true },
	{ SUPPORT_THROW, "__cxa_rethrow", false },
	{ SUPPORT_BAD_CAST, "__cxa_bad_cast", false },
	{ SUPPORT_BAD_TYPEID, "__cxa_bad_typeid", false },
	{ SUPPORT_END, "_ZSt9terminatev", false }

};

int32_t code::support_function ( translation& t, const char* name ) {

	int32_t space = t.symbols [ scopes_find_here ( t, ENTITIES_GLOBAL_SCOPE, names_intern ( t.names, SUPPORT_SPACE ) ) ].entity;

	return calls_symbol ( t, t.symbols [ scopes_find_here ( t, space, names_intern ( t.names, name ) ) ].entity );

}

int32_t code::support_call ( translation& t, const char* name, int32_t first, int32_t second ) {

	int32_t values [ 2 ] = { first, second };

	if ( t.module.system == os::system_kind::LINUX )
		return support_call_outside ( t, name );

	return lower_call ( t, ir_type::I64, -1, support_function ( t, name ), values, 2 );

}

int32_t code::support_call_outside ( translation& t, const char* name ) {

	const support_outside* found = support_outside_names;

	while ( !stock::equal ( found->name, name ) )
		found++;

	int32_t thrown = found->takes_thrown ? lower_load ( t, ir_type::I64, pads_slot ( t ) ) : -1;

	return lower_call ( t, ir_type::I64, -1, images_outside ( t, found->outside, ir_symbol_kind::FUNCTION ), &thrown, found->takes_thrown ? 1 : 0 );

}

int32_t code::support_held ( translation& t, int32_t symbol ) {

	stock::writer name;

	name.add ( t.module.symbols [ symbol ].name ).add ( ".held" );

	int32_t held = ir_symbol_find ( t.module, name.get ( ), name.size ( ) );

	if ( held >= 0 )
		return held;

	held = ir_symbol_add ( t.module, name.get ( ), name.size ( ), ir_symbol_kind::READ_ONLY );
	system_rtti_start ( t, held, 8, true );
	images_aim ( t, held, 0, symbol, 0 );

	return held;

}