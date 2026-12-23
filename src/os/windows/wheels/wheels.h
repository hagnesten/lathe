#pragma once

#include "stock/essentials/integers/integers.h"
#include "os/devices/pads/pad_state/pad_state.h"
#include "os/windows/dxgi/dxgi.h"
#include "os/windows/window/window.h"

#if defined ( _WIN32 )

#define WIN32_WHEEL_LIBRARY "dinput8.dll"
#define WIN32_WHEEL_WINDOW L"lathe_wheels"
#define WIN32_WHEEL_VERSION 0x0800u
#define WIN32_WHEEL_CONTROLLERS 4u
#define WIN32_WHEEL_ATTACHED 0x101u
#define WIN32_WHEEL_ALONE 9u
#define WIN32_WHEEL_AXIS 0x00FFFF03u
#define WIN32_WHEEL_BY_OFFSET 0x12u
#define WIN32_WHEEL_STRENGTH 0x100u
#define WIN32_WHEEL_ENDLESS 0xFFFFFFFFu
#define WIN32_WHEEL_MOST 10000
#define WIN32_WHEEL_LOST ( static_cast < int32_t > ( 0x8007001Eu ) )
#define WIN32_WHEEL_FREE ( static_cast < int32_t > ( 0x8007000Cu ) )

namespace os {

	struct win32_wheel_found {

		uint32_t size;
		win32_guid device;
		win32_guid product;

	};

	struct win32_wheel_object {

		const win32_guid* kind;
		uint32_t offset;
		uint32_t type;
		uint32_t flags;

	};

	struct win32_wheel_format {

		uint32_t size;
		uint32_t object_size;
		uint32_t flags;
		uint32_t bytes;
		uint32_t count;
		const win32_wheel_object* objects;

	};

	struct win32_wheel_condition {

		int32_t offset;
		int32_t after;
		int32_t before;
		uint32_t after_most;
		uint32_t before_most;
		int32_t dead;

	};

	struct win32_wheel_plan {

		uint32_t size;
		uint32_t flags;
		uint32_t lasting;
		uint32_t period;
		uint32_t gain;
		uint32_t button;
		uint32_t again;
		uint32_t axis_count;
		const uint32_t* axes;
		const int32_t* directions;
		const void* envelope;
		uint32_t strength_bytes;
		const void* strength;
		uint32_t delay;

	};

	static_assert ( sizeof ( win32_wheel_object ) == 24 && sizeof ( win32_wheel_format ) == 32 && sizeof ( win32_wheel_plan ) == 80 );

	struct win32_wheel_effect;

	struct win32_wheel_device;

	struct win32_wheel_input;

	typedef int32_t ( __stdcall *win32_wheel_seen ) ( const win32_wheel_found* one, void* given );

	struct win32_wheel_effect_calls {

		void* before [ 2 ];
		uint32_t ( __stdcall *release ) ( win32_wheel_effect* self );
		void* between [ 3 ];
		int32_t ( __stdcall *change ) ( win32_wheel_effect* self, const win32_wheel_plan* plan, uint32_t what );
		int32_t ( __stdcall *start ) ( win32_wheel_effect* self, uint32_t times, uint32_t flags );
		int32_t ( __stdcall *stop ) ( win32_wheel_effect* self );

	};

	struct win32_wheel_device_calls {

		void* before [ 2 ];
		uint32_t ( __stdcall *release ) ( win32_wheel_device* self );
		void* asking [ 4 ];
		int32_t ( __stdcall *acquire ) ( win32_wheel_device* self );
		int32_t ( __stdcall *let_go ) ( win32_wheel_device* self );
		void* reading [ 2 ];
		int32_t ( __stdcall *format ) ( win32_wheel_device* self, const win32_wheel_format* one );
		void* notice;
		int32_t ( __stdcall *share ) ( win32_wheel_device* self, void* window, uint32_t how );
		void* telling [ 4 ];
		int32_t ( __stdcall *effect ) ( win32_wheel_device* self, const win32_guid* kind, const win32_wheel_plan* plan, win32_wheel_effect** out, void* outer );

	};

	struct win32_wheel_input_calls {

		void* before [ 2 ];
		uint32_t ( __stdcall *release ) ( win32_wheel_input* self );
		int32_t ( __stdcall *open ) ( win32_wheel_input* self, const win32_guid* which, win32_wheel_device** out, void* outer );
		int32_t ( __stdcall *list ) ( win32_wheel_input* self, uint32_t kind, win32_wheel_seen seen, void* given, uint32_t flags );

	};

	struct win32_wheel_effect {

		const win32_wheel_effect_calls* calls = nullptr;

	};

	struct win32_wheel_device {

		const win32_wheel_device_calls* calls = nullptr;

	};

	struct win32_wheel_input {

		const win32_wheel_input_calls* calls = nullptr;

	};

	typedef int32_t ( __stdcall *win32_wheel_make ) ( void* instance, uint32_t version, const win32_guid* id, win32_wheel_input** out, void* outer );

	struct win32_wheels {

		void* library = nullptr;
		void* window = nullptr;
		win32_wheel_input* input = nullptr;
		bool tried = false;

	};

	struct win32_wheel {

		win32_wheel_device* device = nullptr;
		win32_wheel_effect* effects [ PAD_PULLS ] = { };
		float told [ PAD_PULLS ] = { };
		bool held = false;

	};

	struct win32_wheel_search {

		uint32_t product = 0;
		win32_guid device = { };
		bool found = false;

	};

	inline constexpr win32_guid win32_id_wheel_input = { 0xBF798031u, 0x483A, 0x4DA2, { 0xAA, 0x99, 0x5D, 0x64, 0xED, 0x36, 0x97, 0x00 } };

	inline constexpr win32_guid win32_id_wheel_axis = { 0xA36D02E0u, 0xC9F3, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };

	inline constexpr win32_guid win32_id_wheel_pulls [ PAD_PULLS ] = {
		{ 0x13541C20u, 0x8E33, 0x11D0, { 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E, 0x35 } },
		{ 0x13541C27u, 0x8E33, 0x11D0, { 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E, 0x35 } },
		{ 0x13541C28u, 0x8E33, 0x11D0, { 0x9A, 0xD0, 0x00, 0xA0, 0xC9, 0xA0, 0x6E, 0x35 } }
	};

	void win32_wheels_start ( win32_wheels& of );

	void win32_wheels_stop ( win32_wheels& of );

	void win32_wheels_pump ( const win32_wheels& of );

	int32_t __stdcall win32_wheel_match ( const win32_wheel_found* one, void* given );

	bool win32_wheel_open ( win32_wheels& of, uint16_t vendor, uint16_t product, win32_wheel& out );

	void win32_wheel_close ( win32_wheel& of );

	bool win32_wheel_hold ( win32_wheel& of );

	void win32_wheel_tell ( win32_wheel& of, const float ( &wanted ) [ PAD_PULLS ] );

	bool win32_wheel_change ( win32_wheel& of, const float ( &wanted ) [ PAD_PULLS ] );

	int32_t win32_wheel_pull ( win32_wheel& of, int32_t which, float strength );

}

#endif