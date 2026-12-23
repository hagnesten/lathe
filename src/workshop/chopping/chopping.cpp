#include "workshop/chopping/chopping.h"
#include "physics/breaking/recipes/recipes.h"
#include "workshop/keyframes/keyframes.h"
#include "workshop/machining/machining.h"
#include "workshop/playing/playing.h"
#include "workshop/rigging/rigging.h"
#include "world/links/transforms/transforms.h"
#include "stock/formats/json/json.h"
#include "stock/strings/writer/writer.h"

void workshop::chopping_register ( action_registry& registry ) {

	const argument_row id = { .name = "id", .kind = argument_kind::ENTITY, .tip = "The breakable entity, as @id", .required = true };
	const argument_row piece = { .name = "piece", .kind = argument_kind::WHOLE, .tip = "The number of the piece to cut; every piece when left out", .least = 0.0, .most = 100000.0 };
	const argument_row with = { .name = "with", .kind = argument_kind::WHOLE, .tip = "The number of the piece that join adds to the first", .least = 0.0, .most = 100000.0 };
	const argument_row count = { .name = "count", .kind = argument_kind::WHOLE, .tip = "How many shards, slabs or wedges", .least = 2.0, .most = 256.0 };
	const argument_row seed = { .name = "seed", .kind = argument_kind::WHOLE, .tip = "Another number cuts shards and uneven cuts another way", .least = 0.0, .most = 4294967295.0 };
	const argument_row along = { .name = "along", .tip = "Three numbers: the way slabs are stacked, the way up of bricks, the axis wedges lie around, or the way a knife's blade faces" };
	const argument_row place = { .name = "at", .tip = "Three numbers in meters: a point of a knife's cut from the entity's middle, or how far the wedges' axis is from the middle of the piece" };
	const argument_row size = { .name = "size", .tip = "The width, height and depth of a brick, three numbers in meters" };
	const argument_row uneven = { .name = "uneven", .kind = argument_kind::NUMBER, .tip = "How much slabs and wedges differ in size, from 0 to 1", .least = 0.0, .most = 1.0 };
	const argument_row shift = { .name = "shift", .kind = argument_kind::NUMBER, .tip = "How far every second row of bricks is moved, in bricks", .least = 0.0, .most = 1.0 };
	const char* ways = "shards slabs bricks wedges knife join";
	const action_row rows [ ] = {
		{
			.name = "cuts_show",
			.title = "Show Cuts",
			.description = "Opens the Cuts view, where a breakable thing is cut into the pieces it will break into.",
			.menu = "Window/Cuts",
			.keywords = "fracture break destruction pieces shards bricks slabs knife cut",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = chopping_show,
			.arguments = {
				{ .name = "piece", .kind = argument_kind::WHOLE, .tip = "The number of the piece to pick", .least = 0.0, .most = 100000.0 },
				{ .name = "apart", .kind = argument_kind::NUMBER, .tip = "How far apart the pieces are drawn, from 0 to 1", .least = 0.0, .most = 1.0 }
			}
		},
		{
			.name = "cut_add",
			.title = "Add cut",
			.description = "Cuts a breakable thing, or one piece of it, into shards, slabs, bricks or wedges, cuts through it with a knife, or joins two pieces. Its cuts then say how it breaks, in place of pieces, seed and crowd.",
			.keywords = "fracture break destruction pieces shards bricks slabs wedges knife join slice",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = chopping_add,
			.arguments = { id, { .name = "way", .kind = argument_kind::CHOICE, .tip = "How to cut", .required = true, .choices = ways }, piece, with, count, seed, along, place, size, uneven, shift }
		},
		{
			.name = "cut_change",
			.title = "Change cut",
			.description = "Changes one cut of a breakable thing. The cuts after it are made again on what it leaves.",
			.keywords = "fracture break pieces edit",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = chopping_change,
			.arguments = { id, { .name = "index", .kind = argument_kind::WHOLE, .tip = "Which cut, from 0", .required = true, .least = 0.0, .most = 255.0 }, piece, with, count, seed, along, place, size, uneven, shift }
		},
		{
			.name = "cut_remove",
			.title = "Remove cut",
			.description = "Takes a cut away again. The cuts after it are made again on what is left.",
			.keywords = "fracture break pieces delete undo",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = chopping_remove,
			.arguments = { id, { .name = "index", .kind = argument_kind::WHOLE, .tip = "Which cut, from 0; the last when left out", .least = 0.0, .most = 255.0 } }
		},
		{
			.name = "cuts_clear",
			.title = "Remove all cuts",
			.description = "Takes every cut away, so the thing breaks by its pieces, seed and crowd again.",
			.keywords = "fracture break pieces reset",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED,
			.run = chopping_clear,
			.arguments = { id }
		},
		{
			.name = "cuts_read",
			.title = "Read cuts",
			.description = "Gives the cuts of a breakable thing and the pieces they leave as JSON: each piece's number, volume, middle, size and the numbers of the pieces it touches.",
			.keywords = "fracture break pieces json",
			.needs = ACTION_NEEDS_DOCUMENT,
			.journaled = false,
			.run = chopping_read,
			.arguments = { id }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::chopping_look_up ( const world::world& in, world::entity one, play::break_thing& out ) {

	return one.valid ( ) && world::world_has ( in, one, in.types.breakable_3d ) && play::breaking_look_up ( in, one, world::transforms_world ( in, one ).scale, out );

}

bool workshop::chopping_open ( action_context& at, const action_values& given, chopping_edit& out, action_result& result ) {

	const world::world& in = *at.doc->in;

	out.id = actions_id ( given.get ( "id" ) );

	world::entity one = journal_entity ( *at.doc, out.id );

	if ( !chopping_look_up ( in, one, out.what ) ) {

		result.message = stock::text ( one.valid ( ) ? "the entity is not breakable; breakable_add makes it so" : "there is no entity with that id in the document" );

		return false;

	}

	if ( out.what.broken ) {

		result.message = stock::text ( "the entity is broken already" );

		return false;

	}

	return physics::recipes_read ( out.what.cuts.get ( ), out.steps, result.message );

}

bool workshop::chopping_store ( action_context& at, chopping_edit& edit, action_result& out ) {

	stock::text cuts = physics::recipes_write ( edit.steps );

	edit.what.cuts = cuts;

	if ( !play::breaking_cut ( edit.what ) ) {

		out.message = edit.what.cut.problem;

		return false;

	}

	if ( !journal_set ( *at.doc, edit.id, "breakable_3d.cuts", stock::writer ( ).letter ( '"' ).add ( cuts ).letter ( '"' ).get ( ) ) ) {

		out.message = at.doc->problem;

		return false;

	}

	out.message = stock::writer ( ).number ( chopping_count ( edit.what ) ).add ( " pieces" ).take ( );

	return true;

}

bool workshop::chopping_vector ( const action_values& given, const char* name, stock::vector3& into, action_result& out ) {

	stock::list < float > numbers;

	if ( !machining_given ( given, name ) )
		return true;

	if ( !keyframes_times ( given.get ( name ), numbers ) || numbers.count ( ) != 3 ) {

		out.message = stock::writer ( ).add ( name ).add ( " is three numbers separated by spaces" ).take ( );

		return false;

	}

	into = { numbers [ 0 ], numbers [ 1 ], numbers [ 2 ] };

	return true;

}

bool workshop::chopping_step ( const action_values& given, physics::cut_step& into, action_result& out ) {

	auto whole = [ & ] ( const char* name, int64_t now ) {

		return machining_given ( given, name ) ? playing_whole ( given.get ( name ) ) : now;

	};

	into.piece = static_cast < int32_t > ( whole ( "piece", into.piece ) );
	into.with = static_cast < int32_t > ( whole ( "with", into.with ) );
	into.count = static_cast < int32_t > ( whole ( "count", into.count ) );
	into.seed = static_cast < uint32_t > ( whole ( "seed", into.seed ) );
	into.uneven = static_cast < float > ( rigging_number ( given, "uneven", into.uneven ) );
	into.shift = static_cast < float > ( rigging_number ( given, "shift", into.shift ) );

	if ( !chopping_vector ( given, "along", into.along, out ) || !chopping_vector ( given, "at", into.at, out ) || !chopping_vector ( given, "size", into.size, out ) )
		return false;

	const char* wrong = nullptr;

	if ( into.way == physics::cut_way::JOIN && ( into.piece < 0 || into.with < 0 || into.piece == into.with ) )
		wrong = "join takes two pieces, piece and with";
	else if ( !( stock::length_squared ( into.along ) > 0.0f ) )
		wrong = "along has a direction";
	else if ( !( into.size.x > 0.0f && into.size.y > 0.0f && into.size.z > 0.0f ) )
		wrong = "a brick's size is above 0";

	if ( wrong )
		out.message = stock::text ( wrong );

	return !wrong;

}

int32_t workshop::chopping_count ( const play::break_thing& of ) {

	return of.cut.set.get ( )->pieces.count ( );

}

int32_t workshop::chopping_find ( const play::break_thing& of, int32_t number ) {

	const stock::list < physics::shard_piece >& pieces = of.cut.set.get ( )->pieces;

	for ( int32_t i = 0; i < pieces.count ( ); i++ )
		if ( pieces [ i ].number == number )
			return i;

	return -1;

}

void workshop::chopping_pick ( chopping_sheet& sheet, int32_t number, bool more ) {

	bool again = number == sheet.piece;

	if ( more && sheet.piece >= 0 && !again ) {

		sheet.other = number == sheet.other ? -1 : number;

		return;

	}

	sheet.piece = again && !more ? -1 : number;
	sheet.other = -1;

}

bool workshop::chopping_add ( action_context& at, const action_values& given, action_result& out ) {

	chopping_edit edit;
	physics::cut_step step;
	int32_t before = 1;

	if ( !chopping_open ( at, given, edit, out ) )
		return false;

	for ( int32_t i = 0; i < RECIPES_WAYS; i++ )
		if ( stock::equal ( given.get ( "way" ), physics::recipes_ways [ i ] ) )
			step.way = static_cast < physics::cut_way > ( i );

	if ( !chopping_step ( given, step, out ) )
		return false;

	if ( edit.steps.empty ( ) && step.piece >= 0 )
		edit.steps.push ( { .count = edit.what.rule.pieces, .seed = edit.what.rule.seed } );

	if ( !edit.steps.empty ( ) ) {

		edit.what.cuts = physics::recipes_write ( edit.steps );

		if ( !play::breaking_cut ( edit.what ) ) {

			out.message = edit.what.cut.problem;

			return false;

		}

		before = chopping_count ( edit.what );

		const int32_t named [ 2 ] = { step.piece, step.with };

		for ( int32_t number : named ) {

			if ( number < 0 || chopping_find ( edit.what, number ) >= 0 )
				continue;

			out.message = stock::writer ( ).add ( "there is no piece " ).number ( number ).take ( );

			return false;

		}

	}

	if ( edit.steps.count ( ) == CUTS_STEPS_MOST ) {

		out.message = stock::text ( "a thing has at most 256 cuts" );

		return false;

	}

	edit.steps.push ( step );
	edit.what.cuts = physics::recipes_write ( edit.steps );

	if ( play::breaking_cut ( edit.what ) && chopping_count ( edit.what ) == before ) {

		out.message = stock::text ( "the cut changes nothing: it misses, or leaves more than 256 pieces" );

		return false;

	}

	out.value = stock::writer ( ).number ( edit.steps.count ( ) - 1 ).take ( );

	return chopping_store ( at, edit, out );

}

bool workshop::chopping_index ( const chopping_edit& edit, const action_values& given, int32_t& index, action_result& out ) {

	index = machining_given ( given, "index" ) ? static_cast < int32_t > ( playing_whole ( given.get ( "index" ) ) ) : edit.steps.count ( ) - 1;

	if ( index >= 0 && index < edit.steps.count ( ) )
		return true;

	out.message = edit.steps.empty ( ) ? stock::text ( "the thing has no cuts" ) : stock::writer ( ).add ( "the thing has cuts 0 to " ).number ( edit.steps.count ( ) - 1 ).take ( );

	return false;

}

bool workshop::chopping_change ( action_context& at, const action_values& given, action_result& out ) {

	chopping_edit edit;
	int32_t index = 0;

	return chopping_open ( at, given, edit, out ) && chopping_index ( edit, given, index, out ) && chopping_step ( given, edit.steps [ index ], out ) && chopping_store ( at, edit, out );

}

bool workshop::chopping_remove ( action_context& at, const action_values& given, action_result& out ) {

	chopping_edit edit;
	int32_t index = 0;

	if ( !chopping_open ( at, given, edit, out ) || !chopping_index ( edit, given, index, out ) )
		return false;

	edit.steps.remove ( index );

	return chopping_store ( at, edit, out );

}

bool workshop::chopping_clear ( action_context& at, const action_values& given, action_result& out ) {

	chopping_edit edit;

	if ( !chopping_open ( at, given, edit, out ) )
		return false;

	edit.steps.clear ( );

	return chopping_store ( at, edit, out );

}

bool workshop::chopping_read ( action_context& at, const action_values& given, action_result& out ) {

	chopping_edit edit;
	stock::json_writer to;

	if ( !chopping_open ( at, given, edit, out ) )
		return false;

	if ( !play::breaking_cut ( edit.what ) ) {

		out.message = edit.what.cut.problem;

		return false;

	}

	auto vector = [ & ] ( const char* key, stock::vector3 value ) {

		stock::json_key ( to, key );
		stock::json_begin_list ( to );
		stock::json_write_number ( to, value.x );
		stock::json_write_number ( to, value.y );
		stock::json_write_number ( to, value.z );
		stock::json_end ( to );

	};

	const stock::list < physics::shard_piece >& pieces = edit.what.cut.set.get ( )->pieces;

	stock::json_begin_object ( to );
	stock::json_key ( to, "cuts" );
	stock::json_begin_list ( to );

	for ( const physics::cut_step& step : edit.steps ) {

		stock::writer line;

		physics::recipes_write_step ( step, line );
		stock::json_write_text ( to, line.get ( ) );

	}

	stock::json_end ( to );
	stock::json_key ( to, "pieces" );
	stock::json_begin_list ( to );

	for ( const physics::shard_piece& piece : pieces ) {

		stock::json_begin_object ( to );
		stock::json_key ( to, "number" );
		stock::json_write_integer ( to, piece.number );
		stock::json_key ( to, "volume" );
		stock::json_write_number ( to, piece.volume );
		vector ( "middle", piece.center );
		vector ( "size", piece.box.most - piece.box.least );
		stock::json_key ( to, "touches" );
		stock::json_begin_list ( to );

		for ( int32_t next : piece.next )
			stock::json_write_integer ( to, pieces [ next ].number );

		stock::json_end ( to );
		stock::json_end ( to );

	}

	stock::json_end ( to );
	stock::json_end ( to );
	out.value = to.out.take ( );
	out.message = stock::writer ( ).number ( pieces.count ( ) ).add ( " pieces" ).take ( );

	return true;

}

bool workshop::chopping_show ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.chopping || !at.layout ) {

		out.message = stock::text ( "the Cuts view is part of the editor" );

		return false;

	}

	if ( machining_given ( given, "piece" ) ) {

		at.chopping->piece = static_cast < int32_t > ( playing_whole ( given.get ( "piece" ) ) );
		at.chopping->revealing = true;

	}

	at.chopping->apart = static_cast < float > ( rigging_number ( given, "apart", at.chopping->apart ) );
	dock_show ( *at.layout, static_cast < int32_t > ( dock_view::CUTS ) );
	out.message = stock::text ( "shown in the Cuts view" );

	return true;

}