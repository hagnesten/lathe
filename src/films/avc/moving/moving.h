#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/avc/state/state.h"

namespace films {

	enum class avc_shape : uint8_t {

		WHOLE,
		ROWS,
		COLUMNS

	};

	struct avc_twin {

		const avc_square* square = nullptr;
		int32_t block = 0;
		int32_t turn = 0;

	};

	avc_near avc_near_at ( const avc_decoder& of, const avc_walk& in, int32_t list, int32_t x, int32_t y );

	void avc_near_three ( const avc_decoder& of, const avc_walk& in, int32_t list, int32_t x, int32_t y, int32_t wide, avc_near* out );

	avc_move avc_move_middle ( const avc_near* near, int32_t ref );

	avc_move avc_move_guess ( const avc_decoder& of, const avc_walk& in, int32_t list, int32_t ref, int32_t x, int32_t y, int32_t wide, avc_shape shape );

	void avc_move_fill ( avc_square& to, int32_t list, int32_t x, int32_t y, int32_t wide, int32_t high, avc_move move );

	void avc_skip_move ( const avc_decoder& of, avc_walk& in );

	avc_source avc_ref_source ( const avc_decoder& of, const avc_walk& in, int32_t list, int32_t ref );

	int32_t avc_ref_who ( const avc_decoder& of, const avc_walk& in, int32_t list, int32_t ref );

	void avc_who_fill ( const avc_decoder& of, avc_walk& in );

	int32_t avc_nearer_half ( const avc_decoder& of, const avc_picture& picture );

	avc_twin avc_twin_find ( const avc_decoder& of, const avc_walk& in, int32_t x, int32_t y );

	void avc_guess_whole ( const avc_decoder& of, avc_walk& in, int32_t parts );

	void avc_guess_beside ( const avc_decoder& of, avc_walk& in, int32_t parts );

	bool avc_twin_still ( const avc_decoder& of, const avc_walk& in, const avc_twin& twin );

	void avc_guess_between ( const avc_decoder& of, avc_walk& in, int32_t parts );

	int32_t avc_twin_ref ( const avc_decoder& of, const avc_walk& in, int32_t who, int32_t turn );

	int32_t avc_order_near ( const avc_decoder& of, const avc_walk& in );

	int32_t avc_order_between ( int32_t now, int32_t before, int32_t after );

}