#pragma once

#include "tests/suite/suite.h"
#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define UNPACKING_TESTS_FUZZ 4000

namespace tests {

	void unpacking_plane ( const uint8_t* plane, int32_t room, int32_t control, bool newer, stock::list < uint8_t >& out );

	void unpacking_pack ( const stock::list < uint8_t >& raw, int32_t stride, bool newer, stock::list < uint8_t >& out );

	void unpacking_gltf ( stock::list < uint8_t >& file );

	void unpacking_reads_attributes ( check& report );

	void unpacking_reads_triangles_and_sequences ( check& report );

	void unpacking_turns_filters_back ( check& report );

	void unpacking_reads_a_packed_gltf ( check& report );

	void unpacking_survives_damage ( check& report );

	void unpacking_tests ( suite& into );

}