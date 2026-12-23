#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/table/table.h"
#include "stock/strings/text/text.h"
#include "models/model/model.h"
#include "models/volumes/grids/grids.h"

#define SURFACING_SIDE 9
#define SURFACING_SAMPLES 729
#define SURFACING_CORNERS 8

namespace models {

	struct surfacing_cell {

		int32_t place [ 3 ] = { 0, 0, 0 };
		int32_t points = -1;

	};

	struct surfacing {

		const grid* from = nullptr;
		stock::list < surfacing_cell > cells;
		stock::table < uint64_t, int32_t > cell_of;
		stock::list < int32_t > points;
		stock::list < float > samples;
		double normals [ 9 ] = { };
		bool mirrored = false;
		int32_t base = 0;

	};

	bool volume_load ( const stock::text& path, model& out, stock::text& why );

	bool volume_read ( const uint8_t* bytes, int64_t size, model& out, stock::text& why );

	bool surfacing_build ( const grid& from, model& out, stock::text& why );

	void surfacing_turning ( surfacing& state );

	void surfacing_cells ( surfacing& state );

	void surfacing_sample ( surfacing& state, const surfacing_cell& cell );

	float surfacing_at ( const surfacing& state, int32_t x, int32_t y, int32_t z );

	bool surfacing_points ( surfacing& state, surfacing_cell& cell, model& out, stock::text& why );

	bool surfacing_point ( const surfacing& state, const surfacing_cell& cell, const int32_t* local, model_vertex& out );

	bool surfacing_faces ( surfacing& state, const surfacing_cell& cell, model& out, stock::text& why );

	int32_t surfacing_found ( const surfacing& state, int32_t x, int32_t y, int32_t z );

	void surfacing_quad ( const int32_t* corners, bool turned, model& out );

	double surfacing_apart ( const model_vertex& a, const model_vertex& b );

}