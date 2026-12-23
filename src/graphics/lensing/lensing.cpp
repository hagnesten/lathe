#include "graphics/lensing/lensing.h"
#include "graphics/post/post.h"
#include "graphics/shaders/shaders.h"
#include "gpu/pipelines/pipelines.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "tools/profiler/marks/marks.h"

constinit const char* const graphics::lensing_shader_source =
	"pixel float4 lensing_share ( post_to_pixel from ) {\n"
	"\treturn load ( post_source, int2 ( from.position.xy ), 0 ) * post_knobs.a.x;\n"
	"}\n"
	"\n";

bool graphics::lensing_begin ( post_drawer& drawer, const char* source ) {

	shade::result code;

	if ( !shaders_compile ( source, "lensing_share", code, drawer.problem ) )
		return false;

	drawer.lensing_shader = shaders_make ( drawer.on, code );
	drawer.lensing_pipeline = post_pipeline ( drawer, drawer.lensing_shader, drawer.light, gpu::blend_add ( ), "lens samples" );

	if ( drawer.lensing_pipeline.value )
		return true;

	drawer.problem = stock::text ( "the pipeline that adds up views across a lens could not be made" );

	return false;

}

void graphics::lensing_end ( post_drawer& drawer ) {

	gpu::pipeline_destroy ( drawer.on, drawer.lensing_pipeline );
	gpu::shader_destroy ( drawer.on, drawer.lensing_shader );

}

bool graphics::lensing_wanted ( const focus_settings& settings ) {

	return settings.scale > 0.0f && settings.samples >= LENSING_LEAST;

}

stock::vector2 graphics::lensing_place ( int32_t index, int32_t count, int32_t blades ) {

	if ( index == 0 )
		return { 0.0f, 0.0f };

	float away = stock::sqrt ( ( static_cast < float > ( index ) + 0.5f ) / static_cast < float > ( count ) );
	float angle = static_cast < float > ( index ) * 2.39996323f;

	if ( blades >= 3 ) {

		float part = 2.0f * stock::pi_float / static_cast < float > ( blades );
		float within = angle - part * stock::floor ( angle / part );

		away *= stock::cos ( part * 0.5f ) / stock::cos ( within - part * 0.5f );

	}

	return { stock::sin ( angle ) * away, stock::cos ( angle ) * away };

}

void graphics::lensing_shift ( const focus_settings& settings, stock::vector2 place, const float* view_projection, const float* eye, float* out, float* out_eye ) {

	const float across [ 2 ] = { place.x, place.y };
	stock::matrix4 lens;

	stock::bytes_copy ( &lens, view_projection, 64 );
	stock::bytes_copy ( out, view_projection, 64 );
	stock::bytes_copy ( out_eye, eye, 12 );

	stock::vector4 last = stock::matrix_row ( lens, 3 );
	stock::vector3 ahead = stock::normalize ( stock::vector3 { last.x, last.y, last.z } );
	stock::vector4 tall = stock::matrix_row ( lens, 1 );
	stock::vector3 high = { tall.x, tall.y, tall.z };
	float radius = 2.0f * settings.scale / stock::length ( high - ahead * stock::dot ( high, ahead ) );

	for ( int32_t i = 0; i < 2; i++ ) {

		stock::vector4 row = stock::matrix_row ( lens, i );
		stock::vector3 side = { row.x, row.y, row.z };

		side = side - ahead * stock::dot ( side, ahead );

		float narrow = stock::length ( side );
		float moved = across [ i ] * radius * narrow;
		float by = moved / settings.distance;

		out [ i ] += last.x * by;
		out [ 4 + i ] += last.y * by;
		out [ 8 + i ] += last.z * by;
		out [ 12 + i ] += last.w * by - moved;
		side = side * ( across [ i ] * radius / narrow );
		out_eye [ 0 ] += side.x;
		out_eye [ 1 ] += side.y;
		out_eye [ 2 ] += side.z;

	}

}

bool graphics::lensing_add ( post_drawer& drawer, gpu::commands list, gpu::texture light, int32_t width, int32_t height, bool first, int32_t count, gpu::texture& into ) {

	tools::mark_scope marked ( "lens samples", tools::mark_group::PASS );
	const float knobs [ POST_KNOBS ] = { 1.0f / static_cast < float > ( count ) };
	const gpu::texture pictures [ POST_PICTURES ] = { light };

	if ( !into.value ) {

		gpu::texture_desc desc;

		desc.width = width;
		desc.height = height;
		desc.pixels = drawer.light;
		desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
		desc.name = "lens samples";
		into = gpu::texture_make ( drawer.on, desc );

		if ( !into.value )
			return false;

	}

	return post_pass ( drawer, list, drawer.lensing_pipeline, into, width, height, !first, pictures, knobs, "lens samples" );

}