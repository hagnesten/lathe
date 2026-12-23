#pragma once

#include "os/windows/wheels/wheels.h"
#include "tests/suite/suite.h"

namespace tests {

#if defined ( _WIN32 )

	struct wheel_faked : os::win32_wheel_effect {

		uint32_t kind = 0;
		int32_t level = 0;
		int32_t direction = 0;
		uint32_t lasting = 0;
		int32_t starts = 0;
		bool made = false;
		bool playing = false;

	};

	struct wheel_bench : os::win32_wheel_device {

		wheel_faked effects [ PAD_PULLS ];
		uint32_t shared = 0;
		int32_t acquired = 0;
		int32_t calls_made = 0;
		int32_t released = 0;
		bool lost = false;

	};

	struct wheel_input_bench : os::win32_wheel_input {

		int32_t listed = 0;

	};

	extern wheel_bench wheel_faking;

	int32_t __stdcall wheel_fake_acquire ( os::win32_wheel_device* self );

	int32_t __stdcall wheel_fake_let_go ( os::win32_wheel_device* self );

	int32_t __stdcall wheel_fake_format ( os::win32_wheel_device* self, const os::win32_wheel_format* one );

	int32_t __stdcall wheel_fake_share ( os::win32_wheel_device* self, void* window, uint32_t how );

	uint32_t __stdcall wheel_fake_release ( os::win32_wheel_device* self );

	int32_t __stdcall wheel_fake_effect ( os::win32_wheel_device* self, const os::win32_guid* kind, const os::win32_wheel_plan* plan, os::win32_wheel_effect** out, void* outer );

	int32_t __stdcall wheel_fake_change ( os::win32_wheel_effect* self, const os::win32_wheel_plan* plan, uint32_t what );

	int32_t __stdcall wheel_fake_start ( os::win32_wheel_effect* self, uint32_t times, uint32_t flags );

	int32_t __stdcall wheel_fake_stop ( os::win32_wheel_effect* self );

	uint32_t __stdcall wheel_fake_drop ( os::win32_wheel_effect* self );

	int32_t __stdcall wheel_fake_list ( os::win32_wheel_input* self, uint32_t kind, os::win32_wheel_seen seen, void* given, uint32_t flags );

	int32_t __stdcall wheel_fake_open ( os::win32_wheel_input* self, const os::win32_guid* which, os::win32_wheel_device** out, void* outer );

	inline constexpr os::win32_wheel_effect_calls wheel_effect_calls = { { }, wheel_fake_drop, { }, wheel_fake_change, wheel_fake_start, wheel_fake_stop };

	inline constexpr os::win32_wheel_device_calls wheel_device_calls = { { }, wheel_fake_release, { }, wheel_fake_acquire, wheel_fake_let_go, { }, wheel_fake_format, nullptr, wheel_fake_share, { }, wheel_fake_effect };

	inline constexpr os::win32_wheel_input_calls wheel_input_calls = { { }, nullptr, wheel_fake_open, wheel_fake_list };

	void a_wheel_is_found_and_pulled ( check& report );

	void a_wheel_another_program_took_is_pulled_again ( check& report );

#endif

	void wheels_tests ( suite& into );

}