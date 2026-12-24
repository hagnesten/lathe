#include "os/windows/wheels/wheels.h"
#include "os/process/library/library.h"
#include "stock/math/scalar/scalar.h"

#if defined ( _WIN32 )

void os::win32_wheels_start ( win32_wheels& of ) {

	if ( of.tried )
		return;

	of.tried = true;
	of.library = library_open ( WIN32_WHEEL_LIBRARY );

	win32_wheel_make make = of.library ? reinterpret_cast < win32_wheel_make > ( library_find ( of.library, "DirectInput8Create" ) ) : nullptr;
	void* instance = GetModuleHandleW ( nullptr );

	if ( !make || make ( instance, WIN32_WHEEL_VERSION, &win32_id_wheel_input, &of.input, nullptr ) < 0 ) {

		of.input = nullptr;

		return;

	}

	win32_window_class kind = { };

	kind.size = sizeof ( kind );
	kind.procedure = DefWindowProcW;
	kind.instance = instance;
	kind.class_name = WIN32_WHEEL_WINDOW;
	RegisterClassExW ( &kind );
	of.window = CreateWindowExW ( 0, WIN32_WHEEL_WINDOW, L"", 0, 0, 0, 0, 0, nullptr, nullptr, instance, nullptr );

}

void os::win32_wheels_stop ( win32_wheels& of ) {

	if ( of.input )
		of.input->calls->release ( of.input );

	if ( of.window ) {

		DestroyWindow ( of.window );
		UnregisterClassW ( WIN32_WHEEL_WINDOW, GetModuleHandleW ( nullptr ) );

	}

	if ( of.library )
		library_close ( of.library );

	of = win32_wheels ( );

}

void os::win32_wheels_pump ( const win32_wheels& of ) {

	win32_message got;

	while ( of.window && PeekMessageW ( &got, of.window, 0, 0, WIN32_PM_REMOVE ) )
		DispatchMessageW ( &got );

}

int32_t __stdcall os::win32_wheel_match ( const win32_wheel_found* one, void* given ) {

	win32_wheel_search& search = *static_cast < win32_wheel_search* > ( given );

	if ( one->product.first != search.product )
		return 1;

	search.device = one->device;
	search.found = true;

	return 0;

}

bool os::win32_wheel_open ( win32_wheels& of, uint16_t vendor, uint16_t product, win32_wheel& out ) {

	win32_wheel_search search;

	search.product = vendor | static_cast < uint32_t > ( product ) << 16;

	if ( !of.input || of.input->calls->list ( of.input, WIN32_WHEEL_CONTROLLERS, win32_wheel_match, &search, WIN32_WHEEL_ATTACHED ) < 0 || !search.found )
		return false;

	if ( of.input->calls->open ( of.input, &search.device, &out.device, nullptr ) < 0 ) {

		out.device = nullptr;

		return false;

	}

	win32_wheel_object steer = { &win32_id_wheel_axis, 0, WIN32_WHEEL_AXIS, 0 };
	win32_wheel_format format = { sizeof ( win32_wheel_format ), sizeof ( win32_wheel_object ), 1, sizeof ( int32_t ), 1, &steer };

	if ( out.device->calls->format ( out.device, &format ) >= 0 && out.device->calls->share ( out.device, of.window, WIN32_WHEEL_ALONE ) >= 0 )
		return true;

	win32_wheel_close ( out );

	return false;

}

void os::win32_wheel_close ( win32_wheel& of ) {

	if ( !of.device )
		return;

	win32_wheel_tell ( of, { } );

	for ( win32_wheel_effect* one : of.effects )
		if ( one )
			one->calls->release ( one );

	if ( of.held )
		of.device->calls->let_go ( of.device );

	of.device->calls->release ( of.device );
	of = win32_wheel ( );

}

bool os::win32_wheel_hold ( win32_wheel& of ) {

	of.held = of.held || of.device->calls->acquire ( of.device ) >= 0;

	return of.held;

}

void os::win32_wheel_tell ( win32_wheel& of, const float ( &wanted ) [ PAD_PULLS ] ) {

	if ( win32_wheel_change ( of, wanted ) )
		return;

	of.held = false;

	for ( float& one : of.told )
		one = 0.0f;

	win32_wheel_change ( of, wanted );

}

bool os::win32_wheel_change ( win32_wheel& of, const float ( &wanted ) [ PAD_PULLS ] ) {

	for ( int32_t i = 0; i < PAD_PULLS; i++ ) {

		if ( wanted [ i ] == of.told [ i ] || !win32_wheel_hold ( of ) )
			continue;

		int32_t code = win32_wheel_pull ( of, i, wanted [ i ] );

		if ( code == WIN32_WHEEL_LOST || code == WIN32_WHEEL_FREE )
			return false;

		if ( code >= 0 )
			of.told [ i ] = wanted [ i ];

	}

	return true;

}

int32_t os::win32_wheel_pull ( win32_wheel& of, int32_t which, float strength ) {

	win32_wheel_effect*& effect = of.effects [ which ];

	if ( strength == 0.0f )
		return effect ? effect->calls->stop ( effect ) : 0;

	int32_t level = stock::round_to_int32 ( static_cast < double > ( strength ) * WIN32_WHEEL_MOST );
	int32_t push = -level;
	win32_wheel_condition held = { 0, level, level, WIN32_WHEEL_MOST, WIN32_WHEEL_MOST, 0 };
	const uint32_t axis = 0;
	const int32_t direction = 1;
	win32_wheel_plan plan = { };

	plan.size = sizeof ( plan );
	plan.flags = WIN32_WHEEL_BY_OFFSET;
	plan.lasting = WIN32_WHEEL_ENDLESS;
	plan.gain = WIN32_WHEEL_MOST;
	plan.button = WIN32_WHEEL_ENDLESS;
	plan.axis_count = 1;
	plan.axes = &axis;
	plan.directions = &direction;
	plan.strength_bytes = which == 0 ? sizeof ( push ) : sizeof ( held );
	plan.strength = which == 0 ? static_cast < const void* > ( &push ) : &held;

	int32_t code = effect ? effect->calls->change ( effect, &plan, WIN32_WHEEL_STRENGTH ) : of.device->calls->effect ( of.device, &win32_id_wheel_pulls [ which ], &plan, &effect, nullptr );

	if ( code < 0 || of.told [ which ] != 0.0f )
		return code;

	return effect->calls->start ( effect, 1, 0 );

}

#endif