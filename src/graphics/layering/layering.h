#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/writer/writer.h"
#include "gpu/resources/resources.h"
#include "graphics/materials/materials.h"

#define LAYERING_PICTURES ( MATERIAL_LAYERS * MESH_MATERIAL_PICTURES + 1 )
#define LAYERING_VALUE_BYTES ( MATERIAL_LAYERS * MATERIALS_VALUE_BYTES + 16 )

namespace graphics {

	struct layering_values {

		material_values layers [ MATERIAL_LAYERS ];
		float edge [ 4 ] = { };

	};

	static_assert ( sizeof ( layering_values ) == LAYERING_VALUE_BYTES, "the values are read as an array of float4 by the shader" );

	extern const char* const layering_plain_source;

	extern const char* const layering_picture_names [ MESH_MATERIAL_PICTURES ];

	void layering_source ( stock::writer& out );

	void layering_values_of ( const models::material& look, layering_values& out );

	stock::text layering_binding ( int32_t picture );

	void layering_gather ( mesh_drawer& drawer, const models::material& look );

	void layering_pictures ( const mesh_drawer& drawer, const models::material& look, uint32_t* out );

}