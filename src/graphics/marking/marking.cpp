#include "graphics/marking/marking.h"
#include "graphics/meshes/meshes.h"
#include "stock/essentials/basics/basics.h"

int32_t graphics::marking_last ( stock::list < mesh_item >& items ) {

	int32_t first = items.count ( );

	for ( int32_t i = items.count ( ) - 1; i >= 0; i-- ) {

		if ( items [ i ].mark == 0 )
			continue;

		first--;

		if ( i != first )
			stock::swap ( items [ i ], items [ first ] );

	}

	return first;

}

bool graphics::marking_make ( gpu::device on, int32_t width, int32_t height, mark_picture& out ) {

	gpu::texture_desc desc;

	desc.width = width;
	desc.height = height;
	desc.pixels = gpu::format::RGBA16_FLOAT;
	desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
	desc.name = "marks";
	out.numbers = gpu::texture_make ( on, desc );
	desc.pixels = gpu::format::D32_FLOAT;
	desc.uses = GPU_TEXTURE_DEPTH_TARGET | GPU_TEXTURE_SAMPLED;
	desc.name = "marks depth";
	out.deep = gpu::texture_make ( on, desc );
	out.width = width;
	out.height = height;

	if ( out.numbers.value && out.deep.value )
		return true;

	marking_drop ( on, out );

	return false;

}

void graphics::marking_drop ( gpu::device on, mark_picture& which ) {

	gpu::texture_destroy ( on, which.numbers );
	gpu::texture_destroy ( on, which.deep );
	which = mark_picture ( );

}

bool graphics::marking_begin ( gpu::commands list, gpu::device on, const mark_picture& into ) {

	gpu::pass_desc pass;

	pass.colors [ 0 ].target = gpu::texture_view ( on, into.numbers );
	pass.color_count = 1;
	pass.depth.target = gpu::texture_view ( on, into.deep );
	pass.depth.clear.depth = 0.0f;
	pass.width = into.width;
	pass.height = into.height;
	pass.name = "marks";

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( into.width ), static_cast < float > ( into.height ) );
	gpu::scissor_set ( list, 0, 0, into.width, into.height );

	return true;

}