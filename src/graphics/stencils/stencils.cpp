#include "graphics/stencils/stencils.h"
#include "graphics/shaders/shaders.h"
#include "gpu/drawing/drawing.h"
#include "stock/strings/writer/writer.h"

void graphics::stencils_note ( stencil_gate& gate, const gpu::pipeline_desc& plain, const char* source, const char* vertex_name, const char* pixel_name ) {

	gate.plain = plain;
	gate.source = source;
	gate.vertex_name = vertex_name;
	gate.pixel_name = pixel_name;

}

bool graphics::stencils_ready ( stencil_gate& gate, gpu::device on, stock::text& problem ) {

	if ( gate.tried )
		return gate.pipeline.value != 0;

	gate.tried = true;

	if ( !gate.source || !stock::starts ( gate.source, STENCIL_PLAIN ) ) {

		problem = stock::text ( "the shader has no place for a stencil" );

		return false;

	}

	shade::result vertex_code;
	shade::result pixel_code;
	stock::text code ( stock::writer ( ).add ( STENCIL_CUT ).add ( gate.source + sizeof ( STENCIL_PLAIN ) - 1 ).get ( ) );

	if ( !shaders_compile ( code.get ( ), gate.vertex_name, vertex_code, problem ) || !shaders_compile ( code.get ( ), gate.pixel_name, pixel_code, problem ) )
		return false;

	const shade::reflection* stages [ 2 ] = { &vertex_code.reflect, &pixel_code.reflect };
	gpu::pipeline_desc desc = gate.plain;

	gate.vertex = shaders_make ( on, vertex_code );
	gate.pixel = shaders_make ( on, pixel_code );
	gate.binding = shaders_binding ( pixel_code.reflect, "stencil_picture" );

	if ( shaders_layouts ( on, stages, 2, gate.layouts ) && gate.vertex.value && gate.pixel.value ) {

		desc.vertex = gate.vertex;
		desc.pixel = gate.pixel;
		desc.layouts [ 1 ] = gate.layouts [ 1 ];

		if ( desc.layout_count < 2 )
			desc.layout_count = 2;

		gate.pipeline = gpu::pipeline_make ( on, desc );

	}

	if ( !gate.pipeline.value )
		problem = stock::text ( "the pipeline that draws through a stencil could not be made" );

	return gate.pipeline.value != 0;

}

void graphics::stencils_end ( stencil_gate& gate, gpu::device on ) {

	for ( const stencil_set& each : gate.sets )
		gpu::bind_set_destroy ( on, each.set );

	gpu::pipeline_destroy ( on, gate.pipeline );
	gpu::shader_destroy ( on, gate.vertex );
	gpu::shader_destroy ( on, gate.pixel );

	for ( gpu::bind_layout each : gate.layouts )
		gpu::bind_layout_destroy ( on, each );

	gate = stencil_gate ( );

}

bool graphics::stencils_use ( stencil_gate& gate, gpu::device on, gpu::commands list, const stencil_cut& cut, stock::text& problem ) {

	if ( !stencils_ready ( gate, on, problem ) || !gpu::pipeline_set ( list, gate.pipeline ) )
		return false;

	for ( const stencil_set& each : gate.sets )
		if ( each.picture.value == cut.picture.value )
			return gpu::bind_set_use ( list, 1, each.set );

	gpu::bind_item item;
	stencil_set made;

	item.slot = gate.binding;
	item.picture = gpu::texture_view ( on, cut.picture );
	made.picture = cut.picture;
	made.set = gpu::bind_set_make ( on, gate.layouts [ 1 ], &item, 1 );

	if ( !made.set.value )
		return false;

	gate.sets.push ( made );

	return gpu::bind_set_use ( list, 1, made.set );

}

void graphics::stencils_forget ( stencil_gate& gate, gpu::device on, gpu::texture picture ) {

	for ( int32_t i = gate.sets.count ( ) - 1; i >= 0; i-- ) {

		if ( gate.sets [ i ].picture.value != picture.value )
			continue;

		gpu::bind_set_destroy ( on, gate.sets [ i ].set );
		gate.sets.remove ( i );

	}

}

int32_t graphics::stencils_page ( stock::list < stencil_page >& pages, gpu::device on, gpu::format pixels, int32_t width, int32_t height, int64_t frame ) {

	for ( int32_t i = 0; i < pages.count ( ); i++ ) {

		stencil_page& one = pages [ i ];

		if ( one.taken || one.width != width || one.height != height )
			continue;

		one.taken = true;
		one.used = frame;

		return i;

	}

	if ( pages.count ( ) >= STENCILS_MOST )
		return STENCIL_NONE;

	gpu::texture_desc desc;
	stencil_page made;

	desc.width = width;
	desc.height = height;
	desc.pixels = pixels;
	desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
	desc.name = "stencil";
	made.picture = gpu::texture_make ( on, desc );
	made.width = width;
	made.height = height;
	made.used = frame;
	made.taken = true;

	if ( !made.picture.value )
		return STENCIL_NONE;

	pages.push ( made );

	return pages.count ( ) - 1;

}