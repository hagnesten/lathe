#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "ink/drawing/drawing.h"

#define SWEEPS_PIECES_MOST 256
#define SWEEPS_POINTS_MOST 4194304
#define SWEEPS_TOLERANCE 0.03f

namespace ink {

	struct sweep_runs {

		stock::list < fonts::point > points;
		stock::list < int32_t > ends;
		stock::list < uint8_t > closed;

		void clear ( );

	};

	struct sweep_box {

		int32_t left = 0;
		int32_t top = 0;
		int32_t width = 0;
		int32_t height = 0;

	};

	float sweeps_length ( float x, float y );

	void sweeps_flatten ( const path& of, const fonts::placement& where, float tolerance, sweep_runs& out );

	void sweeps_place ( sweep_runs& runs, const fonts::placement& where );

	void sweeps_polygon ( sweep_runs& to, const fonts::point* corners, int32_t count );

	void sweeps_disk ( sweep_runs& to, fonts::point at, float radius, float tolerance );

	void sweeps_joint ( sweep_runs& to, const pen& with, fonts::point before, fonts::point at, fonts::point after, float tolerance );

	void sweeps_dash ( const sweep_runs& from, const pen& with, sweep_runs& out );

	void sweeps_stroke ( const sweep_runs& from, const pen& with, float tolerance, sweep_runs& out );

	bool sweeps_bounds ( const sweep_runs& runs, const sweep_box& within, sweep_box& out );

	void sweeps_cover ( const sweep_runs& runs, const sweep_box& box, bool odd, stock::list < float >& cells, stock::list < float >& out );

}