#include "match/trials/trials.h"
#include "image/comparing/comparing.h"
#include "image/png/png.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/time/clock/clock.h"
#include "play/picture/picture.h"
#include "play/interface/interface.h"
#include "play/telling/telling.h"
#include "play/timing/timing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/assets/assets.h"
#include "world/binary/binary.h"
#include "world/cells/cells.h"
#include "world/passage/passage.h"
#include "world/patterns/patterns.h"
#include "world/queries/queries.h"
#include "world/tags/tags.h"

bool match::trials_gather ( const stock::list < code::module_entry >& modules, stock::list < trial_result >& out, stock::text& why ) {

	world::world in;
	world::schedule plan;
	code::module_host host;
	stock::list < trial_result > found;

	world::world_start ( in );
	code::module_host_start ( host, in, plan );

	for ( code::module_entry entry : modules )
		if ( !code::module_register ( host, entry, why ) )
			return false;

	for ( const code::module_trial& one : host.trials ) {

		trial_result& made = found.emplace ( );

		for ( const trial_result& before : out )
			if ( before.of.name == one.name && before.state == trial_state::WAITING )
				made.state = trial_state::WAITING;

		made.of = one;

	}

	out = stock::move ( found );

	return true;

}

bool match::trials_named ( const trial_result& one, const stock::text& wanted ) {

	return wanted.empty ( ) || stock::contains_folded ( one.of.name.get ( ), wanted.get ( ) ) || stock::contains_folded ( one.of.title.get ( ), wanted.get ( ) );

}

match::trial_visit::~trial_visit ( ) {

	for ( trial_side* side : sides ) {

		if ( side->guest ) {

			joined_close ( *side->guest, now );
			stock::destroy ( side->guest );

		}

		stock::destroy ( side );

	}

	if ( served ) {

		hosted_close ( *served, now );
		stock::destroy ( served );

	}

	if ( hub )
		stock::destroy ( hub );

	play::play_stop ( play );

}

void match::trials_run ( const trial_wish& wish, trial_result& out ) {

	trial_visit visit;
	lathe::trial at;
	int64_t began = os::clock_now ( );

	out.faults.clear ( );
	out.pictures.clear ( );
	out.ticks = 0;
	visit.wish = &wish;
	visit.out = &out;
	trials_calls ( visit.calls );

	if ( trials_open ( wish, visit ) ) {

		at.calls = &visit.calls;
		at.self = visit.sides [ 0 ];
		at.at = &visit.sides [ 0 ]->at;
		out.of.run ( at );

		for ( trial_side* side : visit.sides ) {

			trials_settle ( side );
			trials_hear ( *side, true );

		}

		out.ticks = trials_now ( visit );

	}

	out.took = os::clock_now ( ) - began;
	out.state = out.faults.empty ( ) ? trial_state::PASSED : trial_state::FAILED;

}

void match::trials_dress ( const trial_wish& wish, play::play_state& play ) {

	play.remembering = false;

	if ( !wish.like )
		return;

	const play::play_state& like = *wish.like;

	play.time = like.time;
	play.layers = like.layers;
	play.hearing.root = like.hearing.root;
	play.hearing.mixer_file = like.hearing.mixer_file;
	play::play_controls_share ( like, play );
	play::interface_style_want ( play.stage, like.stage.sheet_root, like.stage.sheet_path );
	play::interface_strings_want ( play.stage, like.stage.strings_root, like.stage.strings_folder, like.stage.strings_language );

}

bool match::trials_open ( const trial_wish& wish, trial_visit& visit ) {

	const code::module_trial& of = visit.out->of;
	world::world bare;
	stock::list < uint8_t > bytes;

	world::world_start ( bare );
	world::tags_add_all ( bare.types, wish.tags );
	world::binary_write ( bare, bytes );
	trials_dress ( wish, visit.play );

	bool opened = play::play_open ( visit.play, bytes.data ( ), bytes.count ( ), *wish.modules, true );
	trial_side& side = trials_side ( visit, visit.play, nullptr );

	if ( !opened ) {

		trials_fail ( side, visit.play.problem );

		return false;

	}

	world::world& in = *visit.play.in;

	if ( wish.files ) {

		world::assets_share ( *wish.files, in );
		world::patterns_share ( *wish.files, in );

	}

	visit.most = static_cast < int64_t > ( stock::ceil ( of.most / play::timing_step ( visit.play.time ) ) );

	if ( of.scene.empty ( ) || world::passage_open ( in, world::passage_find ( in, of.scene.get ( ) ) ) )
		return true;

	trials_fail ( side, in.scene_problem.empty ( ) ? stock::writer ( ).add ( "the project has no scene " ).add ( of.scene ).take ( ) : in.scene_problem );

	return false;

}

match::trial_side& match::trials_side ( trial_visit& visit, play::play_state& play, joined* guest ) {

	trial_side* made = stock::create < trial_side > ( stock::memory_tag::EDITOR );

	made->visit = &visit;
	made->guest = guest;
	made->hand.tick = trials_beat;
	made->hand.view = guest ? trials_view : nullptr;
	made->hand.given = made;
	made->hand.width = visit.wish->width;
	made->hand.height = visit.wish->height;
	made->record.name = visit.out->of.name;
	made->record.when = world::phase::FRAME;
	made->owner.name = visit.out->of.name;
	made->place.commands = &made->pending;
	made->place.record = &made->record;
	made->bridge.system = &made->place;
	made->bridge.owner = &made->owner;
	made->at.self = &made->bridge;
	trials_seat ( *made, play );
	visit.sides.push ( made );

	return *made;

}

void match::trials_seat ( trial_side& side, play::play_state& play ) {

	side.play = &play;
	side.heard = 0;
	side.hand.play = &play;
	side.owner.host = &play.host;
	side.place.in = play.in;
	side.at.calls = &play.host.calls;

}

bool match::trials_serve ( void* self, const lathe::report_spot* where, int32_t players, const lathe::trial_line* line ) {

	trial_side& side = *static_cast < trial_side* > ( self );
	trial_visit& visit = *side.visit;
	stock::text why;

	trials_settle ( self );

	if ( visit.served || visit.play.ticks > 0 || side.hand.open )
		why = stock::text ( "a test starts its server once, before its first tick" );
	else if ( players < 1 || players > TRIALS_PLAYERS_MOST )
		why = stock::writer ( ).add ( "a test's server takes 1 to " ).number ( TRIALS_PLAYERS_MOST ).add ( " players" ).take ( );

	if ( !why.empty ( ) ) {

		trials_fail ( side, why, where->file, where->line );
		visit.over = true;

		return false;

	}

	for ( int32_t i = 0; i < players; i++ ) {

		joined* guest = stock::create < joined > ( stock::memory_tag::NET );

		guest->play = &guest->own;
		trials_dress ( *visit.wish, guest->own );
		trials_side ( visit, guest->own, guest );

	}

	if ( trials_join ( visit, *line, why ) ) {

		int64_t last = trials_now ( visit ) + static_cast < int64_t > ( TRIALS_JOIN_SECONDS / play::timing_step ( visit.play.time ) );

		while ( !trials_joined ( visit ) && trials_now ( visit ) < last && trials_beat ( self ) )
			continue;

		if ( trials_joined ( visit ) )
			return true;

		why = stock::text ( "the players did not get into the game" );

		for ( const trial_side* one : visit.sides )
			if ( one->guest && !one->guest->session.problem.empty ( ) )
				why = one->guest->session.problem;

	}

	if ( !visit.over )
		trials_fail ( side, why, where->file, where->line );

	visit.over = true;

	return false;

}

bool match::trials_join ( trial_visit& visit, const lathe::trial_line& line, stock::text& why ) {

	match_game game;
	net::sim_settings conditions;
	const world::world& authored = *visit.play.in;

	world::binary_write ( authored, game.world );
	game.authored = &authored;
	game.modules = *visit.wish->modules;
	game.time = visit.play.time;
	game.layers = visit.play.layers;
	game.rules = visit.wish->rules;
	game.presses = input::actions_rules ( visit.play.controls );
	conditions.delay = static_cast < int64_t > ( line.delay * 1.0e6 );
	conditions.jitter = static_cast < int64_t > ( line.jitter * 1.0e6 );
	conditions.loss = static_cast < float > ( line.loss );
	conditions.seed = line.seed;
	visit.hub = stock::create < net::wire_hub > ( stock::memory_tag::NET );
	visit.served = stock::create < hosted > ( stock::memory_tag::NET );
	trials_dress ( *visit.wish, visit.served->play );

	if ( !hosted_open ( *visit.served, game, conditions, nullptr, visit.hub, why ) )
		return false;

	for ( trial_side* side : visit.sides ) {

		join_wish wish;

		wish.server = hosted_door ( *visit.served );

		if ( side->guest ) {

			conditions.seed++;

			if ( side == visit.sides [ 1 ] && !net::server_side_host ( visit.served->server, wish.asked ) )
				why = stock::text ( "the system gave no random numbers" );

			if ( !why.empty ( ) || !joined_open ( *side->guest, game, conditions, wish, visit.hub, visit.now, why ) )
				return false;

		}

		trials_seat ( *side, side->guest ? side->guest->own : visit.served->play );

	}

	return true;

}

bool match::trials_joined ( const trial_visit& visit ) {

	for ( const trial_side* side : visit.sides )
		if ( side->guest && !net::client_side_ready ( side->guest->session ) )
			return false;

	return true;

}

void match::trials_player ( void* self, int32_t player, lathe::trial* out ) {

	trial_side& side = *static_cast < trial_side* > ( self );
	trial_visit& visit = *side.visit;

	if ( visit.over )
		return;

	if ( player < 0 || player + 1 >= visit.sides.count ( ) ) {

		trials_fail ( side, stock::writer ( ).add ( "there is no player " ).number ( player ).add ( "; serve starts them, and they count from 0" ).take ( ) );

		return;

	}

	out->self = visit.sides [ player + 1 ];
	out->at = &visit.sides [ player + 1 ]->at;

}

void match::trials_leave ( void* self ) {

	trial_side& side = *static_cast < trial_side* > ( self );

	if ( !side.guest ) {

		trials_fail ( side, stock::text ( "only a player can leave" ) );

		return;

	}

	if ( !side.left )
		net::client_side_close ( side.guest->session, side.visit->now );

	side.left = true;

}

bool match::trials_picture ( void* self, const lathe::report_spot* title, const lathe::picture_rules* rules ) {

	trial_side& side = *static_cast < trial_side* > ( self );
	trial_result& out = *side.visit->out;
	trial_picture made;
	image::picture got;
	stock::text why;

	for ( trial_side* one : side.visit->sides )
		trials_settle ( one );

	made.title = stock::text ( title->words );
	made.kept = trials_file ( TRIALS_KEPT, side, title->words, ".png" );
	made.made = trials_file ( TRIALS_MADE, side, title->words, ".png" );
	made.marked = trials_file ( TRIALS_MADE, side, title->words, ".difference.png" );

	for ( const trial_picture& before : out.pictures )
		if ( before.kept == made.kept )
			why = stock::writer ( ).add ( "two pictures of the test are named " ).add ( title->words ).take ( );

	bool drawn = why.empty ( ) && trials_drawn ( side, got, why );

	made.fine = drawn && trials_compared ( side, got, *rules, made, why );

	if ( drawn )
		out.pictures.push ( made );

	if ( made.fine )
		return true;

	int32_t before = out.faults.count ( );

	trials_fail ( side, why, title->file, title->line );

	if ( drawn && out.faults.count ( ) > before )
		out.faults.back ( ).picture = out.pictures.count ( ) - 1;

	return false;

}

bool match::trials_drawn ( trial_side& side, image::picture& out, stock::text& why ) {

	stock::list < uint8_t > pixels;
	int32_t width = static_cast < int32_t > ( side.hand.width );
	int32_t height = static_cast < int32_t > ( side.hand.height );

	if ( side.guest )
		trials_view ( &side, true );

	bool drawn = play::play_picture ( *side.play, width, height, pixels, why, nullptr, true );

	if ( side.guest )
		trials_view ( &side, false );

	if ( !drawn )
		return false;

	if ( !out.create ( width, height, image::layout::RGBA8 ) || pixels.count ( ) < out.bytes ( ) ) {

		why = stock::text ( "there is no memory for the picture" );

		return false;

	}

	stock::bytes_copy ( out.pixels, pixels.data ( ), out.bytes ( ) );

	return true;

}

bool match::trials_compared ( trial_side& side, const image::picture& got, const lathe::picture_rules& rules, trial_picture& into, stock::text& why ) {

	const stock::text& root = side.visit->wish->root;
	stock::list < uint8_t > bytes;
	image::picture wanted;
	image::picture marked;
	image::comparing_rules by;
	image::comparing_result found;

	os::file_remove ( stock::path_join ( root, into.marked ) );

	if ( !trials_stored ( root, into.made, got, why ) )
		return false;

	if ( os::file_load ( stock::path_join ( root, into.kept ), bytes ) != os::file_error::NONE ) {

		into.fresh = true;
		why = stock::writer ( ).add ( "no picture " ).add ( into.title ).add ( " is kept yet; look at the new one and accept it" ).take ( );

		return false;

	}

	if ( image::png_read ( bytes.data ( ), bytes.count ( ), wanted ) != image::status::OK || wanted.form != image::layout::RGBA8 ) {

		why = stock::writer ( ).add ( "the kept picture " ).add ( into.kept ).add ( " does not read" ).take ( );

		return false;

	}

	if ( wanted.width != got.width || wanted.height != got.height ) {

		why = stock::writer ( ).add ( "the picture " ).add ( into.title ).add ( " is " ).number ( got.width ).letter ( 'x' ).number ( got.height ).add ( " and the kept one " ).number ( wanted.width ).letter ( 'x' ).number ( wanted.height ).take ( );

		return false;

	}

	by.far = rules.far;

	for ( int32_t i = 0; i < COMPARING_AREAS_MOST; i++ )
		by.leave [ i ] = { rules.leave [ i ].x, rules.leave [ i ].y, rules.leave [ i ].width, rules.leave [ i ].height };

	if ( wanted.same ( got ) )
		return true;

	if ( !image::comparing_run ( wanted, got, by, found, &marked ) ) {

		why = stock::text ( "there is no memory to compare the pictures" );

		return false;

	}

	into.share = found.share;

	if ( found.share <= rules.share )
		return true;

	if ( trials_stored ( root, into.marked, marked, why ) )
		why = stock::writer ( ).add ( "the picture " ).add ( into.title ).add ( " differs in " ).real ( stock::round ( found.share * 10000.0 ) / 100.0 ).add ( "% of its pixels, most at " ).number ( found.x ).add ( ", " ).number ( found.y ).take ( );

	return false;

}

bool match::trials_stored ( const stock::text& root, const stock::text& path, const image::picture& shot, stock::text& why ) {

	stock::text whole = stock::path_join ( root, path );
	stock::list < uint8_t > bytes;

	os::folder_ready ( stock::path_parent ( whole ) );

	if ( image::png_write ( shot, bytes ) && os::file_save ( whole, bytes ) == os::file_error::NONE )
		return true;

	why = stock::writer ( ).add ( "cannot write " ).add ( path ).take ( );

	return false;

}

bool match::trials_accept ( const stock::text& root, trial_result& of, const stock::text& title, int32_t& accepted, stock::text& why ) {

	for ( int32_t i = 0; i < of.pictures.count ( ); i++ ) {

		trial_picture& one = of.pictures [ i ];

		if ( one.fine || ( !title.empty ( ) && one.title != title ) )
			continue;

		stock::text kept = stock::path_join ( root, one.kept );

		os::folder_ready ( stock::path_parent ( kept ) );

		if ( os::file_copy ( stock::path_join ( root, one.made ), kept, true ) != os::file_error::NONE ) {

			why = stock::writer ( ).add ( "cannot write " ).add ( one.kept ).take ( );

			return false;

		}

		one.fine = true;
		accepted++;

		for ( int32_t f = of.faults.count ( ) - 1; f >= 0; f-- )
			if ( of.faults [ f ].picture == i )
				of.faults.remove ( f );

	}

	if ( of.state == trial_state::FAILED && of.faults.empty ( ) )
		of.state = trial_state::PASSED;

	return true;

}

stock::text match::trials_file ( const char* folder, const trial_side& side, const char* title, const char* ending ) {

	stock::writer path;

	path.add ( folder ).letter ( '/' ).add ( side.visit->out->of.name ).letter ( '/' );

	for ( const char* at = title; *at; at++ ) {

		char letter = *at >= 'A' && *at <= 'Z' ? static_cast < char > ( *at - 'A' + 'a' ) : *at;
		bool plain = ( letter >= 'a' && letter <= 'z' ) || ( letter >= '0' && letter <= '9' ) || ( letter & 0x80 ) != 0;

		path.letter ( plain ? letter : '_' );

	}

	if ( side.guest )
		path.add ( "_player_" ).number ( side.visit->sides.find ( const_cast < trial_side* > ( &side ) ) - 1 );

	return path.add ( ending ).take ( );

}

int64_t match::trials_now ( const trial_visit& visit ) {

	return visit.served ? static_cast < int64_t > ( visit.served->server.tick ) : visit.play.ticks;

}

void match::trials_calls ( lathe::trial_calls& out ) {

	out.step = trials_step;
	out.tick = trials_tick;
	out.length = trials_length;
	out.hold = trials_hold;
	out.fail = trials_refuse;
	out.ask = trials_ask;
	out.settle = trials_settle;
	out.made = trials_made;
	out.named = trials_find;
	out.look = trials_look;
	out.faults = trials_faults;
	out.screen = trials_screen;
	out.find = trials_widget;
	out.act = trials_act;
	out.picture = trials_picture;
	out.serve = trials_serve;
	out.player = trials_player;
	out.leave = trials_leave;

}

void match::trials_fail ( trial_side& side, const stock::text& words, const char* file, int32_t line ) {

	const code::module_trial& of = side.visit->out->of;

	if ( side.visit->out->faults.count ( ) >= TRIALS_FAULTS_MOST )
		return;

	trial_fault& made = side.visit->out->faults.emplace ( );

	made.words = !side.visit->served ? words : stock::writer ( ).add ( side.guest ? "player " : "the server" ).add ( side.guest ? stock::writer ( ).number ( side.visit->sides.find ( &side ) - 1 ).take ( ) : stock::text ( ) ).add ( ": " ).add ( words ).take ( );
	made.file = line > 0 ? stock::text ( file ) : of.file;
	made.line = line > 0 ? line : of.line;
	made.tick = trials_now ( *side.visit );

}

int32_t match::trials_hear ( trial_side& side, bool keep ) {

	play::telling_state& telling = side.play->telling;
	int32_t found = 0;

	play::telling_settle ( telling );

	for ( const play::telling_line& one : telling.lines ) {

		if ( one.serial <= side.heard || one.level != lathe::report_level::FAULT )
			continue;

		found++;

		if ( keep )
			trials_fail ( side, stock::writer ( ).add ( one.words ).add ( one.system.empty ( ) || one.system == side.owner.name ? "" : ", said by " ).add ( one.system == side.owner.name ? stock::text ( ) : one.system ).take ( ), one.file.get ( ), one.place );

	}

	side.heard = telling.serial;

	return found;

}

bool match::trials_step ( void* self, int64_t ticks ) {

	trial_visit& visit = *static_cast < trial_side* > ( self )->visit;

	for ( trial_side* side : visit.sides )
		trials_settle ( side );

	for ( int64_t i = 0; i < ticks && trials_beat ( self ); i++ )
		for ( trial_side* side : visit.sides )
			if ( side->hand.open && !side->left )
				play::acting_show ( side->hand );

	return !visit.over;

}

bool match::trials_beat ( void* self ) {

	trial_side& side = *static_cast < trial_side* > ( self );
	trial_visit& visit = *side.visit;
	bool late = trials_now ( visit ) >= visit.most;

	if ( !visit.over && late )
		trials_fail ( side, stock::writer ( ).add ( "took more than " ).real ( visit.out->of.most ).add ( " seconds of game time" ).take ( ) );

	visit.over = visit.over || late;

	if ( visit.over || ( visit.served ? trials_round ( visit ) : play::play_tick ( visit.play, nullptr ) ) )
		return !visit.over;

	visit.over = true;
	trials_fail ( *visit.sides [ 0 ], stock::writer ( ).add ( "the game stopped: " ).add ( visit.sides [ 0 ]->play->problem ).take ( ) );

	return false;

}

void match::trials_view ( void* self, bool on ) {

	net::client_side& session = static_cast < trial_side* > ( self )->guest->session;

	if ( on )
		net::client_side_view_begin ( session, 1.0 );
	else
		net::client_side_view_end ( session );

}

bool match::trials_round ( trial_visit& visit ) {

	if ( !hosted_tick ( *visit.served, visit.now ) )
		return false;

	for ( trial_side* side : visit.sides )
		if ( side->guest )
			joined_update ( *side->guest, visit.now, nullptr, 0 );

	visit.now += static_cast < int64_t > ( net::server_side_interval ( visit.served->server ) * 1.0e9 );

	return true;

}

int64_t match::trials_tick ( void* self ) {

	return trials_now ( *static_cast < trial_side* > ( self )->visit );

}

double match::trials_length ( void* self ) {

	return play::timing_step ( static_cast < trial_side* > ( self )->visit->play.time );

}

bool match::trials_hold ( void* self, const lathe::report_spot* action, int64_t ticks, float x, float y, int32_t player ) {

	trial_side& side = *static_cast < trial_side* > ( self );
	int32_t whole = static_cast < int32_t > ( stock::clamp ( ticks, static_cast < int64_t > ( 1 ), static_cast < int64_t > ( 0x7FFFFFFF ) ) );
	stock::text why;

	if ( side.visit->served && !side.guest )
		why = stock::text ( "the server has no controls; press on one of its players, as in at.player ( 0 ).press" );
	else if ( play::play_hold_action ( *side.play, action->words, whole, x, y, why, player ) )
		return true;

	trials_fail ( side, why, action->file, action->line );

	return false;

}

void match::trials_refuse ( void* self, const lathe::report_spot* where, const lathe::report_value* given, int32_t count ) {

	trial_side& side = *static_cast < trial_side* > ( self );
	stock::writer words;

	play::telling_write ( *side.play->in, where->words, given, count, words );
	trials_fail ( side, words.take ( ), where->file, where->line );

}

int32_t match::trials_ask ( void* self, const lathe::query_info* asked ) {

	trial_side& side = *static_cast < trial_side* > ( self );
	stock::list < world::query >& queries = side.owner.queries;
	world::query made;

	trials_settle ( self );

	for ( int32_t i = 0; i < asked->count; i++ ) {

		if ( world::query_add ( made, asked->types [ i ], static_cast < world::query_access > ( asked->accesses [ i ] ) ) )
			continue;

		trials_fail ( side, stock::text ( "asked for a component the game's code does not register" ) );

		return -1;

	}

	for ( int32_t q = 0; q < queries.count ( ); q++ ) {

		bool same = queries [ q ].terms.count ( ) == made.terms.count ( );

		for ( int32_t i = 0; same && i < made.terms.count ( ); i++ )
			same = queries [ q ].terms [ i ].type == made.terms [ i ].type && queries [ q ].terms [ i ].access == made.terms [ i ].access;

		if ( same )
			return q;

	}

	queries.push ( stock::move ( made ) );

	return queries.count ( ) - 1;

}

void match::trials_settle ( void* self ) {

	trial_side& side = *static_cast < trial_side* > ( self );
	world::command_list* const lists [ 1 ] = { &side.pending };

	world::commands_apply ( *side.play->in, lists, 1 );

}

lathe::entity match::trials_made ( void* self, lathe::entity which ) {

	trial_side& side = *static_cast < trial_side* > ( self );
	world::command_list* const lists [ 1 ] = { &side.pending };
	stock::list < world::entity > made;
	int32_t index = static_cast < int32_t > ( which.index );

	if ( !world::commands_fresh ( { which.index, which.generation } ) )
		return which;

	world::commands_apply ( *side.play->in, lists, 1, &made );

	return index < made.count ( ) ? lathe::entity { made [ index ].index, made [ index ].generation } : lathe::entity ( );

}

lathe::entity match::trials_find ( void* self, const char* name ) {

	trial_side& side = *static_cast < trial_side* > ( self );
	world::world& in = *side.play->in;
	world::query_walk walk;
	world::query_chunk chunk;

	trials_settle ( self );

	while ( in.types.name >= 0 && world::query_each ( in, in.types.name, walk, chunk ) ) {

		for ( int32_t i = 0; i < chunk.count; i++ ) {

			lathe::text called;

			world::cells_read ( in, chunk.ids [ i ], in.types.name, called );

			if ( stock::equal ( world::cells_text ( in, called ), name ? name : "" ) )
				return { chunk.ids [ i ].index, chunk.ids [ i ].generation };

		}

	}

	return lathe::entity ( );

}

const void* match::trials_look ( void* self, lathe::entity which, int32_t type ) {

	trial_side& side = *static_cast < trial_side* > ( self );
	const world::world& in = *side.play->in;
	world::entity one { which.index, which.generation };

	trials_settle ( self );

	if ( type < 0 || !world::entities_alive ( in.entities, one ) || !world::world_has ( in, one, type ) )
		return nullptr;

	const uint8_t* cell = world::world_read ( in, one, type );

	return cell ? static_cast < const void* > ( cell ) : self;

}

int32_t match::trials_faults ( void* self ) {

	return trials_hear ( *static_cast < trial_side* > ( self ), false );

}

void match::trials_screen ( void* self, float width, float height ) {

	trial_side& side = *static_cast < trial_side* > ( self );

	side.hand.width = stock::clamp ( width, 16.0f, 16384.0f );
	side.hand.height = stock::clamp ( height, 16.0f, 16384.0f );

}

const char* match::trials_keep ( trial_side& side, const stock::text& words ) {

	stock::list < char >& made = side.kept.emplace ( );

	made.add ( words.get ( ), words.size ( ) + 1 );

	return made.data ( );

}

void match::trials_widget ( void* self, const char* name, lathe::ui_kind kind, lathe::widget* out ) {

	trial_side& side = *static_cast < trial_side* > ( self );
	stock::list < play::acting_widget > found;

	trials_settle ( self );

	if ( !play::acting_open ( side.hand ) ) {

		trials_fail ( side, side.hand.problem );

		return;

	}

	play::acting_show ( side.hand );
	play::acting_find ( side.play->stage, stock::text ( name ? name : "" ), kind, found );
	out->count = found.count ( );

	if ( found.empty ( ) )
		return;

	const play::acting_widget& one = found [ 0 ];

	out->kind = one.kind;
	out->path = trials_keep ( side, one.path );
	out->words = trials_keep ( side, one.words );
	out->value = trials_keep ( side, one.value );
	out->amount = one.amount;
	out->on = one.on;
	out->enabled = one.enabled;
	out->focused = one.focused;
	out->x = one.x;
	out->y = one.y;
	out->width = one.width;
	out->height = one.height;

}

bool match::trials_act ( void* self, const lathe::widget_act* wanted ) {

	trial_side& side = *static_cast < trial_side* > ( self );
	play::acting_hand& hand = side.hand;
	stock::text name ( wanted->name.words );
	stock::text words ( wanted->words );
	gui::stage_steer way;
	bool fine = false;

	trials_settle ( self );

	switch ( wanted->verb ) {

		case lathe::widget_verb::CLICK: fine = play::acting_click ( hand, name, wanted->kind ); break;
		case lathe::widget_verb::SLIDE: fine = play::acting_slide ( hand, name, wanted->x ); break;
		case lathe::widget_verb::WRITE: fine = play::acting_write ( hand, name, words ); break;
		case lathe::widget_verb::DRAG: fine = play::acting_drag ( hand, name, words, wanted->x, wanted->y ); break;

		default:

			way.dx = wanted->x > 0.0f ? 1 : wanted->x < 0.0f ? -1 : 0;
			way.dy = wanted->y > 0.0f ? 1 : wanted->y < 0.0f ? -1 : 0;
			way.confirm = wanted->verb == lathe::widget_verb::CONFIRM;
			way.back = wanted->verb == lathe::widget_verb::BACK;
			fine = play::acting_steer ( hand, way );

	}

	if ( !fine && !side.visit->over )
		trials_fail ( side, hand.problem, wanted->name.file, wanted->name.line );

	return fine;

}