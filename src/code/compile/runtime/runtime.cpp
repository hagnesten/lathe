#include "code/compile/runtime/runtime.h"
#include "code/compile/units/units.h"

constinit const char* const code::runtime_linux = R"(
namespace __cxxabiv1 {
struct search;
struct described {
	virtual ~described ( );
	virtual void walk ( search& all, const char* at, bool open, const char* holder, bool holder_open ) const;
	const char* text;
};
struct search {
	const described* source;
	const described* target;
	const char* object;
	const char* holder;
	const char* found;
	bool holder_open;
	bool holders;
	bool found_open;
	bool founds;
	bool shown;
};
struct __fundamental_type_info : described { ~__fundamental_type_info ( ); };
struct __array_type_info : described { ~__array_type_info ( ); };
struct __function_type_info : described { ~__function_type_info ( ); };
struct __enum_type_info : described { ~__enum_type_info ( ); };
struct __pbase_type_info : described { ~__pbase_type_info ( ); unsigned flags; const described* inner; };
struct __pointer_type_info : __pbase_type_info { ~__pointer_type_info ( ); };
struct __pointer_to_member_type_info : __pbase_type_info { ~__pointer_to_member_type_info ( ); const described* owner; };
struct __class_type_info : described {
	~__class_type_info ( );
	void walk ( search& all, const char* at, bool open, const char* holder, bool holder_open ) const override;
	virtual void walk_bases ( search& all, const char* at, bool open, const char* holder, bool holder_open ) const;
};
struct __si_class_type_info : __class_type_info {
	~__si_class_type_info ( );
	void walk_bases ( search& all, const char* at, bool open, const char* holder, bool holder_open ) const override;
	const described* base;
};
struct base_entry { const described* info; long marks; };
struct __vmi_class_type_info : __class_type_info {
	~__vmi_class_type_info ( );
	void walk_bases ( search& all, const char* at, bool open, const char* holder, bool holder_open ) const override;
	unsigned flags;
	unsigned count;
	base_entry bases [ 1 ];
};
described::~described ( ) { }
__fundamental_type_info::~__fundamental_type_info ( ) { }
__array_type_info::~__array_type_info ( ) { }
__function_type_info::~__function_type_info ( ) { }
__enum_type_info::~__enum_type_info ( ) { }
__pbase_type_info::~__pbase_type_info ( ) { }
__pointer_type_info::~__pointer_type_info ( ) { }
__pointer_to_member_type_info::~__pointer_to_member_type_info ( ) { }
__class_type_info::~__class_type_info ( ) { }
__si_class_type_info::~__si_class_type_info ( ) { }
__vmi_class_type_info::~__vmi_class_type_info ( ) { }
static bool same ( const described* a, const described* b ) {
	const char* x = a->text;
	const char* y = b->text;
	if ( x == y )
		return true;
	if ( *x == '*' )
		return false;
	while ( *x && *x == *y ) {
		x++;
		y++;
	}
	return *x == *y;
}
void described::walk ( search&, const char*, bool, const char*, bool ) const { }
void __class_type_info::walk ( search& all, const char* at, bool open, const char* holder, bool holder_open ) const {
	if ( same ( this, all.target ) ) {
		all.founds = all.founds || ( all.found && all.found != at );
		all.found_open = open || ( all.found == at && all.found_open );
		all.found = at;
		holder = at;
		holder_open = true;
	}
	if ( at == all.object && same ( this, all.source ) ) {
		all.shown = all.shown || open;
		if ( holder ) {
			all.holders = all.holders || ( all.holder && all.holder != holder );
			all.holder_open = holder_open || ( all.holder == holder && all.holder_open );
			all.holder = holder;
		}
		return;
	}
	walk_bases ( all, at, open, holder, holder_open );
}
void __class_type_info::walk_bases ( search&, const char*, bool, const char*, bool ) const { }
void __si_class_type_info::walk_bases ( search& all, const char* at, bool open, const char* holder, bool holder_open ) const {
	base->walk ( all, at, open, holder, holder_open );
}
void __vmi_class_type_info::walk_bases ( search& all, const char* at, bool open, const char* holder, bool holder_open ) const {
	for ( unsigned i = 0; i < count; i++ ) {
		long offset = bases [ i ].marks >> 8;
		bool shown = ( bases [ i ].marks & 2 ) != 0;
		if ( bases [ i ].marks & 1 )
			offset = *reinterpret_cast < const long* > ( *reinterpret_cast < const char* const* > ( at ) + offset );
		bases [ i ].info->walk ( all, at + offset, open && shown, holder, holder_open && shown );
	}
}
extern "C" void* __dynamic_cast ( const void* object, const described* source, const described* target, long ) {
	const long* table = *static_cast < const long* const* > ( object );
	const char* whole = static_cast < const char* > ( object ) + table [ -2 ];
	search all = { source, target, static_cast < const char* > ( object ) };
	reinterpret_cast < const described* > ( table [ -1 ] )->walk ( all, whole, true, nullptr, false );
	if ( all.holder && !all.holders && all.holder_open )
		return const_cast < char* > ( all.holder );
	return all.shown && !all.founds && all.found_open ? const_cast < char* > ( all.found ) : nullptr;
}
extern "C" void __cxa_pure_virtual ( ) { __builtin_trap ( ); }
extern "C" int __cxa_guard_acquire ( unsigned char* guard ) {
	while ( !__atomic_load_n ( guard, 2 ) ) {
		if ( !__atomic_exchange_n ( guard + 1, 1, 2 ) ) {
			if ( !__atomic_load_n ( guard, 2 ) )
				return 1;
			__atomic_store_n ( guard + 1, 0, 3 );
		}
#ifdef __aarch64__
		register long number __asm__ ( "x8" ) = 124;
		register long result __asm__ ( "x0" ) = 0;
		__asm__ volatile ( "svc #0" : "+r" ( result ) : "r" ( number ) : "memory", "cc" );
#else
		long result;
		__asm__ volatile ( "syscall" : "=a" ( result ) : "a" ( 24l ) : "rcx", "r11", "memory" );
#endif
	}
	return 0;
}
extern "C" void __cxa_guard_release ( unsigned char* guard ) {
	__atomic_store_n ( guard, 1, 3 );
	__atomic_store_n ( guard + 1, 0, 3 );
}
extern "C" void __cxa_guard_abort ( unsigned char* guard ) { __atomic_store_n ( guard + 1, 0, 3 ); }
}
)";

bool code::runtime_make ( link_options& options, coff_object& out, problems& report ) {

	unit_settings settings;

	if ( options.system != os::system_kind::LINUX )
		return true;

	settings.system = options.system;
	settings.processor = options.processor;
	options.runtime = &out;

	return units_compile_text ( "<runtime>", runtime_linux, stock::length ( runtime_linux ), settings, out, report );

}