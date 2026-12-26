#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"

#define WEBS_POINTS_MOST 2048
#define WEBS_CORNERS_MOST ( 3 * 4096 )
#define WEBS_HEAD_BYTES 4
#define WEBS_POINT_BYTES 8
#define WEBS_CORNER_BYTES 2
#define WEBS_LEAST 1.0e-7
#define WEBS_NEAR 1.0e-3
#define WEBS_PASSES_MOST 256

namespace animation {

	struct web {

		stock::list < stock::vector2 > points;
		stock::list < int32_t > corners;
		float stretch = 1.0f;

	};

	struct web_share {

		int32_t from [ 3 ] = { 0, 0, 0 };
		float part [ 3 ] = { 1.0f, 0.0f, 0.0f };

	};

	struct web_side {

		int32_t from = 0;
		int32_t to = 0;
		int32_t beyond = 0;
		int32_t corner = 0;

	};

	double webs_turn ( stock::vector2 a, stock::vector2 b, stock::vector2 c );

	bool webs_cross ( stock::vector2 a, stock::vector2 b, stock::vector2 c, stock::vector2 d );

	uint64_t webs_key ( int32_t from, int32_t to );

	void webs_sides ( const web& of, stock::list < web_side >& out );

	bool webs_whole ( const web& of, stock::text& why );

	bool webs_sound ( const web& of, stock::text& why );

	int32_t webs_find ( const web& of, stock::vector2 at, web_share& out );

	bool webs_near ( const web& of, stock::vector2 at, float reach, int32_t& which );

	bool webs_open ( const web& of, const stock::list < web_side >& sides, int32_t from, int32_t to, stock::vector2 at );

	bool webs_beside ( const web& of, stock::vector2 at, web_side& out );

	void webs_split ( web& of, int32_t corner, const web_share& share );

	bool webs_add ( web& of, stock::vector2 at, web_share& out, stock::text& why );

	bool webs_move ( web& of, int32_t which, stock::vector2 at );

	bool webs_fits ( const web& of, int32_t which );

	bool webs_remove ( web& of, int32_t which, stock::list < int32_t >& kept, stock::text& why );

	void webs_chain ( stock::list < web_side >& around, stock::list < int32_t >& out, bool& closed );

	bool webs_ear ( const web& of, const stock::list < int32_t >& chain, int32_t at, bool closed );

	void webs_clip ( web& of, stock::list < int32_t >& chain, bool closed );

	void webs_tidy ( web& of, stock::list < int32_t >& kept );

	bool webs_flips ( const web& of, int32_t a, int32_t b, int32_t c, int32_t d );

	void webs_relax ( web& of );

	void webs_around ( const web& of, int32_t which, stock::list < int32_t >& out );

	void webs_grid ( uint32_t columns, uint32_t rows, web& out );

	void webs_carry ( const web& from, const stock::list < web_side >& sides, stock::vector2 at, web_share& out );

	void webs_encode ( const web& of, stock::list < uint8_t >& out );

	bool webs_decode ( const uint8_t* bytes, int32_t size, web& out, stock::text& why );

}