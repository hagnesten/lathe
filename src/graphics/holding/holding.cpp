#include "graphics/holding/holding.h"
#include "gpu/drawing/drawing.h"
#include "tools/profiler/marks/marks.h"

bool graphics::holding_make ( resolving_drawer& resolving, const held_view& of, held_marks& out ) {

	gpu::texture_desc desc;

	desc.width = of.width;
	desc.height = of.height;
	desc.pixels = gpu::format::R16_FLOAT;
	desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_SAMPLED;
	desc.name = "pixel mesh marks";
	out.picture = gpu::texture_make ( resolving.on, desc );

	if ( of.samples > 1 ) {

		desc.samples = of.samples;
		desc.name = "pixel mesh mark samples";
		out.drawn = gpu::texture_make ( resolving.on, desc );
		out.drawn_set = resolving_set ( resolving, out.drawn );

	}

	if ( out.picture.value && ( of.samples == 1 || out.drawn_set.value ) )
		return true;

	holding_drop ( resolving.on, out );
	out = held_marks ( );

	return false;

}

void graphics::holding_drop ( gpu::device on, const held_marks& which ) {

	gpu::bind_set_destroy ( on, which.drawn_set );
	gpu::texture_destroy ( on, which.drawn );
	gpu::texture_destroy ( on, which.picture );

}

bool graphics::holding_draw ( texel_state& state, mesh_drawer& drawer, resolving_drawer& resolving, gpu::commands list, const held_view& of, const stock::list < mesh_item >& items, const stock::list < texel_look >& looks, held_marks& into ) {

	into.shown = false;

	if ( looks.empty ( ) || state.cells.empty ( ) )
		return true;

	tools::mark_scope marked ( "pixel mesh marks", tools::mark_group::PASS );

	if ( !into.picture.value && !holding_make ( resolving, of, into ) )
		return false;

	gpu::pass_desc pass;

	pass.colors [ 0 ].target = gpu::texture_view ( drawer.on, of.samples > 1 ? into.drawn : into.picture );
	pass.color_count = 1;
	pass.depth.target = gpu::texture_view ( drawer.on, of.depth );
	pass.depth.load = gpu::load_choice::LOAD;
	pass.width = of.width;
	pass.height = of.height;
	pass.name = "pixel mesh marks";

	if ( !gpu::pass_begin ( list, pass ) )
		return false;

	gpu::viewport_set ( list, 0.0f, 0.0f, static_cast < float > ( of.width ), static_cast < float > ( of.height ) );
	gpu::scissor_set ( list, 0, 0, of.width, of.height );

	bool fine = texels_draw ( state, drawer, list, texel_part::MARKS, of.view_projection, of.eye, items.data ( ), looks.data ( ) );

	gpu::pass_end ( list );
	into.shown = fine && ( of.samples == 1 || resolving_first ( resolving, list, into.drawn_set, into.picture, of.width, of.height, of.samples ) );

	return into.shown;

}