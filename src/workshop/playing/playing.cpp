#include "workshop/playing/playing.h"
#include "play/altering/altering.h"
#include "play/stocking/stocking.h"
#include "workshop/bindings/bindings.h"
#include "workshop/browsing/browsing.h"
#include "workshop/calling/calling.h"
#include "workshop/keyframes/keyframes.h"
#include "workshop/logbook/logbook.h"
#include "workshop/making/making.h"
#include "workshop/networking/networking.h"
#include "workshop/patterning/patterning.h"
#include "workshop/project/project.h"
#include "workshop/selecting/selecting.h"
#include "world/lines/lines.h"
#include "play/fuzzing/fuzzing.h"
#include "play/interface/interface.h"
#include "play/picture/picture.h"
#include "play/recording/recording.h"
#include "match/repeating/repeating.h"
#include "play/watching/watching.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "world/assets/assets.h"
#include "world/passage/passage.h"
#include "world/snapshots/snapshots.h"
#include "stock/formats/lines/lines.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::playing_register ( action_registry& registry ) {

	const action_row rows [ ] = {
		{
			.name = "play_start",
			.title = "Play",
			.shape = gui::glyph::PLAY,
			.description = "Copies the scene into a play world with the game's code and starts it; with more than one player in the project's settings, a server and that many players start, each with a world of its own. The editor's window runs it at the project's tick rate unless it is paused; without a window, ticks run only when stepped.",
			.menu = "Play/Play",
			.shortcut = "Ctrl+P",
			.keywords = "run start test game",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PLAY_WORLD,
			.journaled = false,
			.run = playing_start,
			.arguments = {
				{ .name = "paused", .kind = argument_kind::TRUTH, .tip = "true to start paused at tick 0", .fallback = "false" },
				{ .name = "intro", .kind = argument_kind::TRUTH, .tip = "true to play the project's intro films first, as the shipped game does; one player only", .fallback = "false" }
			}
		},
		{
			.name = "play_stop",
			.title = "Stop",
			.shape = gui::glyph::STOP,
			.description = "Throws the play world away; the scene is as it was before Play.",
			.menu = "Play/Stop",
			.keywords = "end quit halt",
			.needs = ACTION_NEEDS_PLAYING,
			.journaled = false,
			.run = playing_stop
		},
		{
			.name = "play_pause",
			.title = "Pause",
			.shape = gui::glyph::PAUSE,
			.description = "Pauses the game, or lets it go on with paused=false.",
			.menu = "Play/Pause",
			.keywords = "resume hold freeze",
			.needs = ACTION_NEEDS_PLAYING,
			.journaled = false,
			.run = playing_pause,
			.arguments = { { .name = "paused", .kind = argument_kind::TRUTH, .tip = "true to pause, false to go on", .fallback = "true" } }
		},
		{
			.name = "play_step",
			.title = "Step",
			.shape = gui::glyph::STEP,
			.description = "Runs the game for some ticks, with any held actions, and returns the world's hash.",
			.menu = "Play/Step",
			.keywords = "tick advance frame",
			.needs = ACTION_NEEDS_PLAYING,
			.journaled = false,
			.run = playing_step,
			.arguments = { { .name = "ticks", .kind = argument_kind::WHOLE, .tip = "How many ticks to run", .fallback = "1", .least = 1.0, .most = PLAYING_STEPS_MOST } }
		},
		{
			.name = "play_hold",
			.title = "Hold action",
			.description = "Holds one of the game's actions for the coming ticks, as if a player pressed it; x and y aim a stick.",
			.menu = "Play/Inspect/Hold action",
			.keywords = "input press key button send",
			.needs = ACTION_NEEDS_PLAYING,
			.journaled = false,
			.run = playing_hold,
			.arguments = {
				{ .name = "action", .tip = "The action's name in the game's action file", .required = true },
				{ .name = "ticks", .kind = argument_kind::WHOLE, .tip = "How many of the coming ticks to hold it for", .fallback = "1", .least = 1.0, .most = PLAYING_STEPS_MOST },
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Across, -1 to 1, for a stick or an axis", .fallback = "1", .least = -1.0, .most = 1.0 },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Up, -1 to 1, for a stick", .fallback = "0", .least = -1.0, .most = 1.0 },
				{ .name = "player", .kind = argument_kind::WHOLE, .tip = "Which of the players on this computer, who joins if they have not", .fallback = "1", .least = 1.0, .most = LATHE_LOCAL_PLAYERS }
			}
		},
		{
			.name = "play_rewind",
			.title = "Rewind",
			.shape = gui::glyph::REPLAY,
			.description = "Takes the game back to an earlier tick, or forward again to a later one it has played, and pauses there. Playing on from an earlier tick replaces what came after it.",
			.menu = "Play/Rewind",
			.keywords = "back undo time travel scrub timeline",
			.needs = ACTION_NEEDS_PLAYING,
			.journaled = false,
			.run = playing_rewind,
			.arguments = { { .name = "tick", .kind = argument_kind::WHOLE, .tip = "The tick to go to, back or forward within what has been played", .required = true, .least = 0.0 } }
		},
		{
			.name = "play_picture",
			.title = "Take a picture",
			.shape = gui::glyph::PICTURE,
			.description = "Draws the game as it is now, the engine's shapes and the game's own drawing, as a PNG picture, without a window. A tool gets the picture in the answer.",
			.menu = "Play/Stills/Take a picture",
			.keywords = "screenshot image capture png look see",
			.needs = ACTION_NEEDS_PLAYING,
			.journaled = false,
			.run = playing_picture,
			.arguments = {
				{ .name = "out", .tip = "The PNG file to write; without it the editor writes the next number in the game's pictures folder" },
				{ .name = "width", .kind = argument_kind::WHOLE, .tip = "The picture's width in pixels", .fallback = "1280", .least = PICTURE_LEAST, .most = PICTURE_MOST },
				{ .name = "height", .kind = argument_kind::WHOLE, .tip = "The picture's height in pixels", .fallback = "720", .least = PICTURE_LEAST, .most = PICTURE_MOST },
				{ .name = "samples", .kind = argument_kind::WHOLE, .tip = "How many paths of light to follow for each pixel; 0 draws the frame as the game does", .fallback = "0", .least = 0.0, .most = STILLS_SAMPLES_MOST },
				{ .name = "bounces", .kind = argument_kind::WHOLE, .tip = "How many surfaces a path may go on from, when samples is above 0", .fallback = "8", .least = 0.0, .most = STILLS_BOUNCES_MOST }
			}
		},
		{
			.name = "play_read",
			.title = "Read entity",
			.description = "Returns an entity of the play world with every saved component, written as in scene files.",
			.menu = "Play/Inspect/Read entity",
			.keywords = "inspect state value world",
			.needs = ACTION_NEEDS_PLAYING,
			.journaled = false,
			.run = playing_read,
			.arguments = { { .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity, as @id", .required = true } }
		},
		{
			.name = "play_set",
			.title = "Set while playing",
			.description = "Sets a field of an entity in the running game, or of every selected entity when no id is given. The scene keeps its own value unless play_keep keeps the component. Going back past the change and forward again makes it again; a recording under way ends at it.",
			.menu = "Play/Inspect/Set while playing",
			.keywords = "change tweak edit value live runtime field",
			.needs = ACTION_NEEDS_PLAYING,
			.journaled = false,
			.run = playing_set,
			.arguments = {
				{ .name = "field", .tip = "The field, as type.field", .required = true },
				{ .name = "values", .tip = "The values, written as in scene files", .required = true },
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity, as @id; the selection when left out" },
				{ .name = "part", .kind = argument_kind::WHOLE, .tip = "Sets only this number of the field, counted from 0", .fallback = "-1", .least = -1.0 }
			}
		},
		{
			.name = "play_status",
			.title = "Play status",
			.description = "Says whether the game plays, its tick, whether it is paused, how many entities it has, and its world hash.",
			.menu = "Play/Inspect/Status",
			.keywords = "tick state hash running",
			.needs = ACTION_NEEDS_PLAY_WORLD,
			.journaled = false,
			.run = playing_status
		},
		{
			.name = "play_record",
			.title = "Record",
			.shape = gui::glyph::RECORD,
			.description = "Starts recording the game from this tick: every tick's world, input and hash. A networked game keeps the server's world and each player's own, with what that player guessed. Rewinding cuts the recording back; changing the code ends it.",
			.menu = "Play/Recordings/Record",
			.keywords = "replay tape capture",
			.needs = ACTION_NEEDS_PLAYING,
			.journaled = false,
			.run = playing_record
		},
		{
			.name = "play_record_save",
			.title = "Save recording",
			.shape = gui::glyph::SAVE,
			.description = "Stops recording and writes the replay file, for play_watch and play_replay.",
			.menu = "Play/Recordings/Save recording",
			.keywords = "replay tape write keep",
			.needs = ACTION_NEEDS_PLAYING,
			.journaled = false,
			.run = playing_record_save,
			.arguments = { { .name = "out", .tip = "The replay file to write, from the game's folder or in full; without it, the next number in the recordings folder of the game" } }
		},
		{
			.name = "play_replay",
			.title = "Check replay",
			.shape = gui::glyph::REPLAY,
			.description = "Plays a replay with the game's code as it is now, apart from the game being played, and says whether every tick makes the same world as when it was recorded, or the first tick that does not.",
			.menu = "Play/Recordings/Check replay",
			.keywords = "determinism verify test tape",
			.needs = ACTION_NEEDS_PLAY_WORLD,
			.journaled = false,
			.run = playing_replay,
			.arguments = { { .name = "path", .tip = "A replay file written by play_record_save or a server, from the game's folder or in full", .required = true } }
		},
		{
			.name = "play_fuzz",
			.title = "Fuzz recording",
			.shape = gui::glyph::REPLAY,
			.description = "Plays a recording over and over with its input changed at random, apart from the game being played, and looks for a run that stops the game, leaves a value that is no number or comes out differently when it is played again. The run that fails is saved as a recording.",
			.menu = "Play/Recordings/Fuzz recording",
			.keywords = "random test input monkey crash determinism",
			.needs = ACTION_NEEDS_PLAY_WORLD,
			.journaled = false,
			.run = playing_fuzz,
			.arguments = {
				{ .name = "path", .tip = "A recording of the game, from the game's folder or in full", .required = true },
				{ .name = "runs", .kind = argument_kind::WHOLE, .tip = "How many changed runs to play after the recording itself", .fallback = "50", .least = 0.0, .most = FUZZING_RUNS_MOST },
				{ .name = "seed", .kind = argument_kind::WHOLE, .tip = "The same seed changes the input the same way", .fallback = "1", .least = 0.0, .most = 4294967295.0 },
				{ .name = "out", .tip = "Without a project, the file a failing run is written to" }
			}
		},
		{
			.name = "play_watch",
			.title = "Watch recording",
			.shape = gui::glyph::PLAY,
			.description = "Plays a recording back in the Game view from the worlds it holds, so it also works after the game's code has changed. Pause, step, rewind and the timeline work as in the game; nothing is simulated.",
			.menu = "Play/Recordings/Watch recording",
			.keywords = "replay demo tape spectate view",
			.needs = ACTION_NEEDS_STOPPED | ACTION_NEEDS_PLAY_WORLD,
			.journaled = false,
			.run = playing_watch,
			.arguments = { { .name = "path", .tip = "A replay file written by play_record_save or a server, from the game's folder or in full", .required = true } }
		},
		{
			.name = "play_watch_side",
			.title = "Watch another side",
			.shape = gui::glyph::EYE,
			.description = "Shows the same tick of the recording being watched as the server or another player had it, so what a player saw can be compared with what was so.",
			.menu = "Play/Network/Watch another side",
			.keywords = "replay player server view switch",
			.needs = ACTION_NEEDS_PLAYING,
			.journaled = false,
			.run = playing_watch_side,
			.arguments = { { .name = "side", .tip = "game, server, player 1, player 2 and so on", .required = true } }
		},
		{
			.name = "play_watch_marks",
			.title = "Watch only marked parts",
			.description = "Plays only the parts of the recording that the game marked, one after another, and lists the marks. The timeline still goes anywhere.",
			.menu = "Play/Inspect/Watch only marked parts",
			.keywords = "replay highlights moments skip jump",
			.needs = ACTION_NEEDS_PLAYING,
			.journaled = false,
			.run = playing_watch_marks,
			.arguments = { { .name = "on", .kind = argument_kind::TRUTH, .tip = "Whether only the marked parts are shown", .fallback = "true" } }
		}
	};

	actions_rows ( registry, rows );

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
	stock::text path = !wanted.empty ( ) ? playing_tape_path ( at, wanted.get ( ) ) : at.game ? playing_next_name ( browsing_root ( *at.game ), PLAYING_RECORDINGS, ".replay" ) : stock::text ( );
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

stock::text workshop::playing_next_name ( const stock::text& root, const char* inside, const char* ending ) {

	stock::text folder = stock::path_join ( root, inside );
	int32_t number = 1;

	os::folder_create ( folder );

	while ( os::file_exists ( stock::path_join ( folder, stock::writer ( ).number ( number ).add ( ending ).take ( ) ) ) )
		number++;

	return stock::path_join ( folder, stock::writer ( ).number ( number ).add ( ending ).take ( ) );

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

	if ( at.doc && at.doc->in )
		world::assets_share ( *at.doc->in, *at.play->in );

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
	at.play->layers = at.game ? at.game->layers : play::meeting_rules ( );

}

bool workshop::playing_replay ( action_context& at, const action_values& given, action_result& out ) {

	world::world_replay tape;

	if ( !play::recording_load ( playing_tape_path ( at, given.get ( "path" ) ), tape, out.message ) )
		return false;

	match::match_game game;

	game.authored = at.doc ? at.doc->in : nullptr;
	game.modules = *at.modules;
	game.time = at.game ? at.game->time : play::timing ( );
	game.rules = at.game ? at.game->online : net::session_rules ( );
	game.presses = input::actions_rules ( at.play->controls );

	world::replay_check checked = match::repeating_run ( tape, game );

	if ( !checked.fine ) {

		out.message = checked.problem;
		out.value = stock::text ( stock::writer ( ).number ( checked.first_bad + 1 ).get ( ) );

		return false;

	}

	out.message = stock::text ( stock::writer ( ).add ( "all " ).number ( checked.ticks ).add ( " ticks make the same world as recorded" ).get ( ) );
	out.value = stock::text ( stock::writer ( ).number ( checked.ticks ).get ( ) );

	return true;

}

bool workshop::playing_fuzz ( action_context& at, const action_values& given, action_result& out ) {

	world::world_replay tape;
	play::fuzz_wish wish;
	play::fuzz_found found;
	stock::text path = at.game ? playing_next_name ( browsing_root ( *at.game ), PLAYING_RECORDINGS, ".replay" ) : playing_tape_path ( at, given.get ( "out" ) );

	if ( path.empty ( ) ) {

		out.message = stock::text ( "without a project, out has to name the file a failing run is written to" );

		return false;

	}

	if ( !play::recording_load ( playing_tape_path ( at, given.get ( "path" ) ), tape, out.message ) )
		return false;

	wish.from = &tape;
	wish.authored = at.doc ? at.doc->in : nullptr;
	wish.modules = at.modules;
	wish.time = at.game ? at.game->time : play::timing ( );
	wish.seed = static_cast < uint64_t > ( playing_whole ( given.get ( "seed" ) ) );
	wish.runs = static_cast < int32_t > ( playing_whole ( given.get ( "runs" ) ) );
	wish.buttons = play::fuzzing_buttons ( tape );
	wish.trace = at.game ? stock::path_join ( stock::path_join ( browsing_root ( *at.game ), PLAYING_RECORDINGS ), PLAYING_FUZZ_TRACE ) : stock::text ( );

	for ( const input::action& one : at.play->controls.actions )
		if ( one.target == input::action_target::BUTTON )
			wish.buttons |= 1u << one.bit;

	play::fuzzing_search ( wish, found );

	if ( found.fine ) {

		out.message = stock::writer ( ).number ( found.runs ).add ( found.runs == 1 ? " changed run" : " changed runs" ).add ( " of " ).number ( world::replay_ticks ( tape ) ).add ( " ticks held, each played twice" ).take ( );

		return true;

	}

	stock::text why;
	stock::writer said;

	said.add ( "run " ).number ( found.runs ).add ( ": " ).add ( found.problem );

	if ( play::recording_save ( found.tape, path, why ) ) {

		said.add ( "; saved as " ).add ( path );
		out.value = path;

	}

	out.message = said.take ( );

	return false;

}

bool workshop::playing_start ( action_context& at, const action_values& given, action_result& out ) {

	const char* paused = given.get ( "paused" );
	const char* intro = given.get ( "intro" );
	network_setup online;

	online.clients = at.game ? at.game->players : 1;

	if ( !playing_begin ( at, online.clients > 1 && at.network ? &online : nullptr, out ) )
		return false;

	at.play->paused = paused && stock::text ( paused ) == "true";

	if ( intro && stock::text ( intro ) == "true" && at.game && !( at.network && at.network->running ) )
		play::prelude_start ( at.play->prelude, browsing_root ( *at.game ), at.game->intros );

	if ( at.play->paused )
		out.message = stock::writer ( ).add ( out.message ).add ( ", paused at tick 0" ).take ( );

	return true;

}

void workshop::playing_stock ( document& doc, const stock::text& root ) {

	const world::scene_slot* open = world::scenes_slot ( *doc.set, doc.scene );
	stock::text name;

	play::stocking_files ( *doc.in, root );
	world::passage_first ( *doc.in, stock::text ( ) );

	if ( !open || !making_relative ( root, open->name, name ) || !play::stocking_takes ( name ) )
		return;

	world::passage_first ( *doc.in, name );

	stock::lines_writer now;

	world::scenes_save ( *doc.in, doc.scene, now );
	play::stocking_offer ( *doc.in, name, stock::text ( now.out.get ( ), now.out.size ( ) ) );

}

void workshop::playing_freshen ( document& doc, project& game ) {

	stock::list < world::pattern_file > fresh;

	playing_stock ( doc, browsing_root ( game ) );
	patterning_fresh ( doc, game, false, fresh );

	for ( const world::pattern_file& file : fresh )
		play::stocking_offer ( *doc.in, file.name, file.letters );

}

bool workshop::playing_begin ( action_context& at, const network_setup* online, action_result& out ) {

	bool started = false;

	playing_sounds ( at );

	if ( at.game )
		playing_freshen ( *at.doc, *at.game );

	if ( !bindings_play ( at.game, *at.play, out.message ) )
		return false;

	at.play->sketches.on = true;
	at.play->minding.path = at.game ? stock::path_join ( browsing_root ( *at.game ), MINDING_TRIED ) : stock::text ( );
	at.play->photos.folder = at.game ? stock::path_join ( browsing_root ( *at.game ), PHOTOS_TRIED ) : stock::text ( );

	if ( online ) {

		network_setup setup = *online;

		setup.time = at.play->time;
		setup.layers = at.play->layers;
		setup.rules = at.game ? at.game->online : net::session_rules ( );
		setup.presses = input::actions_rules ( at.play->controls );
		setup.first = at.play;
		started = networking_begin ( *at.network, *at.doc->in, *at.modules, setup, out.message );

	} else {

		if ( at.network )
			at.network->told.clear ( );

		at.play->storing.folder = at.game ? stock::path_join ( browsing_root ( *at.game ), STORING_TRIED ) : stock::text ( );
		at.play->storing.game = at.game ? at.game->name : stock::text ( );
		started = play::play_start ( *at.play, *at.doc->in, *at.modules );
		out.message = at.play->problem;

	}

	if ( !started )
		return false;

	play::overhearing_open ( at.play->hearing.ears, at.play->hearing.mixer, DESK_MASTER, MIXER_MASTER );
	at.play->hearing.log = play::sound_log ( );
	at.play->hearing.log.on = true;

	if ( at.kept )
		at.kept->clear ( );

	if ( at.takes )
		at.takes->clear ( );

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
	int32_t takes = 0;
	uint64_t clip = 0;

	if ( at.kept && at.doc && at.play->in )
		kept = keeping_apply ( *at.doc, *at.play->in, *at.kept, at.actor.get ( ) );

	if ( at.takes && at.doc && at.play->in ) {

		takes_tick ( *at.takes, *at.play->in, at.play->ticks );
		takes = takes_apply ( *at.doc, *at.takes, at.actor.get ( ), clip );

	}

	if ( at.kept )
		at.kept->clear ( );

	if ( at.takes )
		at.takes->clear ( );

	if ( at.network )
		networking_end ( *at.network );

	play::play_stop ( *at.play );
	at.playing = false;

	stock::writer said;

	said.add ( kept > 0 || takes > 0 ? "stopped" : "stopped; the scene is as it was" );

	if ( kept > 0 )
		said.add ( "; kept " ).number ( kept ).add ( kept == 1 ? " component from play, one undoable step" : " components from play, one undoable step" );

	if ( takes > 0 )
		said.add ( "; recorded " ).number ( takes ).add ( takes == 1 ? " clip, one undoable step" : " clips, one undoable step" );

	if ( clip )
		keyframes_open ( at, clip );

	out.message = said.take ( );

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
	const play::telling_state& told = online ? at.network->guests [ at.network->steered ]->play->telling : at.play->telling;

	for ( int64_t i = 0; i < ticks; i++ ) {

		int64_t wrong = told.wrong;

		if ( !( online ? networking_tick ( *at.network, nullptr ) : play::play_tick ( *at.play, nullptr ) ) ) {

			at.play->paused = true;
			out.message = stock::text ( stock::writer ( ).add ( "the game stopped at tick " ).number ( at.play->ticks ).add ( ": " ).add ( at.play->problem ).get ( ) );

			return false;

		}

		if ( at.takes && !at.takes->empty ( ) )
			takes_tick ( *at.takes, *at.play->in, at.play->ticks );

		const play::telling_line* one = at.log_pausing && *at.log_pausing ? logbook_wrong_since ( told, wrong ) : nullptr;

		if ( one ) {

			at.play->paused = true;
			out.message = stock::writer ( ).add ( "paused at tick " ).number ( one->tick ).add ( ": " ).add ( one->words ).take ( );
			out.value = playing_hash ( *at.play->in );

			return true;

		}

	}

	out.message = stock::text ( stock::writer ( ).add ( "tick " ).number ( at.play->ticks ).get ( ) );
	out.value = playing_hash ( *at.play->in );

	return true;

}

bool workshop::playing_hold ( action_context& at, const action_values& given, action_result& out ) {

	stock::text why;
	int64_t ticks = playing_whole ( given.get ( "ticks" ) );

	if ( !play::play_hold_action ( *at.play, given.get ( "action" ), static_cast < int32_t > ( ticks ), playing_real ( given.get ( "x" ) ), playing_real ( given.get ( "y" ) ), why, static_cast < int32_t > ( playing_whole ( given.get ( "player" ) ) ) - 1 ) ) {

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

bool workshop::playing_picture_write ( const action_context& at, const stock::list < uint8_t >& pixels, int32_t width, int32_t height, stock::text& path, action_result& out ) {

	if ( path.empty ( ) && !at.sees_pictures ) {

		if ( !at.game ) {

			out.message = stock::text ( "without a project, out has to name the file to write" );

			return false;

		}

		path = playing_next_name ( browsing_root ( *at.game ), PLAYING_PICTURES, ".png" );

	}

	if ( !play::picture_png ( pixels, width, height, out.picture ) || ( !path.empty ( ) && os::file_save ( path, out.picture ) != os::file_error::NONE ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "cannot write " ).add ( path ).get ( ) );

		return false;

	}

	return true;

}

bool workshop::playing_waits ( action_context& at, const char* action, const action_values& given, action_result& out ) {

	const gpu::device_record* on = gpu::device_only ( );

	if ( !at.later || !on || !on->in_frame )
		return false;

	action_line line ( action );

	for ( int32_t i = 0; i < given.names.count ( ); i++ )
		line.text ( given.names [ i ].get ( ), given.values [ i ] );

	at.later->push ( line.take ( ) );
	out.message = stock::text ( "the picture is drawn when this frame is over" );

	return true;

}

bool workshop::playing_picture ( action_context& at, const action_values& given, action_result& out ) {

	if ( playing_waits ( at, "play_picture", given, out ) )
		return true;

	int32_t width = static_cast < int32_t > ( playing_whole ( given.get ( "width" ) ) );
	int32_t height = static_cast < int32_t > ( playing_whole ( given.get ( "height" ) ) );
	stock::text path ( given.get ( "out" ) );
	stock::list < uint8_t > pixels;
	stock::text why;

	graphics::still_order still;

	still.samples = static_cast < int32_t > ( playing_whole ( given.get ( "samples" ) ) );
	still.bounces = static_cast < int32_t > ( playing_whole ( given.get ( "bounces" ) ) );
	still.crew = at.play->crew;
	playing_dress ( at.play->stage, at.game );

	if ( !play::play_picture ( *at.play, width, height, pixels, why, still.samples > 0 ? &still : nullptr ) ) {

		out.message = why;

		return false;

	}

	if ( !playing_picture_write ( at, pixels, width, height, path, out ) )
		return false;

	play::photos_finish ( *at.play );
	out.message = stock::text ( stock::writer ( ).add ( "drew tick " ).number ( at.play->ticks ).add ( ", " ).number ( width ).letter ( 'x' ).number ( height ).add ( still.problems.empty ( ) ? "" : "; " ).add ( still.problems.empty ( ) ? "" : still.problems [ 0 ].get ( ) ).get ( ) );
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

bool workshop::playing_set ( action_context& at, const action_values& given, action_result& out ) {

	if ( at.network && at.network->running ) {

		out.message = stock::text ( "with several players each world follows the server, so values cannot be set by hand" );

		return false;

	}

	if ( !play::altering_open ( *at.play, out.message ) )
		return false;

	const world::world& in = *at.play->in;
	stock::text whole ( given.get ( "field" ) );
	stock::text values ( given.get ( "values" ) );
	stock::list < uint64_t > ids;
	int64_t part = -1;
	int32_t dot = whole.find ( "." );
	int32_t type = dot > 0 ? world::types_find ( in.types, whole.part ( 0, dot ).get ( ) ) : TYPES_NONE;
	stock::text name = whole.part ( dot + 1, whole.size ( ) - dot - 1 );
	world::field_record slot;
	int32_t item = 0;
	bool found = type != TYPES_NONE && ( world::types_field ( in.types, type, name, slot ) || world::types_listed ( in.types, type, name, item ) );

	stock::scan_number ( given.get ( "part" ), stock::length ( given.get ( "part" ) ), part );

	if ( !found ) {

		out.message = stock::writer ( ).add ( "there is no field " ).add ( whole ).take ( );

		return false;

	}

	if ( given.get ( "id" ) [ 0 ] )
		ids.push ( actions_id ( given.get ( "id" ) ) );
	else
		ids = at.selection;

	if ( ids.empty ( ) ) {

		out.message = stock::text ( "select entities first, or name one with id" );

		return false;

	}

	for ( uint64_t id : ids ) {

		stock::text line = values;
		world::entity one = world::scenes_find ( in, id );
		stock::lines_writer written;

		if ( part >= 0 && one.valid ( ) && world::scene_write_named ( in, one, type, name, written ) ) {

			stock::text now ( written.out.get ( ), written.out.size ( ) );

			line = selecting_part ( now.starts ( " " ) ? now.part ( 1, now.size ( ) - 1 ) : now, static_cast < int32_t > ( part ), values );

			if ( line.empty ( ) ) {

				out.message = stock::writer ( ).add ( whole ).add ( " has no part " ).number ( part ).take ( );

				return false;

			}

		}

		if ( !play::altering_set ( *at.play, id, whole.get ( ), line.get ( ), out.message ) )
			return false;

	}

	out.message = stock::writer ( ).add ( "set " ).add ( whole ).add ( " at tick " ).number ( at.play->ticks ).take ( );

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