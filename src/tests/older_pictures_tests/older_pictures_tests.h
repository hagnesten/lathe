#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "image/picture/picture.h"

namespace tests {

	void pcx_put ( stock::list < uint8_t >& into, int32_t bits, int32_t planes, int32_t width, int32_t height, int32_t line );

	void iff_put_chunk ( stock::list < uint8_t >& into, const char* name, const stock::list < uint8_t >& data );

	void iff_put ( stock::list < uint8_t >& into, const char* kind, int32_t width, int32_t height, int32_t planes, int32_t mask, int32_t packing, uint32_t mode, const stock::list < uint8_t >& colors, const stock::list < uint8_t >& body );

	void pict_put_box ( stock::list < uint8_t >& into, int32_t top, int32_t left, int32_t bottom, int32_t right );

	void pict_put_head ( stock::list < uint8_t >& into, int32_t width, int32_t height );

	void pict_put_pixels ( stock::list < uint8_t >& into, int32_t code, int32_t line, int32_t width, int32_t height, int32_t packing, int32_t bits, int32_t parts );

	void pict_put_places ( stock::list < uint8_t >& into, int32_t width, int32_t height, int32_t top, int32_t left, int32_t bottom, int32_t right );

	void pict_put_two_bands ( stock::list < uint8_t >& into );

	void pcx_reads_every_depth ( check& report );

	void iff_reads_planes_and_modes ( check& report );

	void pict_put_shape ( stock::list < uint8_t >& into, int32_t code, int32_t top, int32_t left, int32_t bottom, int32_t right );

	void pict_put_drawing ( stock::list < uint8_t >& into );

	void quick_put_head ( stock::list < uint8_t >& into, const char* name, int32_t width, int32_t height, int32_t depth, const stock::list < uint32_t >& colors );

	void pict_put_coded ( stock::list < uint8_t >& into, int32_t width, int32_t height, uint32_t scale, const stock::list < uint8_t >& head, const stock::list < uint8_t >& coded );

	bool pict_shows ( const image::picture& made, int32_t from, const char* rows );

	void pict_reads_the_pictures_inside ( check& report );

	void pict_draws_shapes ( check& report );

	void pict_reads_coded_pictures ( check& report );

	void older_pictures_survive_damage ( check& report );

	void older_pictures_tests ( suite& into );

}