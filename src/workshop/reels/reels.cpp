#include "workshop/reels/reels.h"
#include "workshop/browsing/browsing.h"
#include "play/stocking/stocking.h"
#include "animation/skeletal/shelf/shelf.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/filming/filming.h"
#include "play/session/session.h"
#include "play/taking/taking.h"
#include "workshop/journal/journal.h"
#include "workshop/naming/naming.h"
#include "workshop/playing/playing.h"
#include "world/cells/cells.h"
#include "world/scenes/scenes.h"
#include "stock/formats/json/json.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::reels_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "sim_take",
			.title = "Record a take",
			.description = "Runs the scene from its start in a copy, records what the bodies, broken pieces, cloth, soft bodies and liquids of an entity and all below it do, and has the entity play that back.",
			.menu = "Entity/Animation/Record take",
			.keywords = "physics simulate record bake cache take playback collapse cloth splash destruction reverse",
			.needs = ACTION_NEEDS_DOCUMENT,
			.run = reels_take,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity to record, with everything below it", .required = true },
				{ .name = "seconds", .kind = argument_kind::NUMBER, .tip = "How long to record", .fallback = "5", .least = 0.01, .most = REELS_SECONDS_MOST },
				{ .name = "file", .kind = argument_kind::TEXT, .tip = "The .take file to write; takes/ and the entity's name when left out" },
				{ .name = "every", .kind = argument_kind::WHOLE, .tip = "Keeps the shape of cloth, soft bodies and liquids every so many ticks and blends between; more makes a smaller file", .fallback = "2", .least = 1.0, .most = 60.0 }
			}
		},
		{
			.name = "sim_take_read",
			.title = "Read a take",
			.description = "Gives a take's length, its bodies with when they move, appear and go, and its soft things, as JSON.",
			.keywords = "physics take record cache read json",
			.needs = ACTION_NEEDS_DOCUMENT,
			.journaled = false,
			.run = reels_read,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity that plays it", .required = true }
			}
		}
	};

	actions_rows ( registry, rows );

}

stock::text workshop::reels_path ( const world::world& in, world::entity one, const char* asked ) {

	stock::text path ( asked ? asked : "" );

	if ( path.empty ( ) ) {

		stock::text title = naming_title ( in, one );
		stock::writer made;

		made.add ( "takes/" );

		for ( int32_t i = 0; i < title.size ( ); i++ ) {

			char letter = stock::lower ( title [ i ] );

			made.letter ( ( letter >= 'a' && letter <= 'z' ) || ( letter >= '0' && letter <= '9' ) ? letter : '_' );

		}

		path = made.take ( );

	}

	return path.ends ( ".take" ) ? path : stock::writer ( ).add ( path ).add ( ".take" ).take ( );

}

bool workshop::reels_take ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	physics::take made;
	stock::list < uint8_t > bytes;

	if ( !one.valid ( ) || world::world_has ( *at.doc->in, one, at.doc->in->types.position_2d ) ) {

		out.message = stock::text ( one.valid ( ) ? "takes are of 3D entities" : "there is no entity with that id" );

		return false;

	}

	stock::text path = stock::path_normalize ( reels_path ( *at.doc->in, one, given.get ( "file" ) ) );
	stock::text full = animation::shelf_full ( path.get ( ) );

	if ( stock::path_is_absolute ( path ) || path.starts ( "../" ) ) {

		out.message = stock::text ( "the file belongs in the game's folder" );

		return false;

	}

	if ( !reels_run ( at, id, playing_real ( given.get ( "seconds" ) ), static_cast < int32_t > ( playing_whole ( given.get ( "every" ) ) ), made, out.message ) )
		return false;


	if ( !physics::takes_write ( made, bytes ) ) {

		out.message = stock::text ( "the take is too large; record less of it or keep fewer shapes with every" );

		return false;

	}

	os::folder_create ( stock::path_parent ( full ) );

	if ( os::file_replace ( full, bytes ) != os::file_error::NONE ) {

		out.message = stock::writer ( ).add ( "cannot write " ).add ( path ).take ( );

		return false;

	}

	play::taking_forget ( path.get ( ) );

	if ( !journal_set ( *at.doc, id, "take_3d.take", actions_quoted ( path ).get ( ) ) ) {

		out.message = at.doc->problem;

		return false;

	}

	out.value = path;
	out.message = stock::writer ( ).add ( "recorded " ).fixed ( physics::takes_seconds ( made ), 2 ).add ( " s of " ).number ( made.bodies.count ( ) ).add ( " bodies and " ).number ( made.softs.count ( ) ).add ( " soft things in " ).add ( path ).add ( ", " ).number ( ( bytes.count ( ) + 1023 ) / 1024 ).add ( " KB" ).take ( );

	return true;

}

bool workshop::reels_run ( const action_context& at, uint64_t id, double seconds, int32_t every, physics::take& out, stock::text& why ) {

	const stock::list < code::module_entry > none;
	play::play_state run;
	play::filming film;

	run.time = at.game ? at.game->time : play::timing ( );
	run.layers = at.game ? at.game->layers : play::meeting_rules ( );
	run.remembering = false;

	if ( at.game )
		play::stocking_files ( *at.doc->in, browsing_root ( *at.game ) );

	if ( !play::play_start ( run, *at.doc->in, at.modules ? *at.modules : none ) ) {

		why = run.problem;

		return false;

	}

	world::entity root = world::scenes_find ( *run.in, id );
	double step = play::timing_step ( run.time );
	int32_t ticks = stock::clamp ( static_cast < int32_t > ( seconds / step + 0.5 ), 1, TAKES_TICKS_MOST );

	world::world_remove ( *run.in, root, run.in->types.take_3d );
	play::filming_start ( *run.in, root, step, every, film );

	if ( film.bodies.empty ( ) && film.softs.empty ( ) ) {

		why = stock::text ( "nothing there moves by physics: a take holds moving bodies, breakable things, cloth, soft bodies and liquids" );

		return false;

	}

	for ( int32_t i = 0; i < ticks; i++ ) {

		if ( !play::play_tick ( run, nullptr ) ) {

			why = run.problem;

			return false;

		}

		play::filming_tick ( *run.in, film );

	}

	play::filming_finish ( film );
	out = stock::move ( film.made );

	return true;

}

bool workshop::reels_read ( action_context& at, const action_values& given, action_result& out ) {

	world::entity one = journal_entity ( *at.doc, actions_id ( given.get ( "id" ) ) );
	lathe::take_3d what;
	stock::shared < physics::take > made;
	stock::json_writer to;

	if ( !one.valid ( ) || !world::cells_read ( *at.doc->in, one, at.doc->in->types.take_3d, what ) ) {

		out.message = stock::text ( "the entity plays no take" );

		return false;

	}

	if ( !play::taking_find ( world::cells_text ( *at.doc->in, what.take ), made, out.message ) )
		return false;

	auto number = [ & ] ( const char* key, double value ) {

		stock::json_key ( to, key );
		stock::json_write_number ( to, value );

	};

	auto text = [ & ] ( const char* key, const stock::text& value ) {

		stock::json_key ( to, key );
		stock::json_write_text ( to, value.get ( ) );

	};

	const physics::take& take = *made.get ( );

	stock::json_begin_object ( to );
	number ( "seconds", physics::takes_seconds ( take ) );
	number ( "ticks", take.ticks );
	stock::json_key ( to, "bodies" );
	stock::json_begin_list ( to );

	for ( const physics::take_body& track : take.bodies ) {

		stock::json_begin_object ( to );
		text ( "path", track.path );
		number ( "keys", track.keys.count ( ) );
		number ( "from", track.from );
		number ( "born", static_cast < double > ( track.born ) * take.step );
		number ( "gone", static_cast < double > ( track.gone ) * take.step );
		stock::json_end ( to );

	}

	stock::json_end ( to );
	stock::json_key ( to, "soft" );
	stock::json_begin_list ( to );

	for ( const physics::take_soft& track : take.softs ) {

		stock::json_begin_object ( to );
		text ( "path", track.path );
		number ( "shapes", track.frames.count ( ) );
		number ( "points", track.frames.back ( ).count );
		stock::json_end ( to );

	}

	stock::json_end ( to );
	stock::json_end ( to );
	out.value = to.out.take ( );
	out.message = stock::writer ( ).fixed ( physics::takes_seconds ( take ), 2 ).add ( " s, " ).number ( take.bodies.count ( ) ).add ( " bodies, " ).number ( take.softs.count ( ) ).add ( " soft things" ).take ( );

	return true;

}