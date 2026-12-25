#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/vectors/vectors.h"
#include "models/packing/packing.h"

#define UNFOLDING_NONE -1
#define UNFOLDING_FAR 2147483647
#define UNFOLDING_BINS 16
#define UNFOLDING_TURNS 64
#define UNFOLDING_CELLS 128
#define UNFOLDING_TOUCH 0.001f
#define UNFOLDING_FLAT 0.000000000001f
#define UNFOLDING_TURN 0.7f
#define UNFOLDING_TURN_LEAST 0.05f
#define UNFOLDING_WIDEST 1000000.0f

namespace models {

	struct unfold_piece {

		stock::vector3 across;
		stock::vector3 up;
		stock::vector3 facing;
		stock::vector2 low;
		stock::vector2 size;
		int32_t first = 0;
		int32_t count = 0;

	};

	struct unfolded {

		stock::list < int32_t > piece_of;
		stock::list < int32_t > order;
		stock::list < unfold_piece > pieces;

	};

	struct unfold_face {

		stock::vector3 normal;
		float area = 0.0f;
		int32_t beside [ 3 ] = { UNFOLDING_NONE, UNFOLDING_NONE, UNFOLDING_NONE };

	};

	struct unfold_edge {

		int32_t low = 0;
		int32_t high = 0;
		int32_t corner = 0;

	};

	struct unfold_mark {

		int32_t piece = UNFOLDING_NONE;
		int32_t face = 0;
		int32_t x = 0;
		int32_t y = 0;
		int32_t next = UNFOLDING_NONE;

	};

	struct unfold_places_before {

		const stock::vector3* at = nullptr;

		bool operator ( ) ( int32_t a, int32_t b ) const;

	};

	struct unfold_faces_before {

		const unfold_face* faces = nullptr;

		bool operator ( ) ( int32_t a, int32_t b ) const;

	};

	struct unfolding {

		const stock::vector3* at = nullptr;
		unfolded* out = nullptr;
		float turn = UNFOLDING_TURN;
		float cell = 0.0f;
		stock::list < unfold_face > faces;
		stock::list < int32_t > places;
		stock::list < int32_t > heads;
		stock::list < unfold_mark > marks;
		stock::list < int32_t > waiting [ UNFOLDING_BINS ];

	};

	bool unfolding_make ( float turn, const stock::list < stock::vector3 >& corners, unfolded& out );

	stock::vector2 unfolding_wide ( const unfold_piece& piece, const stock::matrix4& place );

	void unfolding_rect ( const unfold_piece& piece, stock::vector2 fine, pack_rect& out );

	stock::vector2 unfolding_corner ( const unfold_piece& piece, const pack_rect& rect, stock::vector2 fine, stock::vector3 at );

	void unfolding_split ( const unfolded& from, stock::list < uint32_t >& indices, int32_t vertices, stock::list < int32_t >& added );

	bool unfolding_edge_before ( const unfold_edge& a, const unfold_edge& b );

	void unfolding_weld ( unfolding& work, int32_t corners );

	void unfolding_join ( unfolding& work );

	void unfolding_grow ( unfolding& work, int32_t seed );

	void unfolding_ask ( unfolding& work, const unfold_piece& piece, int32_t face );

	void unfolding_flat ( const unfolding& work, const unfold_piece& piece, int32_t face, stock::vector2* out );

	uint32_t unfolding_slot ( const unfolding& work, int32_t piece, int32_t x, int32_t y );

	void unfolding_cells ( const unfolding& work, const stock::vector2* flat, int32_t* low, int32_t* high );

	bool unfolding_apart ( const stock::vector2* a, const stock::vector2* b, float touch );

	bool unfolding_free ( const unfolding& work, const unfold_piece& piece, int32_t number, const stock::vector2* flat );

	void unfolding_mark ( unfolding& work, int32_t number, int32_t face, const stock::vector2* flat );

	void unfolding_bounds ( const unfolding& work, const unfold_piece& piece, stock::vector2 along, stock::vector2& low, stock::vector2& high );

	void unfolding_turn ( const unfolding& work, unfold_piece& piece, int32_t number );

	void unfolding_adopt ( unfolding& work );

}