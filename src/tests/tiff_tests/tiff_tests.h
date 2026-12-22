#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"

#define TIFF_TESTS_WIDE 21
#define TIFF_TESTS_HIGH 18

namespace tests {

	struct tiff_maker {

		bool big = false;
		bool wide = false;
		bool tiled = false;
		stock::list < int32_t > tags;
		stock::list < int32_t > types;
		stock::list < stock::list < uint64_t > > values;
		stock::list < stock::list < uint8_t > > chunks;

		void number ( stock::list < uint8_t >& into, uint64_t value, int32_t bytes ) const;

		void tag ( int32_t which, int32_t type, uint64_t value );

		void many ( int32_t which, int32_t type, const uint64_t* from, int32_t count );

		void basics ( int32_t across, int32_t down, int32_t bits, int32_t samples, int32_t look, int32_t packing );

		void finish ( stock::list < uint8_t >& out );

	};

	void tiff_put_codes ( const stock::list < uint8_t >& from, stock::list < uint8_t >& out );

	void tiff_put_runs ( const stock::list < uint8_t >& from, stock::list < uint8_t >& out );

	void tiff_pack ( const stock::list < uint8_t >& from, int32_t packing, stock::list < uint8_t >& out );

	void tiff_color_file ( const image::picture& from, int32_t packing, int32_t guess, int32_t shape, tiff_maker& made );

	void tiff_float_file ( const float* from, int32_t count, int32_t bits, bool guessed, bool big, stock::list < uint8_t >& out );

	void tiff_reads_every_packing_and_shape ( check& report );

	void tiff_reads_every_depth ( check& report );

	void tiff_reads_floats ( check& report );

	void tiff_reads_inks_and_spread_colors ( check& report );

	void tiff_reads_jpeg_strips ( check& report );

	void tiff_survives_damage ( check& report );

	void tiff_tests ( suite& into );

}