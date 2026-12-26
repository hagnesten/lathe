#include "play/trials/trials.h"
#include "os/time/clock/clock.h"
#include "play/interface/interface.h"
#include "play/telling/telling.h"
#include "play/timing/timing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"
#include "world/assets/assets.h"
#include "world/binary/binary.h"
#include "world/cells/cells.h"
#include "world/passage/passage.h"
#include "world/patterns/patterns.h"
#include "world/queries/queries.h"
#include "world/tags/tags.h"

bool play::trials_gather ( const stock::list < code::module_entry >& modules, stock::list < trial_result >& out, stock::text& why ) {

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

bool play::trials_named ( const trial_result& one, const stock::text& wanted ) {

	return wanted.empty ( ) || stock::contains_folded ( one.of.name.get ( ), wanted.get ( ) ) || stock::contains_folded ( one.of.title.get ( ), wanted.get ( ) );

}

void play::trials_run ( const trial_wish& wish, trial_result& out ) {

	trial_visit visit;
	lathe::trial_calls calls;
	lathe::trial at;
	int64_t began = os::clock_now ( );

	out.faults.clear ( );
	out.ticks = 0;
	visit.out = &out;

	if ( trials_open ( wish, visit ) ) {

		trials_calls ( calls );
		at.calls = &calls;
		at.self = &visit;
		at.at = &visit.at;
		out.of.run ( at );
		trials_settle ( &visit );
		trials_hear ( visit, true );
		out.ticks = visit.play.ticks;
		play_stop ( visit.play );

	}

	out.took = os::clock_now ( ) - began;
	out.state = out.faults.empty ( ) ? trial_state::PASSED : trial_state::FAILED;

}

bool play::trials_open ( const trial_wish& wish, trial_visit& visit ) {

	const code::module_trial& of = visit.out->of;
	world::world bare;
	stock::list < uint8_t > bytes;

	world::world_start ( bare );
	world::tags_add_all ( bare.types, wish.tags );
	world::binary_write ( bare, bytes );
	visit.play.remembering = false;

	if ( wish.like ) {

		visit.play.time = wish.like->time;
		visit.play.layers = wish.like->layers;
		visit.play.hearing.root = wish.like->hearing.root;
		visit.play.hearing.mixer_file = wish.like->hearing.mixer_file;
		play_controls_share ( *wish.like, visit.play );
		interface_style_want ( visit.play.stage, wish.like->stage.sheet_root, wish.like->stage.sheet_path );
		interface_strings_want ( visit.play.stage, wish.like->stage.strings_root, wish.like->stage.strings_folder, wish.like->stage.strings_language );

	}

	if ( !play_open ( visit.play, bytes.data ( ), bytes.count ( ), *wish.modules, true ) ) {

		trials_fail ( visit, visit.play.problem );

		return false;

	}

	world::world& in = *visit.play.in;

	if ( wish.files ) {

		world::assets_share ( *wish.files, in );
		world::patterns_share ( *wish.files, in );

	}

	visit.most = static_cast < int64_t > ( stock::ceil ( of.most / timing_step ( visit.play.time ) ) );
	visit.hand.play = &visit.play;
	visit.hand.tick = trials_beat;
	visit.hand.given = &visit;
	visit.hand.width = wish.width;
	visit.hand.height = wish.height;
	visit.record.name = of.name;
	visit.record.when = world::phase::FRAME;
	visit.owner.name = of.name;
	visit.owner.host = &visit.play.host;
	visit.place.in = &in;
	visit.place.commands = &visit.pending;
	visit.place.record = &visit.record;
	visit.bridge.system = &visit.place;
	visit.bridge.owner = &visit.owner;
	visit.at.calls = &visit.play.host.calls;
	visit.at.self = &visit.bridge;

	if ( of.scene.empty ( ) || world::passage_open ( in, world::passage_find ( in, of.scene.get ( ) ) ) )
		return true;

	trials_fail ( visit, in.scene_problem.empty ( ) ? stock::writer ( ).add ( "the project has no scene " ).add ( of.scene ).take ( ) : in.scene_problem );
	play_stop ( visit.play );

	return false;

}

void play::trials_calls ( lathe::trial_calls& out ) {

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

}

void play::trials_fail ( trial_visit& visit, const stock::text& words, const char* file, int32_t line ) {

	const code::module_trial& of = visit.out->of;

	if ( visit.out->faults.count ( ) >= TRIALS_FAULTS_MOST )
		return;

	trial_fault& made = visit.out->faults.emplace ( );

	made.words = words;
	made.file = line > 0 ? stock::text ( file ) : of.file;
	made.line = line > 0 ? line : of.line;
	made.tick = visit.play.ticks;

}

int32_t play::trials_hear ( trial_visit& visit, bool keep ) {

	telling_state& telling = visit.play.telling;
	int32_t found = 0;

	telling_settle ( telling );

	for ( const telling_line& one : telling.lines ) {

		if ( one.serial <= visit.heard || one.level != lathe::report_level::FAULT )
			continue;

		found++;

		if ( keep )
			trials_fail ( visit, stock::writer ( ).add ( one.words ).add ( one.system.empty ( ) || one.system == visit.owner.name ? "" : ", said by " ).add ( one.system == visit.owner.name ? stock::text ( ) : one.system ).take ( ), one.file.get ( ), one.place );

	}

	visit.heard = telling.serial;

	return found;

}

bool play::trials_step ( void* self, int64_t ticks ) {

	trial_visit& visit = *static_cast < trial_visit* > ( self );

	trials_settle ( self );

	for ( int64_t i = 0; i < ticks && trials_beat ( self ); i++ )
		if ( visit.hand.open )
			acting_show ( visit.hand );

	return !visit.over;

}

bool play::trials_beat ( void* self ) {

	trial_visit& visit = *static_cast < trial_visit* > ( self );
	bool late = visit.play.ticks >= visit.most;

	if ( !visit.over && late )
		trials_fail ( visit, stock::writer ( ).add ( "took more than " ).real ( visit.out->of.most ).add ( " seconds of game time" ).take ( ) );

	visit.over = visit.over || late;

	if ( visit.over || play_tick ( visit.play, nullptr ) )
		return !visit.over;

	visit.over = true;
	trials_fail ( visit, stock::writer ( ).add ( "the game stopped: " ).add ( visit.play.problem ).take ( ) );

	return false;

}

int64_t play::trials_tick ( void* self ) {

	return static_cast < trial_visit* > ( self )->play.ticks;

}

double play::trials_length ( void* self ) {

	return timing_step ( static_cast < trial_visit* > ( self )->play.time );

}

bool play::trials_hold ( void* self, const lathe::report_spot* action, int64_t ticks, float x, float y, int32_t player ) {

	trial_visit& visit = *static_cast < trial_visit* > ( self );
	int32_t whole = static_cast < int32_t > ( stock::clamp ( ticks, static_cast < int64_t > ( 1 ), static_cast < int64_t > ( 0x7FFFFFFF ) ) );
	stock::text why;

	if ( play_hold_action ( visit.play, action->words, whole, x, y, why, player ) )
		return true;

	trials_fail ( visit, why, action->file, action->line );

	return false;

}

void play::trials_refuse ( void* self, const lathe::report_spot* where, const lathe::report_value* given, int32_t count ) {

	trial_visit& visit = *static_cast < trial_visit* > ( self );
	stock::writer words;

	telling_write ( *visit.play.in, where->words, given, count, words );
	trials_fail ( visit, words.take ( ), where->file, where->line );

}

int32_t play::trials_ask ( void* self, const lathe::query_info* asked ) {

	trial_visit& visit = *static_cast < trial_visit* > ( self );
	stock::list < world::query >& queries = visit.owner.queries;
	world::query made;

	trials_settle ( self );

	for ( int32_t i = 0; i < asked->count; i++ ) {

		if ( world::query_add ( made, asked->types [ i ], static_cast < world::query_access > ( asked->accesses [ i ] ) ) )
			continue;

		trials_fail ( visit, stock::text ( "asked for a component the game's code does not register" ) );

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

void play::trials_settle ( void* self ) {

	trial_visit& visit = *static_cast < trial_visit* > ( self );
	world::command_list* const lists [ 1 ] = { &visit.pending };

	world::commands_apply ( *visit.play.in, lists, 1 );

}

lathe::entity play::trials_made ( void* self, lathe::entity which ) {

	trial_visit& visit = *static_cast < trial_visit* > ( self );
	world::command_list* const lists [ 1 ] = { &visit.pending };
	stock::list < world::entity > made;
	int32_t index = static_cast < int32_t > ( which.index );

	if ( !world::commands_fresh ( { which.index, which.generation } ) )
		return which;

	world::commands_apply ( *visit.play.in, lists, 1, &made );

	return index < made.count ( ) ? lathe::entity { made [ index ].index, made [ index ].generation } : lathe::entity ( );

}

lathe::entity play::trials_find ( void* self, const char* name ) {

	trial_visit& visit = *static_cast < trial_visit* > ( self );
	world::world& in = *visit.play.in;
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

const void* play::trials_look ( void* self, lathe::entity which, int32_t type ) {

	trial_visit& visit = *static_cast < trial_visit* > ( self );
	const world::world& in = *visit.play.in;
	world::entity one { which.index, which.generation };

	trials_settle ( self );

	if ( type < 0 || !world::entities_alive ( in.entities, one ) || !world::world_has ( in, one, type ) )
		return nullptr;

	const uint8_t* cell = world::world_read ( in, one, type );

	return cell ? static_cast < const void* > ( cell ) : self;

}

int32_t play::trials_faults ( void* self ) {

	return trials_hear ( *static_cast < trial_visit* > ( self ), false );

}

void play::trials_screen ( void* self, float width, float height ) {

	trial_visit& visit = *static_cast < trial_visit* > ( self );

	visit.hand.width = stock::clamp ( width, 16.0f, 16384.0f );
	visit.hand.height = stock::clamp ( height, 16.0f, 16384.0f );

}

const char* play::trials_keep ( trial_visit& visit, const stock::text& words ) {

	stock::list < char >& made = visit.kept.emplace ( );

	made.add ( words.get ( ), words.size ( ) + 1 );

	return made.data ( );

}

void play::trials_widget ( void* self, const char* name, lathe::ui_kind kind, lathe::widget* out ) {

	trial_visit& visit = *static_cast < trial_visit* > ( self );
	stock::list < acting_widget > found;

	trials_settle ( self );

	if ( !acting_open ( visit.hand ) ) {

		trials_fail ( visit, visit.hand.problem );

		return;

	}

	acting_show ( visit.hand );
	acting_find ( visit.play.stage, stock::text ( name ? name : "" ), kind, found );
	out->count = found.count ( );

	if ( found.empty ( ) )
		return;

	const acting_widget& one = found [ 0 ];

	out->kind = one.kind;
	out->path = trials_keep ( visit, one.path );
	out->words = trials_keep ( visit, one.words );
	out->value = trials_keep ( visit, one.value );
	out->amount = one.amount;
	out->on = one.on;
	out->enabled = one.enabled;
	out->focused = one.focused;
	out->x = one.x;
	out->y = one.y;
	out->width = one.width;
	out->height = one.height;

}

bool play::trials_act ( void* self, const lathe::widget_act* wanted ) {

	trial_visit& visit = *static_cast < trial_visit* > ( self );
	acting_hand& hand = visit.hand;
	stock::text name ( wanted->name.words );
	stock::text words ( wanted->words );
	gui::stage_steer way;
	bool fine = false;

	trials_settle ( self );

	switch ( wanted->verb ) {

		case lathe::widget_verb::CLICK: fine = acting_click ( hand, name, wanted->kind ); break;
		case lathe::widget_verb::SLIDE: fine = acting_slide ( hand, name, wanted->x ); break;
		case lathe::widget_verb::WRITE: fine = acting_write ( hand, name, words ); break;
		case lathe::widget_verb::DRAG: fine = acting_drag ( hand, name, words, wanted->x, wanted->y ); break;

		default:

			way.dx = wanted->x > 0.0f ? 1 : wanted->x < 0.0f ? -1 : 0;
			way.dy = wanted->y > 0.0f ? 1 : wanted->y < 0.0f ? -1 : 0;
			way.confirm = wanted->verb == lathe::widget_verb::CONFIRM;
			way.back = wanted->verb == lathe::widget_verb::BACK;
			fine = acting_steer ( hand, way );

	}

	if ( !fine && !visit.over )
		trials_fail ( visit, hand.problem, wanted->name.file, wanted->name.line );

	return fine;

}