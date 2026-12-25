#include "workshop/grains/grains.h"
#include "workshop/browsing/browsing.h"
#include "workshop/journal/journal.h"
#include "workshop/making/making.h"
#include "workshop/rigging/rigging.h"
#include "play/graining/graining.h"
#include "image/decoding/decoding.h"
#include "image/palette/palette.h"
#include "os/files/files/files.h"
#include "world/lines/lines.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::grains_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "grains_paint",
			.title = "Paint grains",
			.description = "Lays a round dab of one kind of grain into the start of a grains_2d, or erases with air. It is one step.",
			.keywords = "grain sand water powder falling pixel paint draw lay erase",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = grains_paint,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the grains, as @id", .required = true },
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "The middle across, in the scene's units", .required = true },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "The middle up, in the scene's units", .required = true },
				{ .name = "kind", .tip = "The kind to lay, by its name in the grains file; air erases", .required = true },
				{ .name = "size", .kind = argument_kind::NUMBER, .tip = "How many cells across the round dab is", .fallback = "8" },
				{ .name = "over", .kind = argument_kind::TRUTH, .tip = "Whether it also replaces cells that hold another kind", .fallback = "true" }
			}
		},
		{
			.name = "grains_picture",
			.title = "Fill grains from picture",
			.description = "Starts a grains_2d as a picture: one cell for each pixel, of the kind with the nearest color, and air where the picture is clear. It is one step.",
			.keywords = "grain sand picture import level map start",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.run = grains_picture,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the grains, as @id", .required = true },
				{ .name = "path", .tip = "A picture in the game's folder, relative to it", .required = true }
			}
		},
		{
			.name = "grains_kinds",
			.title = "Make grains file",
			.description = "Writes the kinds the engine starts with to a new .grains file for editing, and has a grains_2d use it.",
			.keywords = "grain kind sand water material file new edit",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.run = grains_kinds,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity with the grains, as @id", .required = true },
				{ .name = "path", .tip = "The .grains file to write in the game's folder, relative to it; it must not exist yet", .required = true }
			}
		},
		{
			.name = "grains_brush",
			.title = "Grain brush",
			.description = "Paints the picked kind into the selected grains_2d where the pointer drags in the 2D scene view.",
			.menu = "Edit/Brushes/Grain brush",
			.shortcut = "Shift+B",
			.keywords = "grain sand water paint brush pencil draw",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = grains_brush
		},
		{
			.name = "grains_pick",
			.title = "Pick grain",
			.description = "Chooses the kind and the size of the grain brush, and takes it up. What is left out stays as it was.",
			.keywords = "grain kind size brush choose select",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = grains_pick,
			.arguments = {
				{ .name = "kind", .tip = "The kind to paint with, by its name in the grains file; air erases" },
				{ .name = "size", .kind = argument_kind::WHOLE, .tip = "How many cells across the brush is" }
			}
		}
	};

	actions_rows ( registry, rows );

}

world::entity workshop::grains_entity ( action_context& at, const action_values& given, action_result& out, uint64_t& id ) {

	world::entity one = rigging_entity ( at, given, "id", id, out );

	if ( one.valid ( ) && !world::world_has ( *at.doc->in, one, at.doc->in->types.grains_2d ) ) {

		out.message = stock::text ( "the entity has no grains_2d" );

		return world::entity ( );

	}

	return one;

}

int32_t workshop::grains_kind ( const world::world& in, world::entity one, const stock::text& name, action_result& out ) {

	play::graining_map map;

	play::graining_read ( in, one, map );

	const play::graining_kit& kit = *play::graining_kit_find ( map.kinds );
	int32_t kind = sim::kinds_find ( kit.kit, name );

	if ( !kit.problem.empty ( ) )
		out.message = kit.problem;
	else if ( kind < 0 )
		out.message = stock::text ( stock::writer ( ).add ( "there is no kind named " ).add ( name ).add ( " in the grains file" ).get ( ) );

	return kit.problem.empty ( ) ? kind : -1;

}

bool workshop::grains_paint ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity one = grains_entity ( at, given, out, id );

	if ( !one.valid ( ) )
		return false;

	world::world& in = *at.doc->in;
	stock::text name ( given.get ( "kind" ) );
	int32_t kind = grains_kind ( in, one, name, out );
	play::graining_map map;
	double x = 0.0;
	double y = 0.0;

	if ( kind < 0 )
		return false;

	play::graining_read ( in, one, map );

	if ( !play::graining_cell_of ( map, play::drawing_place ( in, one ), rigging_number ( given, "x", 0.0 ), rigging_number ( given, "y", 0.0 ), x, y ) ) {

		out.message = stock::text ( "the entity's scale is 0" );

		return false;

	}

	stock::text before = journal_capture ( in, one, in.types.grains_2d );
	const char* over = given.get ( "over" );
	int32_t painted = play::graining_paint ( in, one, x, y, static_cast < float > ( rigging_number ( given, "size", 8.0 ) * 0.5 ), static_cast < uint32_t > ( kind ), !over || stock::text ( over ) != "false" );

	journal_record ( *at.doc, id, in.types.grains_2d, before, "Paint grains" );
	out.message = stock::text ( stock::writer ( ).add ( "painted " ).number ( painted ).add ( painted == 1 ? " cell of " : " cells of " ).add ( name ).get ( ) );

	return true;

}

void workshop::grains_match ( const sim::grain_kit& kit, const uint8_t* rgba, int32_t width, int32_t height, stock::list < uint8_t >& kinds ) {

	stock::list < uint32_t > colors;
	stock::list < uint8_t > owners;

	for ( int32_t k = 1; k < kit.kinds.count ( ); k++ ) {

		for ( uint32_t color : kit.kinds [ k ].colors ) {

			colors.push ( color );
			owners.push ( static_cast < uint8_t > ( k ) );

		}

	}

	kinds.fill ( width * height, KINDS_AIR );

	for ( int32_t y = 0; y < height; y++ ) {

		for ( int32_t x = 0; x < width; x++ ) {

			const uint8_t* pixel = rgba + ( y * width + x ) * 4;

			if ( pixel [ 3 ] >= 128 )
				kinds [ ( height - 1 - y ) * width + x ] = owners [ image::palette_nearest ( colors, pixel [ 0 ], pixel [ 1 ], pixel [ 2 ] ) ];

		}

	}

}

bool workshop::grains_picture ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity one = grains_entity ( at, given, out, id );
	stock::text root = browsing_root ( *at.game );
	stock::text relative;
	stock::text file;
	stock::text part;
	stock::text why;
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > kinds;
	image::picture read;

	if ( !one.valid ( ) )
		return false;

	if ( !making_relative ( root, stock::text ( given.get ( "path" ) ), relative ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "the picture must be a file inside the game's folder, " ).add ( root ).get ( ) );

		return false;

	}

	image::decoding_split ( relative, file, part );

	if ( os::file_load ( stock::path_join ( root, file ), bytes ) != os::file_error::NONE || !image::decoding_read ( bytes.data ( ), bytes.count ( ), part.get ( ), read, why ) || read.form != image::layout::RGBA8 ) {

		out.message = stock::text ( stock::writer ( ).add ( "the picture cannot be read: " ).add ( relative ).get ( ) );

		return false;

	}

	if ( read.width > FALLING_SIDE_MOST || read.height > FALLING_SIDE_MOST ) {

		out.message = stock::text ( stock::writer ( ).add ( "the picture is larger than " ).number ( FALLING_SIDE_MOST ).add ( " pixels a side" ).get ( ) );

		return false;

	}

	world::world& in = *at.doc->in;
	play::graining_map map;

	play::graining_read ( in, one, map );

	const play::graining_kit& kit = *play::graining_kit_find ( map.kinds );

	if ( !kit.problem.empty ( ) ) {

		out.message = kit.problem;

		return false;

	}

	const uint32_t sides [ 2 ] = { static_cast < uint32_t > ( read.width ), static_cast < uint32_t > ( read.height ) };
	stock::text before = journal_capture ( in, one, in.types.grains_2d );

	grains_match ( kit.kit, read.pixels, read.width, read.height, kinds );
	stock::bytes_copy ( world::world_write ( in, one, in.types.grains_2d ) + 24, sides, 8 );
	play::graining_start_write ( in, one, kinds );
	journal_record ( *at.doc, id, in.types.grains_2d, before, "Fill grains from picture" );
	out.message = stock::text ( stock::writer ( ).add ( "filled " ).number ( read.width ).letter ( 'x' ).number ( read.height ).add ( " cells from " ).add ( relative ).get ( ) );

	return true;

}

bool workshop::grains_kinds ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity one = grains_entity ( at, given, out, id );
	stock::text root = browsing_root ( *at.game );
	stock::text relative;

	if ( !one.valid ( ) )
		return false;

	if ( !making_relative ( root, stock::text ( given.get ( "path" ) ), relative ) || !relative.ends ( ".grains" ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "the path must end in .grains and be inside the game's folder, " ).add ( root ).get ( ) );

		return false;

	}

	stock::text full = stock::path_join ( root, relative );

	if ( os::file_exists ( full ) ) {

		out.message = stock::text ( stock::writer ( ).add ( relative ).add ( " exists already; set it as the kinds of the grains_2d instead" ).get ( ) );

		return false;

	}

	if ( os::file_replace ( full, sim::kinds_starter, stock::length ( sim::kinds_starter ) ) != os::file_error::NONE ) {

		out.message = stock::text ( stock::writer ( ).add ( "cannot write " ).add ( full ).get ( ) );

		return false;

	}

	play::graining_forget ( stock::path_normalize ( full ) );
	out.message = stock::text ( stock::writer ( ).add ( "wrote " ).add ( relative ).get ( ) );

	return journal_set ( *at.doc, id, "grains_2d.kinds", actions_quoted ( relative ).get ( ) );

}

bool workshop::grains_brush ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.grains ) {

		out.message = stock::text ( "there is no 2D scene view here" );

		return false;

	}

	at.grains->held = !at.grains->held;
	out.message = stock::text ( at.grains->held ? stock::writer ( ).add ( "painting with " ).add ( at.grains->kind ).get ( ) : "back to selecting and moving" );

	return true;

}

bool workshop::grains_pick ( action_context& at, const action_values& given, action_result& out ) {

	const char* kind = given.get ( "kind" );

	if ( !at.grains ) {

		out.message = stock::text ( "there is no 2D scene view here" );

		return false;

	}

	if ( kind && kind [ 0 ] )
		at.grains->kind = stock::text ( kind );

	at.grains->size = stock::clamp ( static_cast < int32_t > ( rigging_number ( given, "size", at.grains->size ) ), 1, BRUSHES_GRAINS_MOST );
	at.grains->held = true;
	out.message = stock::text ( stock::writer ( ).add ( "painting with " ).add ( at.grains->kind ).add ( ", " ).number ( at.grains->size ).add ( at.grains->size == 1 ? " cell across" : " cells across" ).get ( ) );

	return true;

}