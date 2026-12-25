#include "workshop/hollowing/hollowing.h"
#include "workshop/browsing/browsing.h"
#include "workshop/journal/journal.h"
#include "workshop/making/making.h"
#include "workshop/measuring/measuring.h"
#include "workshop/rigging/rigging.h"
#include "os/files/files/files.h"
#include "world/cells/cells.h"
#include "world/events/events.h"
#include "world/scenes/scenes.h"
#include "stock/codecs/hex/hex.h"
#include "stock/formats/json/json.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

const char* const workshop::hollowing_forms [ HOLLOWING_FORMS ] = { "ball", "box", "capsule" };

void workshop::hollowing_register ( action_registry& registry ) {

	const argument_row id = { .name = "id", .kind = argument_kind::ENTITY, .tip = "The volume, as @id", .required = true };
	const argument_row shape = { .name = "shape", .kind = argument_kind::CHOICE, .tip = "What is taken or filled: a ball, a box, or the way a ball takes from one point to another", .fallback = "ball", .choices = "ball box capsule" };
	const argument_row place = { .name = "at", .tip = "The middle in the world, as \"x y z\" in meters; where a capsule begins", .required = true };
	const argument_row to = { .name = "to", .tip = "Where a capsule ends, as \"x y z\" in meters", .fallback = "none" };
	const argument_row radius = { .name = "radius", .kind = argument_kind::NUMBER, .tip = "How far a ball or capsule reaches, in meters", .fallback = "0.5", .least = 0.001, .most = 1000.0 };
	const argument_row size = { .name = "size", .tip = "The width, height and depth of a box, as \"x y z\" in meters", .fallback = "1 1 1" };
	const action_row rows [ ] = {
		{
			.name = "voxels_add",
			.title = "Add voxel volume",
			.description = "Makes a block of small cells that can be cut, filled and shot to pieces while the game runs. What a cut leaves without support falls. It is one step.",
			.menu = "Entity/Voxel volume",
			.keywords = "physics voxel volume cells destruction destroy cut carve dig tunnel hole wall brick concrete minecraft",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = hollowing_add,
			.arguments = {
				{ .name = "size", .tip = "Its width, height and depth, as \"x y z\" in meters", .fallback = "4 3 0.5" },
				{ .name = "cell", .kind = argument_kind::NUMBER, .tip = "The width of a cell, in meters", .fallback = "0.1", .least = 0.005, .most = 100.0 },
				{ .name = "kind", .tip = "What it is made of: concrete, brick, wood, earth, steel, or none to begin empty", .fallback = "concrete" },
				{ .name = "moving", .kind = argument_kind::TRUTH, .tip = "Make it a body that falls and can be pushed", .fallback = "false" }
			}
		},
		{
			.name = "voxels_carve",
			.title = "Cut a voxel volume",
			.description = "Takes cells out of a volume. While the game plays, the cut happens on the next tick and loose pieces fall; otherwise the volume begins the game with the cut in it.",
			.keywords = "voxel cut carve dig hole tunnel destroy explode",
			.needs = ACTION_NEEDS_DOCUMENT,
			.run = hollowing_carve,
			.arguments = { id, place, shape, to, radius, size, { .name = "power", .kind = argument_kind::NUMBER, .tip = "How hard it cuts, in newton seconds a cell at the middle and less farther out, so strong kinds stay; 0 takes everything", .fallback = "0", .least = 0.0, .most = 1000000.0 } }
		},
		{
			.name = "voxels_fill",
			.title = "Fill a voxel volume",
			.description = "Fills cells of a volume with a kind, over what was there. While the game plays it happens on the next tick; otherwise the volume begins the game with it.",
			.keywords = "voxel fill build place add repair paint",
			.needs = ACTION_NEEDS_DOCUMENT,
			.run = hollowing_fill,
			.arguments = { id, place, shape, to, radius, size, { .name = "kind", .tip = "The name or number of the kind", .fallback = "1" } }
		},
		{
			.name = "voxels_kinds",
			.title = "Make cells file",
			.description = "Writes the kinds the engine starts with to a new .cells file for editing, and has a volume use it. The file gives each kind its color, weight and strength.",
			.keywords = "voxel kind material brick concrete strength weight file new edit",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.run = hollowing_kinds,
			.arguments = { id, { .name = "path", .tip = "The .cells file to write in the game's folder, relative to it; it must not exist yet", .required = true } }
		},
		{
			.name = "voxels_read",
			.title = "Read a voxel volume",
			.description = "Gives a volume as JSON: how many cells it is across, up and deep, and for each kind its name, cells and weight in kilograms.",
			.keywords = "voxel json count weight",
			.needs = ACTION_NEEDS_DOCUMENT,
			.journaled = false,
			.run = hollowing_read,
			.arguments = { id }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::hollowing_kind ( const play::carving_kit& kit, const char* given, uint32_t& kind, action_result& out ) {

	int32_t number = -1;
	int32_t found = stock::equal ( given, "none" ) ? 0 : sim::matter_find ( kit.kit, given );
	stock::scanned read = stock::scan_number ( given, stock::length ( given ), number );

	if ( found == MATTER_NONE && read.fine && read.used == stock::length ( given ) && number >= 0 && number < kit.kit.kinds.count ( ) )
		found = number;

	if ( found == MATTER_NONE ) {

		out.message = stock::writer ( ).add ( "the volume has no kind \"" ).add ( given ).add ( "\"" ).take ( );

		return false;

	}

	kind = static_cast < uint32_t > ( found );

	return true;

}

bool workshop::hollowing_edit ( const action_values& given, play::carving_edit& into, action_result& out ) {

	double at [ 3 ] = { };
	double to [ 3 ] = { };
	double size [ 3 ] = { };
	bool ends = !stock::equal ( given.get ( "to" ), "none" );

	for ( uint32_t i = 0; i < HOLLOWING_FORMS; i++ )
		if ( stock::equal ( given.get ( "shape" ), hollowing_forms [ i ] ) )
			into.shape = i;

	if ( !measuring_numbers ( given.get ( "at" ), at ) || !measuring_numbers ( given.get ( "size" ), size ) || ( ends && !measuring_numbers ( given.get ( "to" ), to ) ) ) {

		out.message = stock::text ( "at, to and size are three numbers each, as \"x y z\"" );

		return false;

	}

	if ( into.shape == lathe::CARVE_CAPSULE && !ends ) {

		out.message = stock::text ( "a capsule needs to, the point where it ends" );

		return false;

	}

	into.at = { at [ 0 ], at [ 1 ], at [ 2 ] };
	into.to = { to [ 0 ], to [ 1 ], to [ 2 ] };
	into.half = stock::vector3 { static_cast < float > ( size [ 0 ] ), static_cast < float > ( size [ 1 ] ), static_cast < float > ( size [ 2 ] ) } * 0.5f;
	into.radius = static_cast < float > ( rigging_number ( given, "radius", 0.5 ) );

	return true;

}

bool workshop::hollowing_tell ( action_context& at, const play::carving_edit& edit, action_result& out ) {

	world::world& in = *at.play->in;
	bool told = false;

	auto fill = [ & ] ( auto& event ) {

		event.into = world::cells_entity ( edit.into );
		event.at = { static_cast < float > ( edit.at.x ), static_cast < float > ( edit.at.y ), static_cast < float > ( edit.at.z ) };
		event.to = { static_cast < float > ( edit.to.x ), static_cast < float > ( edit.to.y ), static_cast < float > ( edit.to.z ) };
		event.half = { edit.half.x, edit.half.y, edit.half.z };
		event.radius = edit.radius;
		event.shape = edit.shape;

	};

	if ( edit.fills ) {

		lathe::fill_3d event;

		fill ( event );
		event.kind = edit.kind;
		told = world::events_post ( in, in.types.fill_3d, &event, sizeof ( event ) );

	} else {

		lathe::carve_3d event;

		fill ( event );
		event.power = edit.power;
		told = world::events_post ( in, in.types.carve_3d, &event, sizeof ( event ) );

	}

	out.message = stock::text ( told ? "it happens on the next tick" : "the play world takes no cuts" );

	return told;

}

bool workshop::hollowing_store ( action_context& at, uint64_t id, const play::carving_edit& edit, action_result& out ) {

	const world::world& in = *at.doc->in;
	play::carving_volume what;
	sim::carve_shape shape;
	sim::carve_tally tally;
	uint32_t strengths [ CHUNKS_STORED ] = { };
	stock::list < uint8_t > runs;

	if ( !play::carving_open ( in, edit.into, what ) ) {

		out.message = stock::text ( "the volume cannot be read" );

		return false;

	}

	sim::matter_strengths ( play::carving_kit_find ( world::cells_text ( in, what.rule.kinds ) )->kit, strengths );

	if ( !play::carving_shape_of ( what, edit, strengths, shape ) )
		return false;

	sim::carving_grow ( what.bytes, shape );
	sim::chunks_open ( what.bytes.data ( ), what.bytes.count ( ), what.grid );

	if ( edit.fills )
		sim::carving_fill ( what.grid, shape, edit.kind, what.cells, tally );
	else
		sim::carving_cut ( what.grid, shape, strengths, tally );

	if ( tally.count == 0 ) {

		out.message = stock::text ( "nothing changed: no cell is there" );

		return false;

	}

	sim::chunks_write ( what.grid, runs );

	stock::text hex = stock::hex_write ( runs.data ( ), runs.count ( ) );

	if ( !journal_set ( *at.doc, id, "voxels_3d.start", stock::writer ( ).letter ( '"' ).add ( hex.get ( ) ).letter ( '"' ).get ( ) ) )
		return false;

	out.message = stock::writer ( ).number ( tally.count ).add ( edit.fills ? " cells filled" : " cells taken out" ).take ( );

	return true;

}

bool workshop::hollowing_change ( action_context& at, const action_values& given, bool fills, action_result& out ) {

	uint64_t id = actions_id ( given.get ( "id" ) );
	bool playing = at.play && at.play->playing;
	const world::world& in = playing ? *at.play->in : *at.doc->in;
	play::carving_edit edit;
	lathe::voxels_3d rule;

	edit.into = playing ? world::scenes_find ( in, id ) : journal_entity ( *at.doc, id );
	edit.fills = fills;

	if ( !edit.into.valid ( ) || !world::cells_read ( in, edit.into, in.types.voxels_3d, rule ) ) {

		out.message = stock::text ( "that entity is not a voxel volume" );

		return false;

	}

	if ( !hollowing_edit ( given, edit, out ) )
		return false;

	if ( fills && !hollowing_kind ( *play::carving_kit_find ( world::cells_text ( in, rule.kinds ) ), given.get ( "kind" ), edit.kind, out ) )
		return false;

	if ( !fills )
		edit.power = static_cast < float > ( rigging_number ( given, "power", 0.0 ) );

	return playing ? hollowing_tell ( at, edit, out ) : hollowing_store ( at, id, edit, out );

}

bool workshop::hollowing_add ( action_context& at, const action_values& given, action_result& out ) {

	double size [ 3 ] = { };
	uint32_t kind = 0;
	bool fine = true;

	if ( !measuring_numbers ( given.get ( "size" ), size ) || !( size [ 0 ] > 0.0 && size [ 1 ] > 0.0 && size [ 2 ] > 0.0 ) ) {

		out.message = stock::text ( "size is three numbers above 0, as \"x y z\"" );

		return false;

	}

	for ( double side : size ) {

		if ( side / rigging_number ( given, "cell", 0.1 ) <= static_cast < double > ( CARVING_CELLS_MOST ) )
			continue;

		out.message = stock::writer ( ).add ( "a volume has at most " ).number ( CARVING_CELLS_MOST ).add ( " cells along a side; make the cells larger" ).take ( );

		return false;

	}

	if ( !hollowing_kind ( *play::carving_kit_find ( "" ), given.get ( "kind" ), kind, out ) )
		return false;

	uint64_t id = journal_create ( *at.doc );

	auto set = [ & ] ( const char* field, const stock::writer& value ) {

		fine = fine && journal_set ( *at.doc, id, field, value.get ( ) );

	};

	set ( "name.value", stock::writer ( ).add ( "\"Volume\"" ) );
	set ( "position.value", stock::writer ( ).add ( "0 " ).real ( size [ 1 ] * 0.5 ).add ( " 0" ) );
	set ( "collider_3d.shape", stock::writer ( ).add ( "0" ) );
	set ( "voxels_3d.size", stock::writer ( ).real ( size [ 0 ] ).letter ( ' ' ).real ( size [ 1 ] ).letter ( ' ' ).real ( size [ 2 ] ) );
	set ( "voxels_3d.cell", stock::writer ( ).add ( given.get ( "cell" ) ) );
	set ( "voxels_3d.kind", stock::writer ( ).natural ( kind ) );

	if ( stock::equal ( given.get ( "moving" ), "true" ) ) {

		const world::world& in = *at.doc->in;
		play::carving_volume what;
		int32_t counts [ CHUNKS_STORED ] = { };

		if ( fine && play::carving_open ( in, journal_entity ( *at.doc, id ), what ) )
			sim::chunks_tally ( what.grid, counts );

		set ( "rigid_body_3d.mass", stock::writer ( ).real ( static_cast < double > ( stock::max ( play::carving_weight ( what, play::carving_kit_find ( "" )->kit, counts ), CARVING_LIGHTEST ) ) ) );

	}

	if ( !fine )
		return false;

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = stock::text ( "cut it with voxels_carve, or shoot at it while the game plays" );

	return true;

}

bool workshop::hollowing_carve ( action_context& at, const action_values& given, action_result& out ) {

	return hollowing_change ( at, given, false, out );

}

bool workshop::hollowing_fill ( action_context& at, const action_values& given, action_result& out ) {

	return hollowing_change ( at, given, true, out );

}

bool workshop::hollowing_kinds ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	stock::text root = browsing_root ( *at.game );
	stock::text relative;

	if ( !one.valid ( ) || !world::world_has ( *at.doc->in, one, at.doc->in->types.voxels_3d ) ) {

		out.message = stock::text ( "that entity is not a voxel volume" );

		return false;

	}

	if ( !making_relative ( root, stock::text ( given.get ( "path" ) ), relative ) || !relative.ends ( ".cells" ) ) {

		out.message = stock::writer ( ).add ( "the path must end in .cells and be inside the game's folder, " ).add ( root ).take ( );

		return false;

	}

	stock::text full = stock::path_join ( root, relative );

	if ( os::file_exists ( full ) ) {

		out.message = stock::writer ( ).add ( relative ).add ( " exists already; set it as the kinds of the volume instead" ).take ( );

		return false;

	}

	if ( os::file_replace ( full, sim::matter_starter, stock::length ( sim::matter_starter ) ) != os::file_error::NONE ) {

		out.message = stock::writer ( ).add ( "cannot write " ).add ( full ).take ( );

		return false;

	}

	play::carving_forget ( stock::path_normalize ( full ) );
	out.message = stock::writer ( ).add ( "wrote " ).add ( relative ).take ( );

	return journal_set ( *at.doc, id, "voxels_3d.kinds", actions_quoted ( relative ).get ( ) );

}

bool workshop::hollowing_read ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = actions_id ( given.get ( "id" ) );
	bool playing = at.play && at.play->playing;
	const world::world& in = playing ? *at.play->in : *at.doc->in;
	world::entity one = playing ? world::scenes_find ( in, id ) : journal_entity ( *at.doc, id );
	play::carving_volume what;
	int32_t counts [ CHUNKS_STORED ] = { };
	stock::json_writer to;

	if ( !one.valid ( ) || !play::carving_open ( in, one, what ) ) {

		out.message = stock::text ( "that entity is not a voxel volume" );

		return false;

	}

	const play::carving_kit& kit = *play::carving_kit_find ( world::cells_text ( in, what.rule.kinds ) );

	sim::chunks_tally ( what.grid, counts );
	stock::json_begin_object ( to );
	stock::json_key ( to, "across" );
	stock::json_write_number ( to, what.cells.x );
	stock::json_key ( to, "up" );
	stock::json_write_number ( to, what.cells.y );
	stock::json_key ( to, "deep" );
	stock::json_write_number ( to, what.cells.z );
	stock::json_key ( to, "solid" );
	stock::json_write_number ( to, what.grid.head->solid );

	if ( !kit.problem.empty ( ) ) {

		stock::json_key ( to, "problem" );
		stock::json_write_text ( to, kit.problem.get ( ) );

	}

	stock::json_key ( to, "kinds" );
	stock::json_begin_list ( to );

	for ( int32_t kind = 1; kind < static_cast < int32_t > ( CHUNKS_STORED ); kind++ ) {

		int32_t alone [ CHUNKS_STORED ] = { };

		if ( counts [ kind ] == 0 )
			continue;

		alone [ kind ] = counts [ kind ];
		stock::json_begin_object ( to );
		stock::json_key ( to, "kind" );
		stock::json_write_number ( to, kind );
		stock::json_key ( to, "name" );
		stock::json_write_text ( to, kind < kit.kit.kinds.count ( ) ? kit.kit.kinds [ kind ].name.get ( ) : "" );
		stock::json_key ( to, "cells" );
		stock::json_write_number ( to, counts [ kind ] );
		stock::json_key ( to, "weight" );
		stock::json_write_number ( to, static_cast < double > ( play::carving_weight ( what, kit.kit, alone ) ) );
		stock::json_end ( to );

	}

	stock::json_end ( to );
	stock::json_end ( to );
	out.value = to.out.take ( );
	out.message = stock::writer ( ).number ( what.grid.head->solid ).add ( " cells" ).take ( );

	return true;

}