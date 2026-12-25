#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "models/forms/space/space.h"
#include "models/forms/surfaces/surfaces.h"

#define FORM_FACE_POINTS_MOST 262144
#define FORM_FACE_PASSES 12
#define FORM_FACE_FLIPS 6
#define FORM_FLIP_PASSES 512
#define FORM_THIN_SHARE 1.0e-6
#define FORM_FLIP_WORK 4000000
#define FORM_RING_MOST 65536
#define FORM_SEAM_STEPS 64
#define FORM_COARSE_MOST 16.0
#define FORM_BEND_LOOKS 4
#define FORM_THIN_MOST 20.0

namespace models {

	struct form_ring {

		stock::list < form_point > points;
		stock::list < form_spot > spots;
		double turned [ 2 ] = { 0.0, 0.0 };

	};

	struct form_corner {

		form_spot at;
		form_point point;
		form_point normal;

	};

	struct form_mesh {

		stock::list < form_corner > corners;
		stock::list < int32_t > triangles;

	};

	struct form_side {

		int32_t first = -1;
		int32_t second = -1;
		int32_t middle = -1;
		int32_t uses = 0;

	};

	struct form_facing {

		const form_surface* surface = nullptr;
		double reach = 0.0;
		double scales [ 2 ] = { 1.0, 1.0 };
		int32_t led = 0;
		stock::list < form_ring > rings;
		form_mesh made;
		stock::list < int32_t > ring;
		stock::list < double > cuts [ 2 ];

	};

	bool form_face ( const form_surface& surface, stock::list < form_ring >& rings, bool turned, int32_t led, double reach, form_mesh& out );

	bool form_face_flat ( const stock::list < form_ring >& rings, form_mesh& out );

	bool form_rings_thin ( const stock::list < form_ring >& rings );

	double form_cross_spots ( const form_spot& a, const form_spot& b, const form_spot& c );

	double form_ring_area ( const stock::list < form_spot >& spots );

	bool form_ring_holds ( const stock::list < form_spot >& spots, const form_spot& at );

	bool form_ring_meets ( const stock::list < form_spot >& spots, const form_spot& a, const form_spot& b );

	bool form_ring_spread ( form_facing& state, form_ring& ring );

	void form_ring_shift ( form_ring& ring, int32_t side, double by );

	void form_ring_turn_back ( form_ring& ring );

	void form_ring_start ( form_ring& ring, int32_t from );

	void form_seam ( form_facing& state, const form_spot& a, const form_spot& b, form_ring& out );

	bool form_rings_whole ( form_facing& state );

	bool form_ring_through ( const form_facing& state, const form_ring& ring );

	void form_ball_turn ( form_facing& state, const stock::list < form_ring >& given, form_surface& ball );

	bool form_seam_crosses ( const form_ring& ring, int32_t side, double turn, const form_spot& a, const form_spot& b );

	void form_band_pick ( const form_facing& state, int32_t side, const form_ring& first, bool raised, form_ring& second );

	bool form_rings_join ( form_facing& state, int32_t side );

	bool form_rings_place ( form_facing& state );

	void form_edges_measure ( form_facing& state );

	void form_bends ( form_facing& state );

	int32_t form_corner_add ( form_facing& state, const form_spot& at, const form_point* point );

	bool form_rings_bridge ( form_facing& state );

	void form_ears ( form_facing& state );

	uint64_t form_side_key ( int32_t a, int32_t b );

	void form_sides ( const form_mesh& made, stock::table < uint64_t, form_side >& out );

	void form_flips ( form_facing& state, int32_t passes );

	bool form_round_holds ( const form_facing& state, int32_t a, int32_t b, int32_t c, int32_t d );

	double form_strayed ( const form_touch& touch, const form_point& flat );

	int32_t form_cuts_between ( const stock::list < double >& cuts, double a, double b );

	bool form_refine ( form_facing& state );

}