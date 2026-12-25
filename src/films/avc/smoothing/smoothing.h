#pragma once

#include "stock/essentials/integers/integers.h"
#include "films/avc/state/state.h"

namespace films {

	extern const uint8_t avc_edge_steps [ 52 ];

	extern const uint8_t avc_edge_slopes [ 52 ];

	extern const uint8_t avc_edge_limits [ 52 ] [ 3 ];

	struct avc_cut {

		int32_t strengths [ 16 ] = { };
		const avc_square* others [ 16 ] = { };
		int32_t inner = 0;
		int32_t shift = 0;
		int32_t scale = 1;
		bool down = false;

	};

	void avc_square_smooth ( avc_decoder& of, int32_t x, int32_t y );

	void avc_beside_loose ( const avc_decoder& of, avc_walk& in );

	int32_t avc_moves_apart ( const avc_square& a, int32_t from, const avc_square& b, int32_t to, int32_t limit );

	bool avc_move_apart ( const avc_move& a, const avc_move& b, int32_t limit );

	int32_t avc_edge_strength ( const avc_square& a, int32_t from, const avc_square& b, int32_t to, int32_t inside, bool mixed );

	void avc_cut_left ( const avc_decoder& of, const avc_walk& in, avc_cut& out );

	bool avc_cut_above ( const avc_decoder& of, const avc_walk& in, int32_t half, avc_cut& out );

	void avc_cut_inner ( const avc_walk& in, int32_t edge, bool down, avc_cut& out );

	bool avc_cut_empty ( const avc_cut& cut );

	void avc_cut_smooth ( avc_decoder& of, const avc_walk& in, const avc_cut& cut );

	void avc_cut_plane ( avc_decoder& of, const avc_walk& in, const avc_cut& cut, int32_t plane, int32_t at );

	void avc_edge_smooth ( uint16_t* at, int64_t across, int64_t along, int32_t count, int32_t strength, int32_t quant, const avc_head& head, int32_t depth, bool thin );

	void avc_edge_soft ( uint16_t* at, int64_t across, int32_t limit, int32_t slope, int32_t most, bool thin );

	void avc_edge_strong ( uint16_t* at, int64_t across, int32_t step, int32_t slope, bool thin );

}