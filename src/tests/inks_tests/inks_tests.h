#pragma once

#include "tests/suite/suite.h"
#include "image/inks/inks.h"
#include "stock/containers/list/list.h"

#define INKS_TESTS_SHAPES 4
#define INKS_TESTS_DAMAGE 4000

namespace tests {

	enum class inks_shape : int32_t {

		NARROW,
		WIDE,
		STAGES,
		LIGHT

	};

	void inks_number ( stock::list < uint8_t >& out, double value, int32_t bytes );

	void inks_corner ( int32_t which, inks_shape shape, double* out );

	void inks_table ( inks_shape shape, stock::list < uint8_t >& out );

	void inks_make ( inks_shape shape, stock::list < uint8_t >& out );

	bool inks_near ( const image::inks_profile& profile, float cyan, float magenta, float yellow, float black, int32_t red, int32_t green, int32_t blue );

	void inks_follow_every_kind_of_table ( check& report );

	void inks_follow_curves ( check& report );

	void inks_color_jpeg_and_tiff ( check& report );

	void inks_survive_damage ( check& report );

	void inks_tests ( suite& into );

}