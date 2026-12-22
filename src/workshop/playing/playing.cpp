#include "workshop/playing/playing.h"
#include "workshop/browsing/browsing.h"
#include "workshop/networking/networking.h"
#include "workshop/project/project.h"
#include "world/lines/lines.h"
#include "play/interface/interface.h"
#include "play/picture/picture.h"
#include "play/recording/recording.h"
#include "play/watching/watching.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "world/snapshots/snapshots.h"
#include "stock/formats/lines/lines.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::playing_register ( action_registry& registry ) {

	stock::text why;
	stock::list < action_argument > none;
	stock::list < action_argument > start;
	stock::list < action_argument > pause;
	stock::list < action_argument > step;
	stock::list < action_argument > hold;
	stock::list < action_argument > read;

	start.push ( actions_argument ( "paused", argument_kind::TRUTH, "true to start paused at tick 0", false, "false" ) );
	pause.push ( actions_argument ( "paused", argument_kind::TRUTH, "true to pause, false to go on", false, "true" ) );
	step.push ( actions_argument ( "ticks", argument_kind::WHOLE, "How many ticks to run", false, "1" ) );
	step [ 0 ].least = 1.0;
	step [ 0 ].most = PLAYING_STEPS_MOST;
	hold.push ( actions_argument ( "action", argument_kind::TEXT, "The action's name in the game's action file", true, nullptr ) );
	hold.push ( actions_argument ( "ticks", argument_kind::WHOLE, "How many of the coming ticks to hold it for", false, "1" ) );
	hold.push ( actions_argument ( "x", argument_kind::NUMBER, "Across, -1 to 1, for a stick or an axis", false, "1" ) );
	hold.push ( actions_argument ( "y", argument_kind::NUMBER, "Up, -1 to 1, for a stick", false, "0" ) );
	hold [ 1 ].least = 1.0;
	hold [ 1 ].most = PLAYING_STEPS_MOST;
	hold [ 2 ].least = -1.0;
	hold [ 2 ].most = 1.0;
	hold [ 3 ].least = -1.0;
	hold [ 3 ].most = 1.0;
	read.push ( actions_argument ( "id", argument_kind::ENTITY, "The entity, as @id", true, nullptr ) );

	stock::list < action_argument > picture;

	picture.push ( actions_argument ( "out", argument_kind::TEXT, "The PNG file to write", true, nullptr ) );
	picture.push ( actions_argument ( "width", argument_kind::WHOLE, "The picture's width in pixels", false, "1280" ) );
	picture.push ( actions_argument ( "height", argument_kind::WHOLE, "The picture's height in pixels", false, "720" ) );

	for ( int32_t i = 1; i < 3; i++ ) {

		picture [ i ].least = PICTURE_LEAST;
		picture [ i ].most = PICTURE_MOST;

	}

	stock::list < action_argument > rewind;

	rewind.push ( actions_argument ( "tick", argument_kind::WHOLE, "The tick to go to, back or forward within what has been played", true, nullptr ) );
	rewind [ 0 ].least = 0.0;

	action_definition made;

	made.journaled = false;
	made.name = stock::text ( "play_start" );
	made.title = stock::text ( "Play" );
	made.description = stock::text ( "Copies the scene into a play world with the game's code and starts it; with more than one player in the project's settings, a server and that many players start, each with a world of its own. The editor's window runs it at the project's tick rate unless it is paused; without a window, ticks run only when stepped." );
	made.menu = stock::text ( "Play/Play" );
	made.shortcut = stock::text ( "Ctrl+P" );
	made.keywords = stock::text ( "run start test game" );
	made.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PLAY_WORLD;
	made.arguments = start;
	made.run = playing_start;
	actions_register ( registry, made, why );

	made.name = stock::text ( "play_stop" );
	made.title = stock::text ( "Stop" );
	made.description = stock::text ( "Throws the play world away; the scene is as it was before Play." );
	made.menu = stock::text ( "Play/Stop" );
	made.shortcut = stock::text ( "" );
	made.keywords = stock::text ( "end quit halt" );
	made.needs = ACTION_NEEDS_PLAYING;
	made.arguments = none;
	made.run = playing_stop;
	actions_register ( registry, made, why );

	made.name = stock::text ( "play_pause" );
	made.title = stock::text ( "Pause" );
	made.description = stock::text ( "Pauses the game, or lets it go on with paused=false." );
	made.menu = stock::text ( "Play/Pause" );
	made.keywords = stock::text ( "resume hold freeze" );
	made.arguments = pause;
	made.run = playing_pause;
	actions_register ( registry, made, why );

	made.name = stock::text ( "play_step" );
	made.title = stock::text ( "Step" );
	made.description = stock::text ( "Runs the game for some ticks, with any held actions, and returns the world's hash." );
	made.menu = stock::text ( "Play/Step" );
	made.keywords = stock::text ( "tick advance frame" );
	made.arguments = step;
	made.run = playing_step;
	actions_register ( registry, made, why );

	made.name = stock::text ( "play_hold" );
	made.title = stock::text ( "Hold action" );
	made.description = stock::text ( "Holds one of the game's actions for the coming ticks, as if a player pressed it; x and y aim a stick." );
	made.menu = stock::text ( "Play/Hold action" );
	made.keywords = stock::text ( "input press key button send" );
	made.arguments = hold;
	made.run = playing_hold;
	actions_register ( registry, made, why );

	made.name = stock::text ( "play_rewind" );
	made.title = stock::text ( "Rewind" );
	made.description = stock::text ( "Takes the game back to an earlier tick, or forward again to a later one it has played, and pauses there. Playing on from an earlier tick replaces what came after it." );
	made.menu = stock::text ( "Play/Rewind" );
	made.keywords = stock::text ( "back undo time travel scrub timeline" );
	made.arguments = rewind;
	made.run = playing_rewind;
	actions_register ( registry, made, why );

	made.name = stock::text ( "play_picture" );
	made.title = stock::text ( "Take a picture" );
	made.description = stock::text ( "Draws the game as it is now, the engine's shapes and the game's own drawing, into a PNG file, without a window." );
	made.menu = stock::text ( "Play/Take a picture" );
	made.keywords = stock::text ( "screenshot image capture png look see" );
	made.arguments = picture;
	made.run = playing_picture;
	actions_register ( registry, made, why );

	made.name = stock::text ( "play_read" );
	made.title = stock::text ( "Read entity" );
	made.description = stock::text ( "Returns an entity of the play world with every saved component, written as in scene files." );
	made.menu = stock::text ( "Play/Read entity" );
	made.keywords = stock::text ( "inspect state value world" );
	made.arguments = read;
	made.run = playing_read;
	actions_register ( registry, made, why );

	made.name = stock::text ( "play_status" );
	made.title = stock::text ( "Play status" );
	made.description = stock::text ( "Says whether the game plays, its tick, whether it is paused, how many entities it has, and its world hash." );
	made.menu = stock::text ( "Play/Status" );
	made.keywords = stock::text ( "tick state hash running" );
	made.needs = ACTION_NEEDS_PLAY_WORLD;
	made.arguments = none;
	made.run = playing_status;
	actions_register ( registry, made, why );

	stock::list < action_argument > save;
	stock::list < action_argument > replay;

	save.push ( actions_argument ( "out", argument_kind::TEXT, "The replay file to write, from the game's folder or in full; without it, the next number in the recordings folder of the game", false, nullptr ) );
	replay.push ( actions_argument ( "path", argument_kind::TEXT, "A replay file written by play_record_save or a server, from the game's folder or in full", true, nullptr ) );

	made.name = stock::text ( "play_record" );
	made.title = stock::text ( "Record" );
	made.description = stock::text ( "Starts recording the game from this tick: every tick's world, input and hash. A networked game keeps the server's world and each player's own, with what that player guessed. Rewinding cuts the recording back; changing the code ends it." );
	made.menu = stock::text ( "Play/Record" );
	made.keywords = stock::text ( "replay tape capture" );
	made.needs = ACTION_NEEDS_PLAYING;
	made.arguments = none;
	made.run = playing_record;
	actions_register ( registry, made, why );

	made.name = stock::text ( "play_record_save" );
	made.title = stock::text ( "Save recording" );
	made.description = stock::text ( "Stops recording and writes the replay file, for play_watch and play_replay." );
	made.menu = stock::text ( "Play/Save recording" );
	made.keywords = stock::text ( "replay tape write keep" );
	made.arguments = save;
	made.run = playing_record_save;
	actions_register ( registry, made, why );

	made.name = stock::text ( "play_replay" );
	made.title = stock::text ( "Check replay" );
	made.description = stock::text ( "Plays a replay with the game's code as it is now, apart from the game being played, and says whether every tick makes the same world as when it was recorded, or the first tick that does not." );
	made.menu = stock::text ( "Play/Check replay" );
	made.keywords = stock::text ( "determinism verify test tape" );
	made.needs = ACTION_NEEDS_PLAY_WORLD;
	made.arguments = replay;
	made.run = playing_replay;
	actions_register ( registry, made, why );

	stock::list < action_argument > side;

	side.push ( actions_argument ( "side", argument_kind::TEXT, "game, server, player 1, player 2 and so on", true, nullptr ) );

	made.name = stock::text ( "play_watch" );
	made.title = stock::text ( "Watch recording" );
	made.description = stock::text ( "Plays a recording back in the Game view from the worlds it holds, so it also works after the game's code has changed. Pause, step, rewind and the timeline work as in the game; nothing is simulated." );
	made.menu = stock::text ( "Play/Watch recording" );
	made.keywords = stock::text ( "replay demo tape spectate view" );
	made.needs = ACTION_NEEDS_STOPPED | ACTION_NEEDS_PLAY_WORLD;
	made.run = playing_watch;
	actions_register ( registry, made, why );

	made.name = stock::text ( "play_watch_side" );
	made.title = stock::text ( "Watch another side" );
	made.description = stock::text ( "Shows the same tick of the recording being watched as the server or another player had it, so what a player saw can be compared with what was so." );
	made.menu = stock::text ( "Play/Watch another side" );
	made.keywords = stock::text ( "replay player server view switch" );
	made.needs = ACTION_NEEDS_PLAYING;
	made.arguments = side;
	made.run = playing_watch_side;
	actions_register ( registry, made, why );

	stock::list < action_argument > marked;

	marked.push ( actions_argument ( "on", argument_kind::TRUTH, "Whether only the marked parts are shown", false, "true" ) );

	made.name = stock::text ( "play_watch_marks" );
	made.title = stock::text ( "Watch only marked parts" );
	made.description = stock::text ( "Plays only the parts of the recording that the game marked, one after another, and lists the marks. The timeline still goes anywhere." );
	made.menu = stock::text ( "Play/Watch only marked parts" );
	made.keywords = stock::text ( "replay highlights moments skip jump" );
	made.arguments = marked;
	made.run = playing_watch_marks;
	actions_register ( registry, made, why );
}

bool workshop::playing_record ( action_context& at, const action_values& given, action_result& out ) {

	bool online = at.network && at.network->running;

	if ( online )
		networking_record ( *at.network );
	else if ( !play::recording_start ( *at.play, out.message ) )
		return false;

	out.message = stock::text ( stock::writer ( ).add ( "recording from tick " ).number ( online ? at.network->served->server.tick : at.play->ticks ).get ( ) );

	return true;

}

bool workshop::playing_record_save ( action_context& at, const action_values& given, action_result& out ) {

	stock::text wanted ( given.get ( "out" ) );
	stock::text path = !wanted.empty ( ) ? playing_tape_path ( at, wanted.get ( ) ) : at.game ? playing_record_name ( browsing_root ( *at.game ) ) : stock::text ( );
	bool online = at.network && at.network->running;

	if ( online && at.network->recording )
		networking_record_end ( *at.network );
	else if ( !online && at.play->recording )
		play::recording_end ( *at.play );

	if ( path.empty ( ) ) {

		out.message = stock::text ( "without a project, out has to name the file to write" );

		return false;

	}

	const world::world_replay& tape = online ? at.network->tape : at.play->tape;

	if ( !play::recording_save ( tape, path, out.message ) )
		return false;

	int32_t ticks = world::reel_count ( tape.reels [ 0 ] ) - 1;

	out.message = stock::text ( stock::writer ( ).add ( "saved " ).number ( ticks ).add ( ticks == 1 ? " tick to " : " ticks to " ).add ( path ).get ( ) );
	out.value = path;

	return true;

}

stock::text workshop::playing_record_name ( const stock::text& root ) {

	stock::text folder = stock::path_join ( root, PLAYING_RECORDINGS );
	int32_t number = 1;

	os::folder_create ( folder );

	while ( os::file_exists ( stock::path_join ( folder, stock::writer ( ).number ( number ).add ( ".replay" ).take ( ) ) ) )
		number++;

	return stock::path_join ( folder, stock::writer ( ).number ( number ).add ( ".replay" ).take ( ) );

}

stock::text workshop::playing_tape_path ( const action_context& at, const char* wanted ) {

	stock::text path ( wanted );

	return at.game && !stock::path_is_absolute ( path ) ? stock::path_join ( browsing_root ( *at.game ), path ) : path;

}

bool workshop::playing_watch ( action_context& at, const action_values& given, action_result& out ) {

	world::world_replay tape;

	if ( !play::recording_load ( playing_tape_path ( at, given.get ( "path" ) ), tape, out.message ) )
		return false;

	playing_sounds ( at );

	if ( !play::watching_open ( *at.play, stock::move ( tape ), *at.modules, out.message ) )
		return false;

	at.playing = true;
	out.message = stock::text ( stock::writer ( ).add ( "watching ticks " ).number ( at.play->past.first ).add ( " to " ).number ( at.play->past.last ).add ( " as " ).add ( play::watching_sides ( *at.play ) ).get ( ) );

	return true;

}

bool workshop::playing_watch_side ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.play->watch.on ) {

		out.message = stock::text ( "no recording is being watched" );

		return false;

	}

	stock::text side ( given.get ( "side" ) );

	if ( !play::watching_side ( *at.play, side, out.message ) )
		return false;

	out.message = stock::text ( stock::writer ( ).add ( "tick " ).number ( at.play->ticks ).add ( " as " ).add ( side ).add ( " had it" ).get ( ) );

	return true;

}

bool workshop::playing_watch_marks ( action_context& at, const action_values& given, action_result& out ) {

	play::play_watch& watch = at.play->watch;

	if ( !watch.on || watch.tape.marks.empty ( ) ) {

		out.message = stock::text ( watch.on ? "the game marked nothing in this recording" : "no recording is being watched" );

		return false;

	}

	const char* on = given.get ( "on" );

	watch.marked = !on || stock::text ( on ) == "true";
	out.message = play::watching_marks ( *at.play );

	return true;

}

void workshop::playing_sounds ( action_context& at ) {

	at.play->hearing.root = at.game ? browsing_root ( *at.game ) : stock::text ( );
	at.play->hearing.mixer_file = at.game ? project_path ( *at.game, at.game->mixer ) : stock::text ( );
	at.play->time = at.game ? at.game->time : play::timing ( );

}

bool workshop::playing_replay ( action_context& at, const action_values& given, action_result& out ) {

	world::world_replay tape;

	if ( !play::recording_load ( playing_tape_path ( at, given.get ( "path" ) ), tape, out.message ) )
		return false;

	world::replay_check checked = play::recording_check ( tape, at.doc ? at.doc->in : nullptr, at.game ? at.game->time : play::timing ( ), *at.modules );

	if ( !checked.fine ) {

		out.message = checked.problem;
		out.value = stock::text ( stock::writer ( ).number ( checked.first_bad + 1 ).get ( ) );

		return false;

	}

	out.message = stock::text ( stock::writer ( ).add ( "all " ).number ( checked.ticks ).add ( " ticks make the same world as recorded" ).get ( ) );
	out.value = stock::text ( stock::writer ( ).number ( checked.ticks ).get ( ) );

	return true;

}

bool workshop::playing_start ( action_context& at, const action_values& given, action_result& out ) {

	const char* paused = given.get ( "paused" );
	network_setup online;

	online.clients = at.game ? at.game->players : 1;

	if ( !playing_begin ( at, online.clients > 1 && at.network ? &online : nullptr, out ) )
		return false;

	at.play->paused = paused && stock::text ( paused ) == "true";

	if ( at.play->paused )
		out.message = stock::writer ( ).add ( out.message ).add ( ", paused at tick 0" ).take ( );

	return true;

}

bool workshop::playing_begin ( action_context& at, const network_setup* online, action_result& out ) {

	bool started = false;

	playing_sounds ( at );

	if ( online ) {

		network_setup setup = *online;

		setup.time = at.play->time;
		setup.rules = at.game ? at.game->online : net::session_rules ( );
		setup.presses = input::actions_rules ( at.play->controls );
		setup.first = at.play;
		started = networking_begin ( *at.network, *at.doc->in, *at.modules, setup, out.message );

	} else {

		started = play::play_start ( *at.play, *at.doc->in, *at.modules );
		out.message = at.play->problem;

	}

	if ( !started )
		return false;

	if ( at.kept )
		at.kept->clear ( );

	at.playing = true;

	stock::writer said;

	if ( online )
		said.add ( "a server and " ).number ( at.network->guests.count ( ) ).add ( " players run copies of the scene" );
	else
		said.add ( "playing a copy of the scene" );

	if ( !at.play->hearing.mixer_problem.empty ( ) )
		said.add ( "; " ).add ( at.play->hearing.mixer_problem );

	out.message = said.take ( );

	return true;

}

bool workshop::playing_stop ( action_context& at, const action_values& given, action_result& out ) {

	int32_t kept = 0;

	if ( at.kept && at.doc && at.play->in )
		kept = keeping_apply ( *at.doc, *at.play->in, *at.kept, at.actor.get ( ) );

	if ( at.kept )
		at.kept->clear ( );

	if ( at.network )
		networking_end ( *at.network );

	play::play_stop ( *at.play );
	at.playing = false;
	out.message = kept > 0 ? stock::text ( stock::writer ( ).add ( "stopped; kept " ).number ( kept ).add ( kept == 1 ? " component from play, one undoable step" : " components from play, one undoable step" ).get ( ) ) : stock::text ( "stopped; the scene is as it was" );

	return true;

}

bool workshop::playing_pause ( action_context& at, const action_values& given, action_result& out ) {

	const char* wanted = given.get ( "paused" );

	at.play->paused = !wanted || !( stock::text ( wanted ) == "false" );
	out.message = stock::text ( stock::writer ( ).add ( at.play->paused ? "paused at tick " : "going on from tick " ).number ( at.play->ticks ).get ( ) );

	return true;

}

bool workshop::playing_step ( action_context& at, const action_values& given, action_result& out ) {

	int64_t ticks = playing_whole ( given.get ( "ticks" ) );
	bool online = at.network && at.network->running;

	for ( int64_t i = 0; i < ticks; i++ ) {

		if ( !( online ? networking_tick ( *at.network, nullptr ) : play::play_tick ( *at.play, nullptr ) ) ) {

			at.play->paused = true;
			out.message = stock::text ( stock::writer ( ).add ( "the game stopped at tick " ).number ( at.play->ticks ).add ( ": " ).add ( at.play->problem ).get ( ) );

			return false;

		}

	}

	out.message = stock::text ( stock::writer ( ).add ( "tick " ).number ( at.play->ticks ).get ( ) );
	out.value = playing_hash ( *at.play->in );

	return true;

}

bool workshop::playing_hold ( action_context& at, const action_values& given, action_result& out ) {

	stock::text why;
	int64_t ticks = playing_whole ( given.get ( "ticks" ) );

	if ( !play::play_hold_action ( *at.play, given.get ( "action" ), static_cast < int32_t > ( ticks ), playing_real ( given.get ( "x" ) ), playing_real ( given.get ( "y" ) ), why ) ) {

		out.message = why;

		return false;

	}

	out.message = stock::text ( stock::writer ( ).add ( "holding " ).add ( given.get ( "action" ) ).add ( " for " ).number ( ticks ).add ( ticks == 1 ? " tick" : " ticks" ).get ( ) );

	return true;

}

bool workshop::playing_rewind ( action_context& at, const action_values& given, action_result& out ) {

	stock::text why;
	int64_t tick = playing_whole ( given.get ( "tick" ) );
	int64_t from = at.play->ticks;

	if ( at.network && at.network->running ) {

		out.message = stock::text ( "a networked game cannot go back, because its server and players each keep their own time" );

		return false;

	}

	if ( !play::play_rewind ( *at.play, tick, why ) ) {

		out.message = why;

		return false;

	}

	at.play->paused = true;
	out.message = stock::text ( stock::writer ( ).add ( tick < from ? "back at tick " : "at tick " ).number ( tick ).get ( ) );
	out.value = playing_hash ( *at.play->in );

	return true;

}

void workshop::playing_dress ( gui::stage& stage, const project* game ) {

	const project plain;
	const project& from = game ? *game : plain;

	play::interface_style_want ( stage, from.folder, from.style );
	play::interface_strings_want ( stage, from.folder, from.strings, from.language );

}

bool workshop::playing_picture ( action_context& at, const action_values& given, action_result& out ) {

	int32_t width = static_cast < int32_t > ( playing_whole ( given.get ( "width" ) ) );
	int32_t height = static_cast < int32_t > ( playing_whole ( given.get ( "height" ) ) );
	stock::text path ( given.get ( "out" ) );
	stock::list < uint8_t > pixels;
	stock::list < uint8_t > encoded;
	stock::text why;

	playing_dress ( at.play->stage, at.game );

	if ( !play::play_picture ( *at.play, width, height, pixels, why ) ) {

		out.message = why;

		return false;

	}

	if ( !play::picture_png ( pixels, width, height, encoded ) || os::file_save ( path, encoded ) != os::file_error::NONE ) {

		out.message = stock::text ( stock::writer ( ).add ( "cannot write " ).add ( path ).get ( ) );

		return false;

	}

	out.message = stock::text ( stock::writer ( ).add ( "drew tick " ).number ( at.play->ticks ).add ( ", " ).number ( width ).letter ( 'x' ).number ( height ).get ( ) );
	out.value = path;

	return true;

}

bool workshop::playing_read ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = world::scenes_find ( *at.play->in, id );

	if ( !one.valid ( ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "the play world has no entity @" ).natural ( id ).get ( ) );

		return false;

	}

	stock::lines_writer written;

	world::scene_write_entity ( *at.play->in, one, written );
	out.message = stock::text ( stock::writer ( ).add ( "read at tick " ).number ( at.play->ticks ).get ( ) );
	out.value = stock::text ( written.out.get ( ), written.out.size ( ) );

	return true;

}

bool workshop::playing_status ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.play->playing || !at.play->in ) {

		out.message = stock::text ( "stopped" );

		return true;

	}

	stock::writer said;

	said.add ( at.play->paused ? "paused at tick " : "playing, tick " ).number ( at.play->ticks ).add ( ", " ).number ( world::world_count ( *at.play->in ) ).add ( " entities" );

	if ( at.play->watch.on )
		said.add ( ", watching " ).add ( at.play->watch.tape.reels [ at.play->watch.side ].name ).add ( " of " ).add ( play::watching_sides ( *at.play ) ).add ( ", ticks " ).number ( at.play->past.first ).add ( " to " ).number ( at.play->past.last );
	else if ( at.network && at.network->running )
		said.add ( "; " ).add ( networking_report ( *at.network ) );
	else if ( at.play->remembering )
		said.add ( ", rewinds to ticks " ).number ( at.play->past.first ).add ( " to " ).number ( at.play->past.last );

	out.message = stock::text ( said.get ( ), said.size ( ) );
	out.value = playing_hash ( *at.play->in );

	return true;

}

int64_t workshop::playing_whole ( const char* given ) {

	int64_t number = 1;

	if ( given )
		stock::scan_number ( given, stock::length ( given ), number );

	return number;

}

float workshop::playing_real ( const char* given ) {

	double number = 0.0;

	if ( given )
		stock::scan_real ( given, stock::length ( given ), number );

	return static_cast < float > ( number );

}

stock::text workshop::playing_hash ( const world::world& in ) {

	return stock::text ( stock::writer ( ).hex ( world::snapshot_hash ( in ), 16 ).get ( ) );

}