#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "models/coarsening/coarsening.h"
#include "models/model/model.h"

#define FLAKING_TRIANGLES 128
#define FLAKING_TRIANGLES_LEAST 1024
#define FLAKING_GROUP 8
#define FLAKING_LEVELS_MOST 32
#define FLAKING_LOOK_AHEAD 64
#define FLAKING_WORTH 0.85f
#define FLAKING_ERROR_MOST 0.25f
#define FLAKING_TURNS 0.35f
#define FLAKING_WIDER 1.0001f
#define FLAKING_ENDLESS 1.0e30f
#define FLAKING_WORDS "flakes 1"

namespace models {

	struct flake_piece {

		stock::list < uint32_t > corners;
		float ball [ 4 ] = { };
		float own [ 4 ] = { };
		float parent [ 4 ] = { };
		float own_error = 0.0f;
		float parent_error = FLAKING_ENDLESS;

	};

	struct flake_side {

		int32_t other = 0;
		int32_t edges = 0;

	};

	struct flake_group {

		stock::list < int32_t > pieces;
		stock::list < flake_piece > made;
		coarse_mesh work;
		float ball [ 4 ] = { };
		float error = 0.0f;
		bool fine = false;

	};

	bool flaking_fits ( const model& made );

	void flaking_apply ( model& made );

	void flaking_ready ( model& made, const stock::text& path );

	void flaking_part ( model& made, model_part& part, coarse_welds& welds, float size );

	void flaking_split ( const model& made, const stock::list < uint32_t >& corners, stock::list < flake_piece >& out );

	void flaking_cut ( const stock::list < float >& middles, stock::list < int32_t >& order, int32_t first, int32_t count, const stock::list < uint32_t >& corners, stock::list < flake_piece >& out );

	void flaking_ball ( const model& made, const stock::list < uint32_t >& corners, float* out );

	void flaking_around ( const stock::list < flake_piece >& pieces, const stock::list < int32_t >& which, float* out );

	void flaking_sides ( const stock::list < flake_piece >& pieces, const stock::list < int32_t >& level, const coarse_welds& welds, stock::list < int32_t >& firsts, stock::list < flake_side >& out );

	void flaking_groups ( const stock::list < flake_piece >& pieces, const stock::list < int32_t >& level, const coarse_welds& welds, stock::list < flake_group >& out );

	int32_t flaking_nearest ( const stock::list < flake_piece >& pieces, const stock::list < int32_t >& level, const stock::list < bool >& taken, int32_t seed );

	void flaking_coarsen ( const model& made, const stock::list < flake_piece >& pieces, flake_group& group );

	void flaking_put ( model& made, const flake_piece& from );

	bool flaking_sound ( const model& made );

	bool flaking_pack ( const model& from, stock::list < uint8_t >& out );

	bool flaking_unpack ( const stock::list < uint8_t >& from, model& made );

}