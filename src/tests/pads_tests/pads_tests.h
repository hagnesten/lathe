#pragma once

#include "tests/suite/suite.h"
#include "stock/essentials/integers/integers.h"

namespace tests {

	void pads_dualshock_blank ( uint8_t* report, bool bluetooth );

	void pads_dualsense_blank ( uint8_t* report, bool bluetooth );

	void pads_switch_blank ( uint8_t* report );

	int32_t pads_gamepad_descriptor ( uint8_t* out );

	uint32_t pads_next_random ( uint32_t& seed );

	void pads_skipped ( const char* test, const char* why );

	void pads_helpers_map_ranges_hats_and_names ( check& report );

	void pads_dualshock_usb_reads_every_control ( check& report );

	void pads_dualshock_bluetooth_checks_the_crc ( check& report );

	void pads_dualsense_reads_every_control_on_both_links ( check& report );

	void pads_switch_reads_buttons_sticks_motion_and_battery ( check& report );

	void a_pad_at_rest_learns_its_drift ( check& report );

	void hid_descriptor_reads_a_gamepad_layout ( check& report );

	void hid_descriptor_handles_signs_ranges_pushes_and_long_items ( check& report );

	void hid_descriptor_refuses_hostile_descriptors ( check& report );

	void hid_descriptor_survives_random_bytes ( check& report );

	void pads_generic_reads_every_button_hat_and_axis ( check& report );

	void pads_tests ( suite& into );

}