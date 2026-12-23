#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/codecs/packing/packing.h"
#include "sdk/lathe/lathe.h"

#define INPUTS_RING 128
#define INPUTS_REPEAT_MOST 8
#define INPUTS_FRACTION_ONE 65536.0
#define INPUTS_MOVE_ONE 32767.0
#define INPUTS_YAW_BITS 21
#define INPUTS_PITCH_BITS 20
#define INPUTS_ACTION_BITS 6
#define INPUTS_COUNT_BITS 6
#define INPUTS_LOST_MOST 255
#define INPUTS_VIEW_MOST 4096
#define INPUTS_TICK_MOST 0x7FFFFFFFFFFFll

namespace net {

	struct input_command {

		int64_t tick = 0;
		int64_t jumped = 0;
		lathe::input given;
		int64_t view_tick = 0;
		uint16_t view_fraction = 0;
		bool used = false;

	};

	struct input_ring {

		stock::list < input_command > slots;

	};

	struct input_message {

		uint32_t snapshot = 0;
		uint32_t snapshot_bits = 0;
		stock::list < input_command > commands;

	};

	void inputs_start ( input_ring& of, int32_t ticks = INPUTS_RING );

	void inputs_put ( input_ring& of, const input_command& one );

	const input_command* inputs_at ( const input_ring& of, int64_t tick );

	void inputs_write ( stock::pack_writer& out, uint32_t snapshot, uint32_t snapshot_bits, const input_ring& from, int64_t newest, int32_t repeat );

	bool inputs_read ( stock::pack_reader& in, input_message& out );

	bool inputs_serial_fits ( int64_t tick, int64_t jumped );

	void inputs_pack ( stock::pack_writer& out, const lathe::input& given, const lathe::input* before );

	bool inputs_unpack ( stock::pack_reader& in, const lathe::input* before, lathe::input& out );

	void inputs_pack_move ( stock::pack_writer& out, lathe::vector2 move );

	lathe::vector2 inputs_unpack_move ( stock::pack_reader& in );

	void inputs_pack_axes ( stock::pack_writer& out, const float* axes );

	void inputs_unpack_axes ( stock::pack_reader& in, float* axes );

	void inputs_pack_aim ( stock::pack_writer& out, lathe::vector2 aim );

	lathe::vector2 inputs_unpack_aim ( stock::pack_reader& in );

	bool inputs_same ( lathe::vector2 a, lathe::vector2 b );

	void inputs_settle ( lathe::input& of );

	double inputs_fraction ( uint16_t fraction );

	uint16_t inputs_fraction_of ( double part );

}