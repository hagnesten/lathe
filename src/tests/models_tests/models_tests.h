#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "stock/strings/text/text.h"

namespace tests {

	void models_read_gltf_with_a_data_buffer ( check& report );

	void models_read_glb_with_nodes_and_materials ( check& report );

	void models_refuse_broken_gltf ( check& report );

	void models_triangle_bytes ( stock::list < uint8_t >& out );

	stock::text models_triangle_json ( const char* buffer_uri, int32_t length, const char* extra );

	void models_glb ( const stock::text& json, const stock::list < uint8_t >& binary, stock::list < uint8_t >& out );

	void models_tests ( suite& into );

}