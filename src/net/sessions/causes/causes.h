#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/codecs/packing/packing.h"
#include "stock/containers/list/list.h"
#include "net/prediction/inputs/inputs.h"

#define CAUSES_TICKS_MOST 65536
#define CAUSES_EACH_MOST 65536
#define CAUSES_TICK_MOST 0x7FFFFFFFFFFFull
#define CAUSES_SLOT_MOST 0xFFFFull
#define CAUSES_KIND_BITS 3

namespace net {

	enum class cause_kind : uint8_t {

		SAT,
		LEFT,
		LOST,
		INPUT,
		REQUEST,
		LENT,
		LATE

	};

	struct cause {

		cause_kind kind = cause_kind::SAT;
		int32_t slot = -1;
		bool host = false;
		input_command command;
		stock::list < uint8_t > bytes;

	};

	struct cause_tick {

		int64_t tick = 0;
		stock::list < cause > causes;

	};

	struct cause_log {

		bool on = false;
		stock::list < cause > now;
		stock::list < cause_tick > kept;

	};

	cause* causes_add ( cause_log& of, cause_kind kind, int32_t slot );

	void causes_end ( cause_log& of, int64_t tick );

	const lathe::input* causes_before ( const stock::list < cause_tick >& of, int32_t at, int32_t count, int32_t slot );

	void causes_write ( const stock::list < cause_tick >& of, stock::list < uint8_t >& out );

	bool causes_read ( const stock::list < uint8_t >& bytes, stock::list < cause_tick >& out );

	bool causes_take ( stock::pack_reader& in, stock::list < cause_tick >& out );

}