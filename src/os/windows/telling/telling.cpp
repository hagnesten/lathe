#include "os/windows/telling/telling.h"
#include "os/windows/window/window.h"
#include "os/process/library/library.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/utf/utf.h"

#if defined ( _WIN32 )

constinit os::win32_telling_system os::telling_system;

constinit const os::win32_telling_simple_calls os::telling_simple_calls = { os::telling_query, os::telling_keep, os::telling_let, os::telling_options, os::telling_pattern, os::telling_property, os::telling_host };

constinit const os::win32_telling_fragment_calls os::telling_fragment_calls = { os::telling_query, os::telling_keep, os::telling_let, os::telling_walk, os::telling_name, os::telling_box, os::telling_inner, os::telling_focus, os::telling_root };

constinit const os::win32_telling_root_calls os::telling_root_calls = { os::telling_query, os::telling_keep, os::telling_let, os::telling_at_point, os::telling_focused };

constinit const os::win32_telling_press_calls os::telling_press_calls = { os::telling_query, os::telling_keep, os::telling_let, os::telling_press };

constinit const os::win32_telling_toggle_calls os::telling_toggle_calls = { os::telling_query, os::telling_keep, os::telling_let, os::telling_press, os::telling_state };

constinit const os::win32_telling_range_calls os::telling_range_calls = { os::telling_query, os::telling_keep, os::telling_let, os::telling_range_set, os::telling_range_value, os::telling_range_fixed, os::telling_range_most, os::telling_range_least, os::telling_range_step, os::telling_range_step };

constinit const os::win32_telling_value_calls os::telling_value_calls = { os::telling_query, os::telling_keep, os::telling_let, os::telling_value_set, os::telling_value, os::telling_value_fixed };

constinit const os::win32_guid os::telling_any_id = { 0x00000000u, 0x0000, 0x0000, { 0xC0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 } };

constinit const os::win32_guid os::telling_face_ids [ WIN32_TELLING_FACES ] = {

	{ 0xD6DD68D1u, 0x86FD, 0x4332, { 0x86, 0x66, 0x9A, 0xBE, 0xDE, 0xA2, 0xD2, 0x4C } },
	{ 0xF7063DA8u, 0x8359, 0x439C, { 0x92, 0x97, 0xBB, 0xC5, 0x29, 0x9A, 0x7D, 0x87 } },
	{ 0x620CE2A5u, 0xAB8F, 0x40A9, { 0x86, 0xCB, 0xDE, 0x3C, 0x75, 0x59, 0x9B, 0x58 } },
	{ 0x54FCB24Bu, 0xE18E, 0x47A2, { 0xB4, 0xD3, 0xEC, 0xCB, 0xE7, 0x75, 0x99, 0xA2 } },
	{ 0x56D00BD0u, 0xC4F4, 0x433C, { 0xA8, 0x36, 0x1A, 0x52, 0xA5, 0x7E, 0x08, 0x92 } },
	{ 0x36DC7AEFu, 0x33E6, 0x4691, { 0xAF, 0xE1, 0x2B, 0xE7, 0x27, 0x4B, 0x3D, 0x33 } },
	{ 0xC7935180u, 0x6FB3, 0x4201, { 0xB1, 0x74, 0x7D, 0xF7, 0x3A, 0xDB, 0xF6, 0x4A } }

};

bool os::telling_system_open ( ) {

	win32_telling_system& system = telling_system;

	if ( system.ready )
		return true;

	void* core = library_open ( "uiautomationcore.dll" );
	void* values = library_open ( "oleaut32.dll" );

	system.answer = reinterpret_cast < decltype ( system.answer ) > ( library_find ( core, "UiaReturnRawElementProvider" ) );
	system.host = reinterpret_cast < decltype ( system.host ) > ( library_find ( core, "UiaHostProviderFromHwnd" ) );
	system.part = reinterpret_cast < decltype ( system.part ) > ( library_find ( core, "UiaDisconnectProvider" ) );
	system.raise = reinterpret_cast < decltype ( system.raise ) > ( library_find ( core, "UiaRaiseAutomationEvent" ) );
	system.reshape = reinterpret_cast < decltype ( system.reshape ) > ( library_find ( core, "UiaRaiseStructureChangedEvent" ) );
	system.words = reinterpret_cast < decltype ( system.words ) > ( library_find ( values, "SysAllocStringLen" ) );
	system.array = reinterpret_cast < decltype ( system.array ) > ( library_find ( values, "SafeArrayCreateVector" ) );
	system.put = reinterpret_cast < decltype ( system.put ) > ( library_find ( values, "SafeArrayPutElement" ) );
	system.ready = system.answer && system.host && system.raise && system.reshape && system.words && system.array && system.put;

	return system.ready;

}

bool os::telling_message ( telling_desk* desk, uint32_t message, uintptr_t wide, intptr_t narrow, intptr_t& out ) {

	if ( message != WIN32_WM_GETOBJECT || static_cast < int32_t > ( narrow ) != WIN32_TELLING_ROOT || !desk || !telling_system_open ( ) )
		return false;

	if ( !desk->root && telling_give ( desk, 0, telling_part::SIMPLE, &desk->root ) != 0 )
		return false;

	desk->asked.store ( 1 );
	out = telling_system.answer ( telling_window ( desk ), wide, narrow, desk->root );

	return true;

}

void os::telling_leave ( telling_desk* desk ) {

	if ( !desk || !desk->root )
		return;

	telling_face* root = static_cast < telling_face* > ( desk->root );

	desk->root = nullptr;
	telling_system.answer ( telling_window ( desk ), 0, 0, nullptr );

	if ( telling_system.part )
		telling_system.part ( root );

	telling_let ( root );

}

void os::telling_focus_moved ( telling_desk* desk, uint64_t id ) {

	void* element = nullptr;

	if ( !telling_system.ready || telling_give ( desk, id, telling_part::SIMPLE, &element ) != 0 || !element )
		return;

	telling_system.raise ( element, WIN32_TELLING_FOCUS_EVENT );
	telling_let ( static_cast < telling_face* > ( element ) );

}

void os::telling_shape_changed ( telling_desk* desk ) {

	void* element = nullptr;

	if ( !telling_system.ready || telling_give ( desk, 0, telling_part::SIMPLE, &element ) != 0 || !element )
		return;

	telling_system.reshape ( element, WIN32_TELLING_CHILDREN_CHANGED, nullptr, 0 );
	telling_let ( static_cast < telling_face* > ( element ) );

}

os::telling_element* os::telling_element_make ( telling_desk* desk, uint64_t id ) {

	const void* const calls [ WIN32_TELLING_FACES ] = { &telling_simple_calls, &telling_fragment_calls, &telling_root_calls, &telling_press_calls, &telling_toggle_calls, &telling_range_calls, &telling_value_calls };
	telling_element* made = stock::create < telling_element > ( );

	if ( !made )
		return nullptr;

	for ( int32_t i = 0; i < WIN32_TELLING_FACES; i++ ) {

		made->faces [ i ].calls = calls [ i ];
		made->faces [ i ].owner = made;

	}

	made->holds.store ( 1 );
	made->desk = desk;
	made->id = id;
	telling_hold ( desk );

	return made;

}

void os::telling_element_drop ( telling_element* from ) {

	if ( from->holds.subtract ( 1 ) != 0 )
		return;

	telling_drop ( from->desk );
	stock::destroy ( from );

}

int32_t os::telling_give ( telling_desk* desk, uint64_t id, telling_part part, void** out ) {

	telling_element* made = telling_element_make ( desk, id );

	*out = made ? &made->faces [ static_cast < int32_t > ( part ) ] : nullptr;

	return made ? 0 : WIN32_TELLING_NO_MEMORY;

}

bool os::telling_has ( const telling_element& from, telling_part part ) {

	told one;
	int32_t at = TELLING_NONE;

	if ( part == telling_part::SIMPLE || part == telling_part::FRAGMENT )
		return true;

	if ( part == telling_part::ROOT || from.id == 0 )
		return part == telling_part::ROOT && from.id == 0;

	if ( !telling_find ( from.desk, from.id, one, at ) )
		return false;

	if ( part == telling_part::PRESS )
		return one.kind == told_kind::BUTTON;

	if ( part == telling_part::TOGGLE )
		return one.kind == told_kind::CHECK;

	if ( part == telling_part::RANGE )
		return one.kind == told_kind::SLIDER || one.kind == told_kind::PROGRESS;

	return one.kind == told_kind::FIELD;

}

bool os::telling_same_id ( const win32_guid& a, const win32_guid& b ) {

	bool same = a.first == b.first && a.second == b.second && a.third == b.third;

	for ( int32_t i = 0; i < 8; i++ )
		same = same && a.rest [ i ] == b.rest [ i ];

	return same;

}

void* os::telling_window ( telling_desk* desk ) {

	desk->guard.lock ( );

	void* window = desk->window;

	desk->guard.unlock ( );

	return window;

}

wchar_t* os::telling_words ( const stock::text& from ) {

	stock::list < wchar_t > wide;

	stock::widen ( from.get ( ), from.size ( ), wide );
	wide.push ( 0 );

	return telling_system.words ( wide.data ( ), static_cast < uint32_t > ( stock::wide_length ( wide.data ( ) ) ) );

}

int32_t os::telling_type ( told_kind kind ) {

	const int32_t types [ 8 ] = { 50026, 50020, 50000, 50002, 50015, 50004, 50006, 50012 };

	return types [ static_cast < int32_t > ( kind ) ];

}

int32_t __stdcall os::telling_query ( telling_face* self, const win32_guid* id, void** out ) {

	if ( !out )
		return WIN32_TELLING_BAD_POINTER;

	*out = nullptr;

	if ( !id )
		return WIN32_TELLING_BAD_POINTER;

	int32_t found = telling_same_id ( *id, telling_any_id ) ? 0 : WIN32_TELLING_FACES;

	for ( int32_t i = 0; i < WIN32_TELLING_FACES && found == WIN32_TELLING_FACES; i++ )
		if ( telling_same_id ( *id, telling_face_ids [ i ] ) )
			found = i;

	if ( found == WIN32_TELLING_FACES || !telling_has ( *self->owner, static_cast < telling_part > ( found ) ) )
		return WIN32_TELLING_NO_FACE;

	telling_keep ( self );
	*out = &self->owner->faces [ found ];

	return 0;

}

uint32_t __stdcall os::telling_keep ( telling_face* self ) {

	return static_cast < uint32_t > ( self->owner->holds.add ( 1 ) );

}

uint32_t __stdcall os::telling_let ( telling_face* self ) {

	telling_element_drop ( self->owner );

	return 0;

}

int32_t __stdcall os::telling_options ( telling_face* self, int32_t* out ) {

	*out = WIN32_TELLING_SERVER;

	return 0;

}

int32_t __stdcall os::telling_pattern ( telling_face* self, int32_t which, void** out ) {

	telling_part part = telling_part::SIMPLE;

	*out = nullptr;

	if ( which == 10000 )
		part = telling_part::PRESS;
	else if ( which == 10015 )
		part = telling_part::TOGGLE;
	else if ( which == 10003 )
		part = telling_part::RANGE;
	else if ( which == 10002 )
		part = telling_part::VALUE;

	if ( part == telling_part::SIMPLE || !telling_has ( *self->owner, part ) )
		return 0;

	telling_keep ( self );
	*out = &self->owner->faces [ static_cast < int32_t > ( part ) ];

	return 0;

}

int32_t __stdcall os::telling_property ( telling_face* self, int32_t which, win32_variant* out ) {

	told one;
	int32_t at = TELLING_NONE;

	*out = win32_variant ( );

	if ( self->owner->id == 0 )
		return 0;

	if ( !telling_find ( self->owner->desk, self->owner->id, one, at ) )
		return WIN32_TELLING_GONE;

	bool flag = false;

	switch ( which ) {

		case 30003:
			out->kind = WIN32_VARIANT_WHOLE;
			out->held = telling_type ( one.kind );
			return 0;

		case 30005:
			out->kind = WIN32_VARIANT_WORDS;
			out->held = reinterpret_cast < int64_t > ( telling_words ( one.name ) );
			return out->held ? 0 : WIN32_TELLING_NO_MEMORY;

		case 30008:
			flag = one.focused;
			break;

		case 30009:
			flag = one.focusable && !one.disabled;
			break;

		case 30010:
			flag = !one.disabled;
			break;

		case 30016:
		case 30017:
			flag = true;
			break;

		default:
			return 0;

	}

	out->kind = WIN32_VARIANT_BOOL;
	out->held = flag ? 0xFFFF : 0;

	return 0;

}

int32_t __stdcall os::telling_host ( telling_face* self, void** out ) {

	void* window = telling_window ( self->owner->desk );

	*out = nullptr;

	if ( self->owner->id != 0 )
		return 0;

	return window ? telling_system.host ( window, out ) : WIN32_TELLING_GONE;

}

int32_t __stdcall os::telling_walk ( telling_face* self, int32_t way, void** out ) {

	telling_element& from = *self->owner;
	uint64_t next = 0;

	*out = nullptr;

	if ( from.id == 0 && way != TELLING_FIRST && way != TELLING_LAST )
		return 0;

	if ( !telling_step ( from.desk, from.id, way, next ) )
		return WIN32_TELLING_GONE;

	if ( next == 0 && way != TELLING_PARENT )
		return 0;

	return telling_give ( from.desk, next, telling_part::FRAGMENT, out );

}

int32_t __stdcall os::telling_name ( telling_face* self, void** out ) {

	uint64_t id = self->owner->id;
	int32_t parts [ 3 ] = { WIN32_TELLING_APPEND, static_cast < int32_t > ( static_cast < uint32_t > ( id ) ), static_cast < int32_t > ( static_cast < uint32_t > ( id >> 32 ) ) };

	*out = nullptr;

	if ( id == 0 )
		return 0;

	void* made = telling_system.array ( WIN32_VARIANT_WHOLE, 0, 3 );

	if ( !made )
		return WIN32_TELLING_NO_MEMORY;

	for ( int32_t i = 0; i < 3; i++ )
		telling_system.put ( made, &i, &parts [ i ] );

	*out = made;

	return 0;

}

int32_t __stdcall os::telling_box ( telling_face* self, win32_telling_box* out ) {

	void* window = telling_window ( self->owner->desk );
	win32_point corner = { };
	told one;
	int32_t at = TELLING_NONE;

	*out = win32_telling_box ( );

	if ( self->owner->id == 0 )
		return 0;

	if ( !window || !telling_find ( self->owner->desk, self->owner->id, one, at ) )
		return WIN32_TELLING_GONE;

	ClientToScreen ( window, &corner );
	out->x = static_cast < double > ( corner.x ) + static_cast < double > ( one.x );
	out->y = static_cast < double > ( corner.y ) + static_cast < double > ( one.y );
	out->width = static_cast < double > ( one.width );
	out->height = static_cast < double > ( one.height );

	return 0;

}

int32_t __stdcall os::telling_inner ( telling_face* self, void** out ) {

	*out = nullptr;

	return 0;

}

int32_t os::telling_act ( telling_face* self, const told_act& act ) {

	told one;
	int32_t at = TELLING_NONE;

	if ( !telling_find ( self->owner->desk, self->owner->id, one, at ) )
		return WIN32_TELLING_GONE;

	if ( one.disabled )
		return WIN32_TELLING_DISABLED;

	return telling_ask ( self->owner->desk, act ) ? 0 : WIN32_TELLING_GONE;

}

int32_t __stdcall os::telling_focus ( telling_face* self ) {

	told_act act;

	act.kind = told_act_kind::FOCUS;
	act.id = self->owner->id;

	return act.id == 0 ? 0 : telling_act ( self, act );

}

int32_t __stdcall os::telling_root ( telling_face* self, void** out ) {

	return telling_give ( self->owner->desk, 0, telling_part::ROOT, out );

}

int32_t __stdcall os::telling_at_point ( telling_face* self, double x, double y, void** out ) {

	void* window = telling_window ( self->owner->desk );
	win32_point corner = { };

	*out = nullptr;

	if ( !window )
		return WIN32_TELLING_GONE;

	ClientToScreen ( window, &corner );

	uint64_t found = telling_hit ( self->owner->desk, static_cast < float > ( x - static_cast < double > ( corner.x ) ), static_cast < float > ( y - static_cast < double > ( corner.y ) ) );

	return found == 0 ? 0 : telling_give ( self->owner->desk, found, telling_part::FRAGMENT, out );

}

int32_t __stdcall os::telling_focused ( telling_face* self, void** out ) {

	telling_desk* desk = self->owner->desk;

	*out = nullptr;
	desk->guard.lock ( );

	uint64_t focus = desk->focus;

	desk->guard.unlock ( );

	return focus == 0 ? 0 : telling_give ( desk, focus, telling_part::FRAGMENT, out );

}

int32_t __stdcall os::telling_press ( telling_face* self ) {

	told_act act;

	act.id = self->owner->id;

	return telling_act ( self, act );

}

int32_t __stdcall os::telling_state ( telling_face* self, int32_t* out ) {

	told one;
	int32_t at = TELLING_NONE;

	*out = 0;

	if ( !telling_find ( self->owner->desk, self->owner->id, one, at ) )
		return WIN32_TELLING_GONE;

	*out = one.on ? 1 : 0;

	return 0;

}

int32_t __stdcall os::telling_range_set ( telling_face* self, double value ) {

	told_act act;

	act.kind = told_act_kind::SLIDE;
	act.id = self->owner->id;
	act.amount = static_cast < float > ( stock::clamp ( value, 0.0, 100.0 ) / 100.0 );

	return telling_act ( self, act );

}

int32_t __stdcall os::telling_range_value ( telling_face* self, double* out ) {

	told one;
	int32_t at = TELLING_NONE;

	*out = 0.0;

	if ( !telling_find ( self->owner->desk, self->owner->id, one, at ) )
		return WIN32_TELLING_GONE;

	*out = static_cast < double > ( one.amount ) * 100.0;

	return 0;

}

int32_t __stdcall os::telling_range_fixed ( telling_face* self, int32_t* out ) {

	told one;
	int32_t at = TELLING_NONE;

	*out = 1;

	if ( !telling_find ( self->owner->desk, self->owner->id, one, at ) )
		return WIN32_TELLING_GONE;

	*out = one.kind == told_kind::SLIDER && !one.disabled ? 0 : 1;

	return 0;

}

int32_t __stdcall os::telling_range_most ( telling_face* self, double* out ) {

	*out = 100.0;

	return 0;

}

int32_t __stdcall os::telling_range_least ( telling_face* self, double* out ) {

	*out = 0.0;

	return 0;

}

int32_t __stdcall os::telling_range_step ( telling_face* self, double* out ) {

	*out = 10.0;

	return 0;

}

int32_t __stdcall os::telling_value_set ( telling_face* self, const wchar_t* words ) {

	told_act act;

	act.kind = told_act_kind::WRITE;
	act.id = self->owner->id;
	act.words = words ? stock::narrow ( words, stock::wide_length ( words ) ) : stock::text ( );

	return telling_act ( self, act );

}

int32_t __stdcall os::telling_value ( telling_face* self, wchar_t** out ) {

	told one;
	int32_t at = TELLING_NONE;

	*out = nullptr;

	if ( !telling_find ( self->owner->desk, self->owner->id, one, at ) )
		return WIN32_TELLING_GONE;

	*out = telling_words ( one.value );

	return *out ? 0 : WIN32_TELLING_NO_MEMORY;

}

int32_t __stdcall os::telling_value_fixed ( telling_face* self, int32_t* out ) {

	told one;
	int32_t at = TELLING_NONE;

	*out = 1;

	if ( !telling_find ( self->owner->desk, self->owner->id, one, at ) )
		return WIN32_TELLING_GONE;

	*out = one.disabled ? 1 : 0;

	return 0;

}

#else

void os::telling_focus_moved ( telling_desk* desk, uint64_t id ) {

}

void os::telling_shape_changed ( telling_desk* desk ) {

}

void os::telling_leave ( telling_desk* desk ) {

}

#endif