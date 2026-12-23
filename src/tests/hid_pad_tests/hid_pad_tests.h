#pragma once

#include "tests/suite/suite.h"
#include "os/devices/pads/hid_pad/hid_pad.h"

namespace tests {

	struct hid_pad_bench {

		os::hid_pad pad;
		os::pad_info info;
		os::pad_state state;
		stock::list < os::hid_datum > data;

		void axis ( uint32_t usage, int32_t least, int32_t most, int32_t bits );

		void buttons ( int32_t count );

		void describe ( uint32_t application, uint16_t vendor, uint16_t product );

		bool take ( );

		void set ( int32_t control, uint32_t value );

		float at ( os::pad_axis which );

	};

	void a_flight_stick_flies ( check& report );

	void a_wheel_steers_and_its_pedals_press ( check& report );

	void a_plain_pad_reads_by_its_own_description ( check& report );

	void odd_descriptions_and_reports_stay_in_range ( check& report );

	void rumble_is_written_for_each_pad_and_link ( check& report );

	void lights_and_trigger_feel_are_written ( check& report );

	void a_switch_pad_is_asked_for_full_reports ( check& report );

	void hid_pad_tests ( suite& into );

}