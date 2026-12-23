#pragma once

#include "stock/essentials/integers/integers.h"
#include "sdk/lathe/lathe.h"

#define PHONING_KEPT 10000000000ll
#define PHONING_DEGREES 57.295779513082321

namespace play {

	struct phoning_state {

		bool here = false;
		uint32_t told = 0;
		int64_t asked [ lathe::PHONE_SENSES ] = { };
		int64_t placed = 0;
		lathe::phone_look known;

	};

	void phoning_look ( void* given, uint32_t which, lathe::phone_look& out );

	void phoning_begin ( phoning_state& of, bool here );

	uint32_t phoning_wanted ( const phoning_state& of, int64_t now );

	void phoning_refuse ( phoning_state& of, uint32_t which );

	bool phoning_place ( phoning_state& of, const double ( &given ) [ 4 ], int64_t now );

	void phoning_head ( phoning_state& of, double degrees );

	double phoning_facing ( double alpha, double beta, double gamma, double turned );

}