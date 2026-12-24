#include "tests/wheels_tests/wheels_tests.h"

#if defined ( _WIN32 )

constinit tests::wheel_bench tests::wheel_faking;

int32_t __stdcall tests::wheel_fake_acquire ( os::win32_wheel_device* ) {

	wheel_faking.acquired++;
	wheel_faking.lost = false;

	return 0;

}

int32_t __stdcall tests::wheel_fake_let_go ( os::win32_wheel_device* ) {

	wheel_faking.acquired--;

	return 0;

}

int32_t __stdcall tests::wheel_fake_format ( os::win32_wheel_device*, const os::win32_wheel_format* one ) {

	return one->count == 1 && one->bytes == 4 ? 0 : -1;

}

int32_t __stdcall tests::wheel_fake_share ( os::win32_wheel_device*, void*, uint32_t how ) {

	wheel_faking.shared = how;

	return 0;

}

uint32_t __stdcall tests::wheel_fake_release ( os::win32_wheel_device* ) {

	wheel_faking.released++;

	return 0;

}

int32_t __stdcall tests::wheel_fake_effect ( os::win32_wheel_device*, const os::win32_guid* kind, const os::win32_wheel_plan* plan, os::win32_wheel_effect** out, void* ) {

	for ( wheel_faked& one : wheel_faking.effects ) {

		if ( one.made )
			continue;

		one.calls = &wheel_effect_calls;
		one.made = true;
		one.kind = kind->first;
		one.direction = plan->directions [ 0 ];
		one.lasting = plan->lasting;
		*out = &one;

		return wheel_fake_change ( &one, plan, WIN32_WHEEL_STRENGTH );

	}

	return -1;

}

int32_t __stdcall tests::wheel_fake_change ( os::win32_wheel_effect* self, const os::win32_wheel_plan* plan, uint32_t what ) {

	wheel_faked& one = *static_cast < wheel_faked* > ( self );

	wheel_faking.calls_made++;

	if ( wheel_faking.lost )
		return WIN32_WHEEL_LOST;

	if ( what != WIN32_WHEEL_STRENGTH )
		return -1;

	one.level = plan->strength_bytes == 4 ? *static_cast < const int32_t* > ( plan->strength ) : static_cast < const os::win32_wheel_condition* > ( plan->strength )->after;

	return 0;

}

int32_t __stdcall tests::wheel_fake_start ( os::win32_wheel_effect* self, uint32_t, uint32_t ) {

	static_cast < wheel_faked* > ( self )->playing = true;
	static_cast < wheel_faked* > ( self )->starts++;

	return 0;

}

int32_t __stdcall tests::wheel_fake_stop ( os::win32_wheel_effect* self ) {

	static_cast < wheel_faked* > ( self )->playing = false;

	return 0;

}

uint32_t __stdcall tests::wheel_fake_drop ( os::win32_wheel_effect* self ) {

	static_cast < wheel_faked* > ( self )->made = false;

	return 0;

}

int32_t __stdcall tests::wheel_fake_list ( os::win32_wheel_input* self, uint32_t kind, os::win32_wheel_seen seen, void* given, uint32_t flags ) {

	const uint32_t products [ 3 ] = { 0x02A1045Eu, 0xC24F046Du, 0xC24F046Du };
	int32_t& listed = static_cast < wheel_input_bench* > ( self )->listed;

	listed = 0;

	for ( uint32_t product : products ) {

		os::win32_wheel_found one = { };

		one.device.first = static_cast < uint32_t > ( ++listed );
		one.product.first = product;

		if ( seen ( &one, given ) == 0 )
			break;

	}

	return kind == WIN32_WHEEL_CONTROLLERS && flags == WIN32_WHEEL_ATTACHED ? 0 : -1;

}

int32_t __stdcall tests::wheel_fake_open ( os::win32_wheel_input*, const os::win32_guid* which, os::win32_wheel_device** out, void* ) {

	wheel_faking.calls = &wheel_device_calls;
	*out = &wheel_faking;

	return which->first == 2 ? 0 : -1;

}

void tests::a_wheel_is_found_and_pulled ( check& report ) {

	os::win32_wheels wheels;
	os::win32_wheel wheel;
	wheel_input_bench input;
	const wheel_faked& push = wheel_faking.effects [ 0 ];
	const wheel_faked& center = wheel_faking.effects [ 1 ];

	wheel_faking = wheel_bench ( );
	input.calls = &wheel_input_calls;
	wheels.input = &input;
	report.expect ( !os::win32_wheel_open ( wheels, 0x046D, 0xC29B, wheel ) && !wheel.device, "a wheel that is not there is not opened" );
	report.expect ( os::win32_wheel_open ( wheels, 0x046D, 0xC24F, wheel ) && input.listed == 2, "the first of its maker and model is" );
	report.expect ( wheel_faking.shared == ( 1u | 8u ) && wheel_faking.acquired == 0, "it is asked for alone and in the background, and not taken before the game pulls" );
	os::win32_wheel_tell ( wheel, { 0.5f, 0.0f, 0.0f } );
	report.expect ( push.kind == 0x13541C20u && push.playing && push.level == -5000 && push.direction == 1 && push.lasting == 0xFFFFFFFFu && !center.made, "half a push to the right is a lasting force of 5000 from the left" );
	os::win32_wheel_tell ( wheel, { -1.0f, 0.25f, 0.0f } );
	report.expect ( push.level == 10000 && push.starts == 1 && center.kind == 0x13541C27u && center.level == 2500 && center.playing, "a new push changes the one that runs, and a spring joins it" );

	int32_t before = wheel_faking.calls_made;

	os::win32_wheel_tell ( wheel, { -1.0f, 0.25f, 0.0f } );
	report.same ( wheel_faking.calls_made, before, "the same again sends nothing" );
	os::win32_wheel_tell ( wheel, { 0.0f, 0.25f, 0.0f } );
	report.expect ( !push.playing && center.playing, "no push stops the push alone" );
	os::win32_wheel_close ( wheel );
	report.expect ( !center.playing && !push.made && !center.made && wheel_faking.acquired == 0 && wheel_faking.released == 1 && !wheel.device, "closing stops everything and gives the wheel back" );

}

void tests::a_wheel_another_program_took_is_pulled_again ( check& report ) {

	os::win32_wheel wheel;
	const wheel_faked& push = wheel_faking.effects [ 0 ];
	const wheel_faked& drag = wheel_faking.effects [ 1 ];

	wheel_faking = wheel_bench ( );
	wheel_faking.calls = &wheel_device_calls;
	wheel.device = &wheel_faking;
	os::win32_wheel_tell ( wheel, { 0.2f, 0.0f, 0.4f } );
	report.expect ( push.starts == 1 && drag.starts == 1 && drag.kind == 0x13541C28u, "a push and a drag run" );
	wheel_faking.lost = true;
	os::win32_wheel_tell ( wheel, { 0.3f, 0.0f, 0.4f } );
	report.expect ( wheel_faking.acquired == 2 && push.starts == 2 && push.level == -3000 && drag.starts == 2 && drag.level == 4000, "after the wheel was lost it is taken again and both start anew" );
	os::win32_wheel_close ( wheel );

}

#endif

void tests::wheels_tests ( suite& into ) {

#if defined ( _WIN32 )

	into.add ( "a_wheel_is_found_and_pulled", a_wheel_is_found_and_pulled );
	into.add ( "a_wheel_another_program_took_is_pulled_again", a_wheel_another_program_took_is_pulled_again );

#else

	( void ) into;

#endif

}