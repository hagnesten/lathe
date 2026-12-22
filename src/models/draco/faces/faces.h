#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "models/draco/symbols/symbols.h"

#define DRACO_STANDARD 0
#define DRACO_VALENCE 2
#define DRACO_CUT 0
#define DRACO_SPLIT 1
#define DRACO_LEFT 3
#define DRACO_RIGHT 5
#define DRACO_END 7
#define DRACO_VALENCE_LEAST 2
#define DRACO_VALENCE_MOST 7
#define DRACO_CONTEXTS 6
#define DRACO_STEPS 64
#define DRACO_SEAMS_MOST 134217728ll

namespace models {

	struct draco_table {

		stock::list < int32_t > vertex_of;
		stock::list < int32_t > corner_of;
		stock::list < uint8_t > seams;
		stock::list < uint8_t > edges;

	};

	struct draco_split {

		int32_t source = 0;
		int32_t split = 0;
		bool right = false;

	};

	struct draco_faces {

		int32_t faces = 0;
		int32_t points = 0;
		stock::list < int32_t > opposites;
		stock::list < int32_t > point_of;
		draco_table base;
		stock::list < draco_table > parts;
		stock::list < uint8_t > open;

		int32_t across ( const draco_table& table, int32_t corner ) const;

		int32_t swing_left ( const draco_table& table, int32_t corner ) const;

		int32_t swing_right ( const draco_table& table, int32_t corner ) const;

	};

	struct draco_walk {

		draco_faces* made = nullptr;
		int32_t way = DRACO_STANDARD;
		int32_t symbols = 0;
		int32_t done = 0;
		int32_t vertices = 0;
		int32_t context = -1;
		int64_t steps = 0;
		stock::list < int32_t > active;
		stock::list < draco_split > splits;
		stock::list < int32_t > waiting;
		stock::list < int32_t > valences;
		stock::list < stock::list < uint32_t > > contexts;
		draco_bits bits;
		draco_flags starts;

		int32_t symbol ( );

		int32_t rim ( int32_t corner, bool back );

		bool join ( int32_t a, int32_t b );

		bool face ( int32_t vertex, int32_t next, int32_t previous );

		bool step ( int32_t symbol );

		bool merge ( int32_t from, int32_t into, int32_t corner );

		bool close ( );

	};

	int32_t draco_next ( int32_t corner );

	int32_t draco_previous ( int32_t corner );

	bool draco_listed ( draco_bytes& in, int32_t faces_most, int32_t points_most, draco_faces& out );

	bool draco_woven ( draco_bytes& in, int32_t faces_most, draco_faces& out );

	bool draco_split_list ( draco_bytes& in, draco_walk& walk );

	void draco_seams ( draco_faces& made, stock::list < draco_flags >& flags );

	bool draco_part_table ( const draco_faces& made, draco_table& table );

	bool draco_points ( draco_faces& made );

}