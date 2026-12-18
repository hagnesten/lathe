#pragma once

#include "tests/suite/suite.h"
#include "os/devices/sound_links/pulse_packets/pulse_packets.h"
#include "os/devices/sound_links/alsa_settings/alsa_settings.h"

namespace tests {

	os::pulse_reader sound_links_body ( const stock::list < uint8_t >& packet );

	void pulse_packets_frame_commands_and_tags ( check& report );

	void pulse_packets_read_back_what_a_server_writes ( check& report );

	void pulse_packets_ask_for_streams_in_every_version ( check& report );

	void pulse_packets_refuse_cut_and_broken_input ( check& report );

	void alsa_settings_choose_a_configuration ( check& report );

	void alsa_settings_convert_samples_and_names ( check& report );

	void sound_links_tests ( suite& into );

}