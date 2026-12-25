#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "os/windows/guid/guid.h"
#include "os/window/telling/telling.h"

namespace os {

	void telling_focus_moved ( telling_desk* desk, uint64_t id );

	void telling_shape_changed ( telling_desk* desk );

	void telling_leave ( telling_desk* desk );

}

#if defined ( _WIN32 )

#define WIN32_WM_GETOBJECT 0x003Du
#define WIN32_TELLING_ROOT -25
#define WIN32_TELLING_SERVER 2
#define WIN32_TELLING_APPEND 3
#define WIN32_TELLING_CHILDREN_CHANGED 2
#define WIN32_TELLING_FOCUS_EVENT 20005
#define WIN32_TELLING_FACES 7
#define WIN32_TELLING_GONE static_cast < int32_t > ( 0x80040201u )
#define WIN32_TELLING_DISABLED static_cast < int32_t > ( 0x80040200u )
#define WIN32_TELLING_NO_FACE static_cast < int32_t > ( 0x80004002u )
#define WIN32_TELLING_BAD_POINTER static_cast < int32_t > ( 0x80004003u )
#define WIN32_TELLING_NO_MEMORY static_cast < int32_t > ( 0x8007000Eu )
#define WIN32_VARIANT_WHOLE 3u
#define WIN32_VARIANT_WORDS 8u
#define WIN32_VARIANT_BOOL 11u

namespace os {

	enum class telling_part : int32_t {

		SIMPLE,
		FRAGMENT,
		ROOT,
		PRESS,
		TOGGLE,
		RANGE,
		VALUE

	};

	struct telling_element;

	struct telling_face {

		const void* calls = nullptr;
		telling_element* owner = nullptr;

	};

	struct telling_element {

		telling_face faces [ WIN32_TELLING_FACES ];
		stock::atomic < int32_t > holds;
		telling_desk* desk = nullptr;
		uint64_t id = 0;

	};

	struct win32_variant {

		uint16_t kind = 0;
		uint16_t unused [ 3 ] = { };
		int64_t held = 0;
		int64_t more = 0;

	};

	struct win32_telling_box {

		double x = 0.0;
		double y = 0.0;
		double width = 0.0;
		double height = 0.0;

	};

	static_assert ( sizeof ( win32_variant ) == 24 && sizeof ( win32_telling_box ) == 32 );

	struct win32_telling_simple_calls {

		int32_t ( __stdcall* query ) ( telling_face* self, const win32_guid* id, void** out );
		uint32_t ( __stdcall* keep ) ( telling_face* self );
		uint32_t ( __stdcall* drop ) ( telling_face* self );
		int32_t ( __stdcall* options ) ( telling_face* self, int32_t* out );
		int32_t ( __stdcall* pattern ) ( telling_face* self, int32_t which, void** out );
		int32_t ( __stdcall* property ) ( telling_face* self, int32_t which, win32_variant* out );
		int32_t ( __stdcall* host ) ( telling_face* self, void** out );

	};

	struct win32_telling_fragment_calls {

		int32_t ( __stdcall* query ) ( telling_face* self, const win32_guid* id, void** out );
		uint32_t ( __stdcall* keep ) ( telling_face* self );
		uint32_t ( __stdcall* drop ) ( telling_face* self );
		int32_t ( __stdcall* walk ) ( telling_face* self, int32_t way, void** out );
		int32_t ( __stdcall* name ) ( telling_face* self, void** out );
		int32_t ( __stdcall* box ) ( telling_face* self, win32_telling_box* out );
		int32_t ( __stdcall* inner ) ( telling_face* self, void** out );
		int32_t ( __stdcall* focus ) ( telling_face* self );
		int32_t ( __stdcall* root ) ( telling_face* self, void** out );

	};

	struct win32_telling_root_calls {

		int32_t ( __stdcall* query ) ( telling_face* self, const win32_guid* id, void** out );
		uint32_t ( __stdcall* keep ) ( telling_face* self );
		uint32_t ( __stdcall* drop ) ( telling_face* self );
		int32_t ( __stdcall* hit ) ( telling_face* self, double x, double y, void** out );
		int32_t ( __stdcall* focused ) ( telling_face* self, void** out );

	};

	struct win32_telling_press_calls {

		int32_t ( __stdcall* query ) ( telling_face* self, const win32_guid* id, void** out );
		uint32_t ( __stdcall* keep ) ( telling_face* self );
		uint32_t ( __stdcall* drop ) ( telling_face* self );
		int32_t ( __stdcall* press ) ( telling_face* self );

	};

	struct win32_telling_toggle_calls {

		int32_t ( __stdcall* query ) ( telling_face* self, const win32_guid* id, void** out );
		uint32_t ( __stdcall* keep ) ( telling_face* self );
		uint32_t ( __stdcall* drop ) ( telling_face* self );
		int32_t ( __stdcall* press ) ( telling_face* self );
		int32_t ( __stdcall* state ) ( telling_face* self, int32_t* out );

	};

	struct win32_telling_range_calls {

		int32_t ( __stdcall* query ) ( telling_face* self, const win32_guid* id, void** out );
		uint32_t ( __stdcall* keep ) ( telling_face* self );
		uint32_t ( __stdcall* drop ) ( telling_face* self );
		int32_t ( __stdcall* set ) ( telling_face* self, double value );
		int32_t ( __stdcall* value ) ( telling_face* self, double* out );
		int32_t ( __stdcall* fixed ) ( telling_face* self, int32_t* out );
		int32_t ( __stdcall* most ) ( telling_face* self, double* out );
		int32_t ( __stdcall* least ) ( telling_face* self, double* out );
		int32_t ( __stdcall* large ) ( telling_face* self, double* out );
		int32_t ( __stdcall* small ) ( telling_face* self, double* out );

	};

	struct win32_telling_value_calls {

		int32_t ( __stdcall* query ) ( telling_face* self, const win32_guid* id, void** out );
		uint32_t ( __stdcall* keep ) ( telling_face* self );
		uint32_t ( __stdcall* drop ) ( telling_face* self );
		int32_t ( __stdcall* set ) ( telling_face* self, const wchar_t* words );
		int32_t ( __stdcall* value ) ( telling_face* self, wchar_t** out );
		int32_t ( __stdcall* fixed ) ( telling_face* self, int32_t* out );

	};

	struct win32_telling_system {

		intptr_t ( __stdcall* answer ) ( void* window, uintptr_t wide, intptr_t narrow, void* element ) = nullptr;
		int32_t ( __stdcall* host ) ( void* window, void** out ) = nullptr;
		int32_t ( __stdcall* part ) ( void* element ) = nullptr;
		int32_t ( __stdcall* raise ) ( void* element, int32_t event ) = nullptr;
		int32_t ( __stdcall* reshape ) ( void* element, int32_t kind, int32_t* name, int32_t count ) = nullptr;
		wchar_t* ( __stdcall* words ) ( const wchar_t* letters, uint32_t count ) = nullptr;
		void* ( __stdcall* array ) ( uint16_t kind, int32_t least, uint32_t count ) = nullptr;
		int32_t ( __stdcall* put ) ( void* array, int32_t* at, void* value ) = nullptr;
		bool ready = false;

	};

	extern win32_telling_system telling_system;

	extern const win32_telling_simple_calls telling_simple_calls;
	extern const win32_telling_fragment_calls telling_fragment_calls;
	extern const win32_telling_root_calls telling_root_calls;
	extern const win32_telling_press_calls telling_press_calls;
	extern const win32_telling_toggle_calls telling_toggle_calls;
	extern const win32_telling_range_calls telling_range_calls;
	extern const win32_telling_value_calls telling_value_calls;
	extern const win32_guid telling_face_ids [ WIN32_TELLING_FACES ];
	extern const win32_guid telling_any_id;

	bool telling_system_open ( );

	bool telling_message ( telling_desk* desk, uint32_t message, uintptr_t wide, intptr_t narrow, intptr_t& out );

	telling_element* telling_element_make ( telling_desk* desk, uint64_t id );

	void telling_element_drop ( telling_element* from );

	int32_t telling_give ( telling_desk* desk, uint64_t id, telling_part part, void** out );

	bool telling_has ( const telling_element& from, telling_part part );

	bool telling_same_id ( const win32_guid& a, const win32_guid& b );

	void* telling_window ( telling_desk* desk );

	wchar_t* telling_words ( const stock::text& from );

	int32_t telling_act ( telling_face* self, const told_act& act );

	int32_t telling_type ( told_kind kind );

	int32_t __stdcall telling_query ( telling_face* self, const win32_guid* id, void** out );

	uint32_t __stdcall telling_keep ( telling_face* self );

	uint32_t __stdcall telling_let ( telling_face* self );

	int32_t __stdcall telling_options ( telling_face* self, int32_t* out );

	int32_t __stdcall telling_pattern ( telling_face* self, int32_t which, void** out );

	int32_t __stdcall telling_property ( telling_face* self, int32_t which, win32_variant* out );

	int32_t __stdcall telling_host ( telling_face* self, void** out );

	int32_t __stdcall telling_walk ( telling_face* self, int32_t way, void** out );

	int32_t __stdcall telling_name ( telling_face* self, void** out );

	int32_t __stdcall telling_box ( telling_face* self, win32_telling_box* out );

	int32_t __stdcall telling_inner ( telling_face* self, void** out );

	int32_t __stdcall telling_focus ( telling_face* self );

	int32_t __stdcall telling_root ( telling_face* self, void** out );

	int32_t __stdcall telling_at_point ( telling_face* self, double x, double y, void** out );

	int32_t __stdcall telling_focused ( telling_face* self, void** out );

	int32_t __stdcall telling_press ( telling_face* self );

	int32_t __stdcall telling_state ( telling_face* self, int32_t* out );

	int32_t __stdcall telling_range_set ( telling_face* self, double value );

	int32_t __stdcall telling_range_value ( telling_face* self, double* out );

	int32_t __stdcall telling_range_fixed ( telling_face* self, int32_t* out );

	int32_t __stdcall telling_range_most ( telling_face* self, double* out );

	int32_t __stdcall telling_range_least ( telling_face* self, double* out );

	int32_t __stdcall telling_range_step ( telling_face* self, double* out );

	int32_t __stdcall telling_value_set ( telling_face* self, const wchar_t* words );

	int32_t __stdcall telling_value ( telling_face* self, wchar_t** out );

	int32_t __stdcall telling_value_fixed ( telling_face* self, int32_t* out );

}

#endif