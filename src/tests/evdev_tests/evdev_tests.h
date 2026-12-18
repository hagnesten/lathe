#pragma once

#include "tests/suite/suite.h"
#include "os/devices/pads/evdev/evdev.h"

namespace tests {

	void evdev_test_range ( os::evdev_abilities& abilities, int32_t code, int32_t least, int32_t most, int32_t value );

	os::evdev_abilities evdev_test_xbox ( );

	os::evdev_event evdev_test_event ( uint16_t type, uint16_t code, int32_t value );

	void evdev_finds_pads_and_passes_over_other_devices ( check& report );

	void evdev_names_buttons_by_position ( check& report );

	void evdev_reads_sticks_triggers_and_the_hat ( check& report );

	void evdev_rebuilds_the_state_after_dropped_events ( check& report );

	void evdev_describes_wheels_sticks_and_extra_buttons ( check& report );

	void evdev_unpacks_events_and_makes_rumble ( check& report );

	void evdev_tests ( suite& into );

}