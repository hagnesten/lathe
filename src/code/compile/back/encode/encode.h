#pragma once

#include "code/compile/back/machine/machine.h"

#define ENCODE_RELATIVE 0
#define ENCODE_SECTION_RELATIVE 1
#define ENCODE_THREAD_SLOT 2

namespace code {

	struct encode_fixup {

		int32_t offset = 0;
		int32_t symbol = -1;
		int32_t label = -1;
		int64_t addend = 0;
		bool short_jump = false;
		uint8_t kind = 0;

	};

	struct encoded_place {

		int32_t offset = 0;
		int32_t place = -1;

	};

	enum class frame_move : uint8_t {

		PUSHED,
		GROWN,
		BASED,
		LEAVING,
		SHRUNK,
		POPPED,
		LEFT,
		SAVED,
		RESTORED

	};

	struct encoded_move {

		int32_t offset = 0;
		frame_move move = frame_move::GROWN;
		int32_t reg = -1;
		int64_t depth = 0;

	};

	struct encoded_guard {

		int32_t start = 0;
		int32_t end = 0;
		int32_t guard = -1;

	};

	struct encode_output {

		stock::list < encoded_place > places;
		stock::list < encoded_move > moves;
		stock::list < encoded_guard > guards;
		stock::list < int32_t > leaves;
		stock::list < uint8_t > bytes;
		stock::list < encode_fixup > fixups;

	};

	void encode_byte ( encode_output& out, uint8_t value );

	void encode_value ( encode_output& out, int64_t value, int32_t size );

}