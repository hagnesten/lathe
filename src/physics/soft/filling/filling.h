#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"
#include "stock/math/vectors/vectors.h"
#include "physics/geometry/frames/frames.h"
#include "physics/soft/forms/forms.h"

#define FILLING_CELLS_MOST 32
#define FILLING_SIDES 8
#define FILLING_VOLUME_LEAST 1.0e-12f
#define FILLING_CREASE 0.7f

namespace physics {

	struct jelly {

		float mass = 1.0f;
		float stiffness = 20000.0f;
		float bulge = 0.4f;
		int32_t cells = 6;

		bool operator== ( const jelly& other ) const = default;

	};

	struct fill_surface {

		stock::list < stock::vector3 > points;
		stock::list < stock::vector2 > pictures;
		stock::list < int32_t > corners;
		stock::list < int32_t > looks;

	};

	struct fill_edge {

		int32_t ends [ 2 ] = { };
		stock::vector3 from;
		stock::vector3 to;

	};

	struct fill_side {

		int32_t points [ 3 ] = { };
		int32_t order [ 3 ] = { };

	};

	struct fill_grid {

		stock::vector3 from;
		float cell = 1.0f;
		int32_t wide [ 3 ] = { 1, 1, 1 };
		stock::list < uint8_t > cubes;
		stock::list < int32_t > nodes;
		stock::list < int32_t > firsts;

	};

	void filling_box ( stock::vector3 size, int32_t cells, fill_surface& out );

	void filling_ball ( stock::vector3 size, int32_t cells, fill_surface& out );

	int32_t filling_across ( float side, float cell );

	bool filling_body ( const fill_surface& from, const jelly& how, soft_form& out, stock::text& why );

	int32_t filling_cube ( const fill_grid& grid, stock::vector3 at );

	void filling_mark ( const fill_surface& from, fill_grid& grid );

	void filling_flood ( fill_grid& grid );

	void filling_cells ( fill_grid& grid, soft_form& out );

	bool filling_cell ( int32_t a, int32_t b, int32_t c, int32_t d, soft_form& out );

	void filling_weigh ( float mass, soft_form& out );

	soft_spot filling_spot ( const fill_grid& grid, const soft_form& form, stock::vector3 at );

	void filling_rim ( soft_form& out );

	void filling_touch ( const fill_surface& from, const fill_grid& grid, const stock::list < int32_t >& touches, soft_form& out );

	void filling_skin ( const fill_surface& from, const fill_grid& grid, soft_form& out );

}