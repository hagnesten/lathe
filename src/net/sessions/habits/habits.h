#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/writer/writer.h"
#include "input/pressing/pressing.h"
#include "sdk/lathe/lathe.h"

#define HABITS_IN_A_ROW 12
#define HABITS_SPREAD 2000000ll
#define HABITS_LONGEST 1000000000ll
#define HABITS_SWAP_LONGEST 200000000ll
#define HABITS_AXES 2
#define HABITS_KEPT 64

namespace net {

	struct habit {

		int64_t lengths [ HABITS_IN_A_ROW ] = { };
		int32_t next = 0;
		int32_t count = 0;

	};

	struct odd_timing {

		int64_t tick = 0;
		int32_t slot = 0;
		uint32_t kind = lathe::ODD_PRESSES;
		uint32_t action = 0;
		int64_t length = 0;
		int64_t spread = 0;

	};

	struct habits {

		int64_t pressed [ PRESSING_BITS ] = { };
		habit presses [ PRESSING_BITS ];
		habit holds [ PRESSING_BITS ];
		habit swaps [ HABITS_AXES ];
		float side [ HABITS_AXES ] = { };
		int64_t stopped [ HABITS_AXES ] = { };

	};

	void habits_read ( habits& of, const lathe::input& given, uint32_t whole, int64_t start, int64_t length, stock::list < odd_timing >& out );

	void habits_move ( habits& of, lathe::vector2 move, int64_t time, stock::list < odd_timing >& out );

	void habits_add ( habit& of, int64_t length, int64_t longest, uint32_t kind, uint32_t action, stock::list < odd_timing >& out );

	void habits_forget ( habits& of );

	void habits_say ( const odd_timing& one, stock::writer& out );

}