#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/codecs/packing/packing.h"
#include "sdk/lathe/lathe.h"

#define INPUTS_BYTES 188
#define INPUTS_BASE 24
#define INPUTS_EVENT_BYTES 20
#define INPUTS_RING 128
#define INPUTS_REPEAT_MOST 8
#define INPUTS_FRACTION_ONE 65536.0

namespace net {

	struct input_command {

		int64_t tick = 0;
		uint8_t bytes [ INPUTS_BYTES ] = { };
		uint16_t fraction = 0;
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

	void inputs_start ( input_ring& of );

	void inputs_put ( input_ring& of, const input_command& one );

	const input_command* inputs_at ( const input_ring& of, int64_t tick );

	void inputs_write ( stock::pack_writer& out, uint32_t snapshot, uint32_t snapshot_bits, const input_ring& from, int64_t newest, int32_t repeat );

	bool inputs_read ( stock::pack_reader& in, input_message& out );

	double inputs_fraction ( uint16_t fraction );

	uint16_t inputs_fraction_of ( double part );

}