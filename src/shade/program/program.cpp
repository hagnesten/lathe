#include "shade/program/program.h"

bool shade::compile ( const request& from, result& into ) {

	error missing;

	into.errors.clear ( );
	into.words.clear ( );
	into.reflect = reflection ( );
	missing.file = stock::text ( from.file );
	missing.line = 1;
	missing.column = 1;
	missing.message = stock::text ( "the shader compiler is not built yet" );
	into.errors.push ( stock::move ( missing ) );

	return false;

}

const char* shade::stage_name ( stage of ) {

	const char* names [ static_cast < int32_t > ( stage::COUNT ) ] = { "vertex", "pixel", "compute" };

	return names [ static_cast < int32_t > ( of ) ];

}

const char* shade::scalar_name ( scalar of ) {

	const char* names [ static_cast < int32_t > ( scalar::COUNT ) ] = { "none", "bool", "int", "uint", "float" };

	return names [ static_cast < int32_t > ( of ) ];

}

const char* shade::built_in_name ( built_in of ) {

	const char* names [ static_cast < int32_t > ( built_in::COUNT ) ] = { "none", "position", "vertex_index", "instance_index", "front_facing", "depth", "thread_id", "group_id", "local_id" };

	return names [ static_cast < int32_t > ( of ) ];

}

const char* shade::resource_kind_name ( resource_kind of ) {

	const char* names [ static_cast < int32_t > ( resource_kind::COUNT ) ] = { "uniform", "draw_constants", "buffer", "rw_buffer", "texture", "depth_texture", "image", "sampler", "sampler_compare" };

	return names [ static_cast < int32_t > ( of ) ];

}

const char* shade::texture_shape_name ( texture_shape of ) {

	const char* names [ static_cast < int32_t > ( texture_shape::COUNT ) ] = { "none", "2d", "2d_array", "3d", "cube", "cube_array" };

	return names [ static_cast < int32_t > ( of ) ];

}

const char* shade::image_format_name ( image_format of ) {

	const char* names [ static_cast < int32_t > ( image_format::COUNT ) ] = { "none", "rgba32f", "rgba16f", "r32f", "rgba8", "rgba8_snorm", "rgba32i", "rgba16i", "rgba8i", "r32i", "rgba32ui", "rgba16ui", "rgba8ui", "r32ui", "rg32f", "rg16f", "rg11b10f", "r16f", "rgba16", "rgb10a2", "rg16", "rg8", "r16", "r8", "rgba16_snorm", "rg16_snorm", "rg8_snorm", "r16_snorm", "r8_snorm", "rg32i", "rg16i", "rg8i", "r16i", "r8i", "rgb10a2ui", "rg32ui", "rg16ui", "rg8ui", "r16ui", "r8ui" };

	return names [ static_cast < int32_t > ( of ) ];

}