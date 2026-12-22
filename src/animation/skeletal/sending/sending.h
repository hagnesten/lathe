#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/codecs/packing/packing.h"
#include "animation/skeletal/animators/animators.h"

#define SENDING_STATE_BITS 6

static_assert ( MACHINES_STATES_MOST <= 1 << SENDING_STATE_BITS );

namespace animation {

	void sending_machine_write ( const machine& made, const animator_input& input, const animator_run& run, stock::pack_writer& out );

	bool sending_machine_read ( const machine& made, stock::pack_reader& from, animator_input& input, animator_run& run );

	void sending_plain_write ( const shelf_model& model, const animator_input& input, stock::pack_writer& out );

	bool sending_plain_read ( const shelf_model& model, stock::pack_reader& from, animator_input& input );

	void sending_play_write ( const animator_input& input, stock::pack_writer& out );

	void sending_play_read ( stock::pack_reader& from, animator_input& input );

	float sending_number_read ( stock::pack_reader& from, float least, float most );

	int32_t sending_state_read ( stock::pack_reader& from, const machine_layer& layer );

	int32_t sending_clip_read ( const shelf_model& model, stock::pack_reader& from );

}