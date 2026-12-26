#include "workshop/hollowing/hollowing.h"
#include "workshop/browsing/browsing.h"
#include "workshop/journal/journal.h"
#include "workshop/making/making.h"
#include "workshop/measuring/measuring.h"
#include "workshop/rigging/rigging.h"
#include "image/transfer/transfer.h"
#include "models/loading/loading.h"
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
			.menu = "Entity/World/Voxel volume",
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
			.name = "voxels_model",
			.title = "Make voxel volume from model",
			.description = "Makes a volume in the shape of a closed model, where the model would stand at the middle of the world. It is one step.",
			.keywords = "voxel volume model mesh fill convert voxelize destruction",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.run = hollowing_model,
			.arguments = {
				{ .name = "path", .tip = "The model file, relative to the game's folder", .required = true },
				{ .name = "cell", .kind = argument_kind::NUMBER, .tip = "The width of a cell, in meters", .fallback = "0.1", .least = 0.005, .most = 100.0 },
				{ .name = "scale", .kind = argument_kind::NUMBER, .tip = "How many times larger than the file it is made", .fallback = "1", .least = 0.001, .most = 1000.0 },
				{ .name = "kind", .tip = "The name or number of the kind it is made of; nearest gives each part the kind its material is named after, or else the one closest to its color", .fallback = "nearest" },
				{ .name = "kinds", .tip = "The .cells file with the kinds, relative to the game's folder; one that does not exist yet is written with the model's materials, and empty uses the engine's kinds", .fallback = "" },
				{ .name = "moving", .kind = argument_kind::TRUTH, .tip = "Make it a body that falls and can be pushed", .fallback = "false" },
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "A volume to make again from the model where it stands, instead of a new one", .fallback = "none" }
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
			.name = "voxels_paint",
			.title = "Paint a voxel volume",
			.description = "Turns the cells that are there into another kind and leaves the empty ones empty. It is one step.",
			.keywords = "voxel paint kind color material change",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = hollowing_paint,
			.arguments = { id, place, shape, to, radius, size, { .name = "kind", .tip = "The name or number of the kind", .fallback = "1" } }
		},
		{
			.name = "voxels_brush",
			.title = "Cell brush",
			.description = "Takes up the brush that fills, cuts or paints the cells of the selected volume in the 3D scene view, or puts it down when it is held and nothing changes. A drag is one step.",
			.menu = "Edit/Brushes/Cell brush",
			.keywords = "voxel brush sculpt dig build paint fill cut cells",
			.needs = ACTION_NEEDS_WINDOW | ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.journaled = false,
			.run = hollowing_brush,
			.arguments = {
				{ .name = "mode", .kind = argument_kind::CHOICE, .tip = "fill adds cells where the pointer meets the volume, cut takes them out, paint turns them into another kind; the last one when left out", .choices = "fill cut paint" },
				{ .name = "shape", .kind = argument_kind::CHOICE, .tip = "The brush's shape: a ball, or a box in line with the cells", .choices = "ball box" },
				{ .name = "radius", .kind = argument_kind::NUMBER, .tip = "How far the brush reaches from its middle, in meters", .least = 0.001, .most = 1000.0 },
				{ .name = "kind", .tip = "The name or number of the kind it fills and paints with" }
			}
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

const char* workshop::hollowing_mode_name ( int32_t mode ) {

	const char* names [ HOLLOWING_MODES ] = { "fill", "cut", "paint" };

	return mode >= 0 && mode < HOLLOWING_MODES ? names [ mode ] : "";

}

const char* workshop::hollowing_done ( int32_t mode ) {

	const char* words [ HOLLOWING_MODES ] = { " cells filled", " cells taken out", " cells painted" };

	return mode >= 0 && mode < HOLLOWING_MODES ? words [ mode ] : "";

}

bool workshop::hollowing_dab ( play::carving_volume& what, const play::carving_edit& edit, int32_t mode, const uint32_t* strengths, sim::carve_tally& tally ) {

	sim::carve_shape shape;

	if ( !play::carving_shape_of ( what, edit, strengths, shape ) || !sim::carving_grow ( what.bytes, shape ) || !sim::chunks_open ( what.bytes.data ( ), what.bytes.count ( ), what.grid ) )
		return false;

	if ( mode == BRUSHES_CELLS_FILL )
		return sim::carving_fill ( what.grid, shape, edit.kind, what.cells, tally );

	if ( mode == BRUSHES_CELLS_PAINT )
		return sim::carving_paint ( what.grid, shape, edit.kind, tally );

	return sim::carving_cut ( what.grid, shape, strengths, tally );

}

stock::text workshop::hollowing_runs ( const sim::chunk_grid& of ) {

	stock::list < uint8_t > runs;

	sim::chunks_write ( of, runs );

	return stock::writer ( ).letter ( '"' ).add ( stock::hex_write ( runs.data ( ), runs.count ( ) ) ).letter ( '"' ).take ( );

}

bool workshop::hollowing_store ( action_context& at, uint64_t id, const play::carving_edit& edit, int32_t mode, action_result& out ) {

	const world::world& in = *at.doc->in;
	play::carving_volume what;
	sim::carve_tally tally;
	uint32_t strengths [ CHUNKS_STORED ] = { };

	if ( !play::carving_open ( in, edit.into, what ) ) {

		out.message = stock::text ( "the volume cannot be read" );

		return false;

	}

	sim::matter_strengths ( play::carving_kit_find ( world::cells_text ( in, what.rule.kinds ) )->kit, strengths );

	if ( !hollowing_dab ( what, edit, mode, strengths, tally ) ) {

		out.message = stock::text ( mode == BRUSHES_CELLS_PAINT && edit.kind == 0 ? "cells are painted with a kind, not with none; cut them instead" : "the volume could not be changed" );

		return false;

	}

	if ( tally.count == 0 ) {

		out.message = stock::text ( mode == BRUSHES_CELLS_CUT ? "nothing changed: no cell is there" : "nothing changed: no cell there would become another kind" );

		return false;

	}

	if ( !journal_set ( *at.doc, id, "voxels_3d.start", hollowing_runs ( what.grid ).get ( ) ) )
		return false;

	out.message = stock::writer ( ).number ( tally.count ).add ( hollowing_done ( mode ) ).take ( );

	return true;

}

bool workshop::hollowing_brush ( action_context& at, const action_values& given, action_result& out ) {

	cell_brush& brush = *at.cells;
	world::entity one = at.selection.empty ( ) ? world::entity ( ) : journal_entity ( *at.doc, at.selection.back ( ) );
	const char* mode = given.get ( "mode" );
	const char* shape = given.get ( "shape" );
	const char* radius = given.get ( "radius" );
	const char* kind = given.get ( "kind" );
	int32_t wanted = brush.mode;
	lathe::voxels_3d rule;

	for ( int32_t i = 0; i < HOLLOWING_MODES; i++ )
		if ( mode && stock::equal ( mode, hollowing_mode_name ( i ) ) )
			wanted = i;

	if ( brush.held && wanted == brush.mode && !( shape && shape [ 0 ] ) && !( radius && radius [ 0 ] ) && !( kind && kind [ 0 ] ) ) {

		brush.held = false;
		out.message = stock::text ( "back to selecting and moving" );

		return true;

	}

	if ( !one.valid ( ) || !world::cells_read ( *at.doc->in, one, at.doc->in->types.voxels_3d, rule ) ) {

		out.message = stock::text ( "select a voxel volume first; voxels_add makes one" );

		return false;

	}

	const play::carving_kit& kit = *play::carving_kit_find ( world::cells_text ( *at.doc->in, rule.kinds ) );
	uint32_t chosen = brush.kind < static_cast < uint32_t > ( kit.kit.kinds.count ( ) ) ? brush.kind : 1u;

	if ( kind && kind [ 0 ] && !hollowing_kind ( kit, kind, chosen, out ) )
		return false;

	if ( chosen == 0 ) {

		out.message = stock::text ( "the brush fills and paints with a kind, not with none; use mode=cut" );

		return false;

	}

	for ( uint32_t i = 0; i < HOLLOWING_BRUSHES; i++ )
		if ( shape && stock::equal ( shape, hollowing_forms [ i ] ) )
			brush.shape = i;

	if ( radius && radius [ 0 ] )
		brush.radius = static_cast < float > ( rigging_number ( given, "radius", brush.radius ) );

	brush.held = true;
	brush.mode = wanted;
	brush.kind = chosen;

	if ( at.measure )
		at.measure->held = false;

	if ( at.grounds )
		at.grounds->held = false;

	out.message = stock::writer ( ).add ( "holding the brush to " ).add ( hollowing_mode_name ( wanted ) ).add ( " cells; drag over the volume in the 3D scene view" ).take ( );

	return true;

}

bool workshop::hollowing_change ( action_context& at, const action_values& given, int32_t mode, action_result& out ) {

	uint64_t id = actions_id ( given.get ( "id" ) );
	bool playing = at.play && at.play->playing;
	const world::world& in = playing ? *at.play->in : *at.doc->in;
	play::carving_edit edit;
	lathe::voxels_3d rule;

	edit.into = playing ? world::scenes_find ( in, id ) : journal_entity ( *at.doc, id );
	edit.fills = mode != BRUSHES_CELLS_CUT;

	if ( !edit.into.valid ( ) || !world::cells_read ( in, edit.into, in.types.voxels_3d, rule ) ) {

		out.message = stock::text ( "that entity is not a voxel volume" );

		return false;

	}

	if ( !hollowing_edit ( given, edit, out ) )
		return false;

	if ( edit.fills && !hollowing_kind ( *play::carving_kit_find ( world::cells_text ( in, rule.kinds ) ), given.get ( "kind" ), edit.kind, out ) )
		return false;

	if ( !edit.fills )
		edit.power = static_cast < float > ( rigging_number ( given, "power", 0.0 ) );

	return playing ? hollowing_tell ( at, edit, out ) : hollowing_store ( at, id, edit, mode, out );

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

int32_t workshop::hollowing_nearest ( const sim::matter_kit& kit, const models::model_part& part ) {

	int32_t found = sim::matter_find ( kit, part.material.get ( ) );
	double least = 0.0;

	if ( found > 0 )
		return found;

	for ( int32_t kind = 1; kind < kit.kinds.count ( ); kind++ ) {

		double apart = 0.0;

		for ( int32_t i = 0; i < 3; i++ ) {

			double has = ( kit.kinds [ kind ].color >> ( 16 - i * 8 ) & 255u ) / 255.0;
			double wants = image::linear_to_srgb ( stock::clamp ( static_cast < double > ( part.color [ i ] ), 0.0, 1.0 ) );

			apart += ( has - wants ) * ( has - wants );

		}

		if ( found > 0 && apart >= least )
			continue;

		found = kind;
		least = apart;

	}

	return stock::max ( found, 1 );

}

void workshop::hollowing_color ( const float* linear, stock::writer& out ) {

	const char* digits = "0123456789abcdef";

	out.add ( "\"#" );

	for ( int32_t i = 0; i < 3; i++ ) {

		uint8_t made = image::srgb8_from_linear ( stock::clamp ( linear [ i ], 0.0f, 1.0f ) );

		out.letter ( digits [ made >> 4 ] ).letter ( digits [ made & 15 ] );

	}

	out.add ( "\"\n" );

}

int32_t workshop::hollowing_kinds_of ( const models::model& shape, stock::writer& out ) {

	stock::list < stock::text > names;

	out.add ( "lathe cells 1\n" );

	for ( int32_t i = 0; i < shape.parts.count ( ) && names.count ( ) < MATTER_MOST; i++ ) {

		const models::model_part& part = shape.parts [ i ];
		stock::text name = part.material.empty ( ) ? stock::writer ( ).add ( "part " ).number ( i + 1 ).take ( ) : part.material;
		float bright = stock::max ( part.glow [ 0 ], stock::max ( part.glow [ 1 ], part.glow [ 2 ] ) );
		bool known = false;

		for ( const stock::text& one : names )
			known = known || one == name;

		if ( known )
			continue;

		names.push ( name );
		out.add ( "\nkind " ).add ( actions_quoted ( name ) ).add ( "\ncolor " );
		hollowing_color ( part.color, out );
		out.add ( "rough " ).fixed ( stock::clamp ( static_cast < double > ( part.rough ), 0.0, 1.0 ), 2 ).add ( "\nmetal " ).fixed ( stock::clamp ( static_cast < double > ( part.metal ), 0.0, 1.0 ), 2 ).letter ( '\n' );

		if ( bright <= 0.0f )
			continue;

		const float glow [ 3 ] = { part.glow [ 0 ] / bright, part.glow [ 1 ] / bright, part.glow [ 2 ] / bright };

		out.add ( "glow " );
		hollowing_color ( glow, out );
		out.add ( "bright " ).fixed ( static_cast < double > ( stock::min ( bright, MATTER_BRIGHT_MOST ) ), 2 ).letter ( '\n' );

	}

	return names.count ( );

}

bool workshop::hollowing_kinds_make ( const stock::text& root, const char* path, const models::model& shape, bool& wrote, action_result& out ) {

	stock::text relative;
	stock::writer file;

	if ( !path [ 0 ] )
		return true;

	if ( !making_relative ( root, stock::text ( path ), relative ) || !relative.ends ( ".cells" ) ) {

		out.message = stock::writer ( ).add ( "kinds must end in .cells and be inside the game's folder, " ).add ( root ).take ( );

		return false;

	}

	stock::text full = stock::path_join ( root, relative );

	if ( os::file_exists ( full ) )
		return true;

	hollowing_kinds_of ( shape, file );

	if ( os::file_replace ( full, file.get ( ), stock::length ( file.get ( ) ) ) != os::file_error::NONE ) {

		out.message = stock::writer ( ).add ( "cannot write " ).add ( full ).take ( );

		return false;

	}

	play::carving_forget ( stock::path_normalize ( full ) );
	wrote = true;

	return true;

}

bool workshop::hollowing_shape ( const models::model& shape, const sim::matter_kit& kit, int32_t kind, float cell, float scale, hollow_shape& out, action_result& told ) {

	stock::list < stock::vector3 > points;
	stock::list < int32_t > corners;
	stock::list < uint8_t > kinds;
	stock::vector3 low;
	stock::vector3 high;

	for ( const models::model_vertex& one : shape.vertices )
		points.push ( stock::vector3 { one.position [ 0 ], one.position [ 1 ], one.position [ 2 ] } * scale );

	for ( const models::model_part& part : shape.parts ) {

		uint8_t made = static_cast < uint8_t > ( kind > 0 ? kind : hollowing_nearest ( kit, part ) );

		for ( int32_t i = 0; i + 2 < part.index_count; i += 3 ) {

			for ( int32_t c = 0; c < 3; c++ )
				corners.push ( static_cast < int32_t > ( shape.indices [ part.first_index + i + c ] ) );

			kinds.push ( made );

		}

	}

	if ( kinds.empty ( ) ) {

		told.message = stock::text ( "the model has no triangles" );

		return false;

	}

	low = points [ corners [ 0 ] ];
	high = low;

	for ( int32_t corner : corners ) {

		low = stock::min ( low, points [ corner ] );
		high = stock::max ( high, points [ corner ] );

	}

	const float sides [ 3 ] = { ( high.x - low.x ) / cell, ( high.y - low.y ) / cell, ( high.z - low.z ) / cell };
	int32_t counts [ 3 ] = { };

	for ( int32_t i = 0; i < 3; i++ ) {

		if ( !( sides [ i ] <= static_cast < float > ( CARVING_CELLS_MOST ) ) ) {

			told.message = stock::writer ( ).add ( "a volume has at most " ).number ( CARVING_CELLS_MOST ).add ( " cells along a side; make the cells larger or the model smaller" ).take ( );

			return false;

		}

		counts [ i ] = stock::clamp ( static_cast < int32_t > ( stock::ceil ( sides [ i ] - 0.001f ) ), 1, CARVING_CELLS_MOST );

	}

	sim::fill_model from;

	out.cells = { counts [ 0 ], counts [ 1 ], counts [ 2 ] };
	out.middle = ( low + high ) * 0.5f;
	from.points = points.data ( );
	from.corners = corners.data ( );
	from.kinds = kinds.data ( );
	from.faces = kinds.count ( );
	from.low = out.middle - stock::vector3 { static_cast < float > ( counts [ 0 ] ), static_cast < float > ( counts [ 1 ] ), static_cast < float > ( counts [ 2 ] ) } * ( cell * 0.5f );
	from.cell = cell;

	if ( !sim::filling_build ( from, out.cells, out.bytes, out.open ) ) {

		told.message = stock::text ( "the volume does not fit in memory; make the cells larger" );

		return false;

	}

	if ( reinterpret_cast < const sim::chunk_head* > ( out.bytes.data ( ) )->solid > 0 )
		return true;

	told.message = stock::text ( out.open > 0 ? "the model is not closed, so it has no inside to fill" : "no cell has its middle inside the model; make the cells smaller" );

	return false;

}

bool workshop::hollowing_model ( action_context& at, const action_values& given, action_result& out ) {

	stock::text root = browsing_root ( *at.game );
	stock::text relative;
	models::model shape;
	stock::text why;
	hollow_shape made;
	sim::chunk_grid grid;
	stock::list < uint8_t > runs;
	uint32_t kind = 0;
	double cell = rigging_number ( given, "cell", 0.1 );
	bool again = !stock::equal ( given.get ( "id" ), "none" );
	world::entity old = again ? journal_entity ( *at.doc, actions_id ( given.get ( "id" ) ) ) : world::entity ( );
	lathe::voxels_3d rule;
	bool wrote = false;
	bool fine = true;

	if ( again && ( !old.valid ( ) || !world::cells_read ( *at.doc->in, old, at.doc->in->types.voxels_3d, rule ) ) ) {

		out.message = stock::text ( "that entity is not a voxel volume" );

		return false;

	}

	stock::text named = stock::text ( given.get ( "kinds" ) );

	if ( named.empty ( ) && again )
		named = stock::text ( world::cells_text ( *at.doc->in, rule.kinds ) );

	const char* kinds = named.get ( );

	if ( !making_relative ( root, stock::text ( given.get ( "path" ) ), relative ) ) {

		out.message = stock::writer ( ).add ( "the model must be a file inside the game's folder, " ).add ( root ).take ( );

		return false;

	}

	if ( !models::model_load ( stock::path_join ( root, relative ), shape, why ) ) {

		out.message = stock::writer ( ).add ( "the model cannot be read: " ).add ( why ).take ( );

		return false;

	}

	if ( !hollowing_kinds_make ( root, kinds, shape, wrote, out ) )
		return false;

	const play::carving_kit& kit = *play::carving_kit_find ( kinds );

	if ( !kit.problem.empty ( ) ) {

		out.message = kit.problem;

		return false;

	}

	if ( !stock::equal ( given.get ( "kind" ), "nearest" ) && !hollowing_kind ( kit, given.get ( "kind" ), kind, out ) )
		return false;

	if ( !hollowing_shape ( shape, kit.kit, static_cast < int32_t > ( kind ), static_cast < float > ( cell ), static_cast < float > ( rigging_number ( given, "scale", 1.0 ) ), made, out ) )
		return false;

	if ( !sim::chunks_open ( made.bytes.data ( ), made.bytes.count ( ), grid ) )
		return false;

	sim::chunks_write ( grid, runs );

	stock::text hex = stock::hex_write ( runs.data ( ), runs.count ( ) );
	uint64_t id = again ? actions_id ( given.get ( "id" ) ) : journal_create ( *at.doc );

	auto set = [ & ] ( const char* field, const stock::writer& value ) {

		fine = fine && journal_set ( *at.doc, id, field, value.get ( ) );

	};

	if ( !again ) {

		set ( "name.value", stock::writer ( ).add ( "\"Volume\"" ) );
		set ( "position.value", stock::writer ( ).real ( made.middle.x ).letter ( ' ' ).real ( made.middle.y ).letter ( ' ' ).real ( made.middle.z ) );
		set ( "collider_3d.shape", stock::writer ( ).add ( "0" ) );

	}

	set ( "voxels_3d.size", stock::writer ( ).real ( made.cells.x * cell ).letter ( ' ' ).real ( made.cells.y * cell ).letter ( ' ' ).real ( made.cells.z * cell ) );
	set ( "voxels_3d.cell", stock::writer ( ).add ( given.get ( "cell" ) ) );
	set ( "voxels_3d.kind", stock::writer ( ).add ( "0" ) );
	set ( "voxels_3d.start", stock::writer ( ).letter ( '"' ).add ( hex.get ( ) ).letter ( '"' ) );

	if ( kinds [ 0 ] )
		set ( "voxels_3d.kinds", stock::writer ( ).add ( actions_quoted ( stock::text ( kinds ) ) ) );

	if ( stock::equal ( given.get ( "moving" ), "true" ) || ( again && world::world_has ( *at.doc->in, old, at.doc->in->types.rigid_body_3d ) ) ) {

		play::carving_volume what;
		int32_t counts [ CHUNKS_STORED ] = { };

		if ( fine && play::carving_open ( *at.doc->in, journal_entity ( *at.doc, id ), what ) )
			sim::chunks_tally ( what.grid, counts );

		set ( "rigid_body_3d.mass", stock::writer ( ).real ( static_cast < double > ( stock::max ( play::carving_weight ( what, kit.kit, counts ), CARVING_LIGHTEST ) ) ) );

	}

	if ( !fine )
		return false;

	stock::writer said;

	said.number ( grid.head->solid ).add ( " cells" );

	if ( wrote )
		said.add ( ", with the model's materials as kinds in " ).add ( kinds );

	if ( made.open > 0 )
		said.add ( "; the model is not closed, so " ).number ( made.open ).add ( " rows through it stayed empty" );

	out.value = stock::text ( stock::writer ( ).letter ( '@' ).natural ( id ).get ( ) );
	out.message = said.take ( );

	return true;

}

bool workshop::hollowing_carve ( action_context& at, const action_values& given, action_result& out ) {

	return hollowing_change ( at, given, BRUSHES_CELLS_CUT, out );

}

bool workshop::hollowing_fill ( action_context& at, const action_values& given, action_result& out ) {

	return hollowing_change ( at, given, BRUSHES_CELLS_FILL, out );

}

bool workshop::hollowing_paint ( action_context& at, const action_values& given, action_result& out ) {

	return hollowing_change ( at, given, BRUSHES_CELLS_PAINT, out );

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