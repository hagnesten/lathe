#include "play/proving/proving.h"
#include "play/enacting/enacting.h"
#include "play/enrolling/enrolling.h"
#include "world/binary/binary.h"
#include "world/cells/cells.h"
#include "world/events/events.h"
#include "world/lines/lines.h"
#include "world/passage/passage.h"
#include "world/patterns/patterns.h"
#include "world/scenes/scenes.h"
#include "world/store/store.h"
#include "world/tags/tags.h"
#include "os/time/clock/clock.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

void play::proving_run ( const proof_wish& wish, const trial& of, proof& out ) {

	play_state state;
	int64_t began = os::clock_now ( );

	out.ran = true;
	out.fine = proving_open ( wish, of, state, out.why ) && proving_play ( state, of, out );
	out.ticks = state.ticks;
	play_stop ( state );
	out.took = os::clock_now ( ) - began;

}

bool play::proving_open ( const proof_wish& wish, const trial& of, play_state& state, stock::text& why ) {

	world::world authored;
	world::schedule plan;
	code::module_host host;
	const stock::text* letters = nullptr;
	bool fine = true;

	int32_t file = world::passage_find ( *wish.stocked, of.scene.get ( ) );

	if ( file >= 0 )
		letters = &wish.stocked->scene_files [ file ].letters;

	if ( !letters ) {

		why = stock::writer ( ).add ( "the game has no scene " ).add ( of.scene ).take ( );

		return false;

	}

	world::world_start ( authored );
	code::module_host_start ( host, authored, plan );

	for ( const code::module_entry entry : *wish.modules )
		fine = fine && code::module_register ( host, entry, why );

	fine = fine && proving_scene ( wish, of, *letters, authored, why );

	if ( fine ) {

		state.remembering = false;
		state.time = wish.time;
		state.asking.closed = true;

		if ( wish.controls ) {

			state.controls = *wish.controls;
			state.controlled = true;
			input::remapping_start ( state.desk, state.controls );
			state.stage.desk = &state.desk;

		}

		fine = play_start ( state, authored, *wish.modules );
		why = fine ? why : state.problem;

	}

	code::module_host_stop ( host );

	return fine;

}

bool play::proving_scene ( const proof_wish& wish, const trial& of, const stock::text& letters, world::world& into, stock::text& why ) {

	world::scene_set set;
	stock::list < enroll_note > notes;

	if ( wish.tags )
		world::tags_add_all ( into.types, *wish.tags );

	world::patterns_share ( *wish.stocked, into );

	if ( !wish.root.empty ( ) && !enrolling_load ( into, wish.root, stock::text ( ), notes ) ) {

		for ( const enroll_note& one : notes )
			if ( one.failed && why.empty ( ) )
				why = stock::writer ( ).add ( one.path ).add ( ", " ).add ( one.words ).take ( );

		return false;

	}

	world::scenes_start ( set, 1 );

	if ( world::scenes_load ( into, set, of.scene.get ( ), letters.get ( ), letters.size ( ), why ) == SCENE_NONE ) {

		why = stock::writer ( ).add ( of.scene ).add ( ", " ).add ( why ).take ( );

		return false;

	}

	world::passage_first ( into, of.scene );

	return true;

}

bool play::proving_play ( play_state& state, const trial& of, proof& out ) {

	double step = timing_step ( state.time );
	int64_t last = static_cast < int64_t > ( stock::ceil ( static_cast < double > ( of.seconds ) / step ) );
	stock::list < bool > done;

	done.fill ( of.steps.count ( ), false );

	for ( int64_t tick = 0; tick <= last; tick++ ) {

		double now = static_cast < double > ( tick ) * step + step * 0.5;

		for ( int32_t i = 0; i < of.steps.count ( ); i++ ) {

			const trial_step& one = of.steps [ i ];
			stock::text why;

			if ( done [ i ] || now < static_cast < double > ( one.at ) )
				continue;

			bool ends = now + step > static_cast < double > ( one.until );
			bool holds = one.act == trial_act::EXPECT ? proving_holds ( state, one, why ) : proving_act ( state, one, step, why );

			if ( holds && ( ends || !one.always || one.act != trial_act::EXPECT ) )
				done [ i ] = true;

			if ( holds || ( !ends && !one.always && one.act == trial_act::EXPECT ) )
				continue;

			out.step = i;
			out.why = stock::writer ( ).add ( "step " ).number ( i ).add ( ", " ).add ( trials_title ( one ) ).add ( ", at " ).real ( static_cast < float > ( static_cast < double > ( tick ) * step ) ).add ( " s: " ).add ( why ).take ( );

			return false;

		}

		if ( tick == last )
			break;

		if ( !play_tick ( state, nullptr ) ) {

			out.why = stock::writer ( ).add ( "the game stopped on tick " ).number ( tick + 1 ).add ( ": " ).add ( state.problem ).take ( );

			return false;

		}

		if ( !of.faults && !proving_quiet ( state, out.why ) )
			return false;

	}

	return true;

}

bool play::proving_act ( play_state& state, const trial_step& one, double step, stock::text& why ) {

	world::world& in = *state.in;

	if ( one.act == trial_act::HOLD )
		return play_hold_action ( state, one.word.get ( ), stock::max ( 1, static_cast < int32_t > ( stock::round ( static_cast < double > ( one.until - one.at ) / step ) ) ), one.x, one.y, why, one.player - 1 );

	lathe::deed_sent word;

	word.word = lathe::event_key ( one.word.get ( ) );
	word.value = one.x;
	world::events_post ( in, in.types.deed_sent, &word, sizeof ( word ) );

	return true;

}

bool play::proving_holds ( play_state& state, const trial_step& one, stock::text& why ) {

	world::world& in = *state.in;
	world::entity who = enacting_named ( in, one.who );
	stock::list < enacting_leaf > leaves;
	int32_t type = TYPES_NONE;
	double wanted = 0.0;

	if ( one.test == trial_test::GONE || one.test == trial_test::EXISTS ) {

		bool holds = who.valid ( ) == ( one.test == trial_test::EXISTS );

		if ( !holds )
			why = stock::writer ( ).add ( one.who ).add ( who.valid ( ) ? " is still there" : " is not there" ).take ( );

		return holds;

	}

	if ( !who.valid ( ) ) {

		why = stock::writer ( ).add ( one.who ).add ( " is not there" ).take ( );

		return false;

	}

	if ( !enacting_reach ( in, who, one.field, type, leaves, why ) )
		return false;

	const enacting_leaf& leaf = leaves [ 0 ];
	const uint8_t* cell = world::world_read ( in, who, type ) + leaf.offset;
	bool plain = one.test == trial_test::EQUAL || one.test == trial_test::NOT_EQUAL;

	if ( leaf.field->kind == world::field_kind::TEXT && plain ) {

		world::store_handle handle;

		stock::bytes_copy ( &handle, cell, sizeof ( handle ) );

		const char* written = world::store_text ( in.data, handle );
		stock::text now ( written ? written : "" );
		bool holds = ( now == one.value ) == ( one.test == trial_test::EQUAL );

		if ( !holds )
			why = stock::writer ( ).add ( "it is \"" ).add ( now ).letter ( '"' ).take ( );

		return holds;

	}

	if ( leaves.count ( ) != 1 || !world::binary_numeric ( leaf.field->kind ) ) {

		why = stock::writer ( ).add ( one.field ).add ( leaves.count ( ) != 1 ? " holds several numbers; name one, such as position.value.y" : " cannot be held against a value" ).take ( );

		return false;

	}

	int32_t named = leaf.field->names.find ( one.value );

	if ( one.value == "true" || one.value == "false" ) {

		wanted = one.value == "true" ? 1.0 : 0.0;

	} else if ( named >= 0 ) {

		wanted = static_cast < double > ( named );

	} else if ( !stock::scan_real ( one.value.get ( ), one.value.size ( ), wanted ).fine ) {

		why = stock::writer ( ).add ( one.value.empty ( ) ? "nothing" : one.value.get ( ) ).add ( " is no value for it" ).take ( );

		return false;

	}

	double now = world::binary_number ( cell, leaf.field->kind );

	if ( proving_compare ( one.test, now, wanted ) )
		return true;

	why = stock::writer ( ).add ( "it is " ).real ( static_cast < float > ( now ) ).take ( );

	return false;

}

bool play::proving_compare ( trial_test test, double now, double wanted ) {

	bool close = stock::abs ( now - wanted ) <= PROVING_CLOSE * stock::max ( 1.0, stock::abs ( wanted ) );

	switch ( test ) {

		case trial_test::ABOVE: return now > wanted;
		case trial_test::BELOW: return now < wanted;
		case trial_test::AT_LEAST: return now >= wanted;
		case trial_test::AT_MOST: return now <= wanted;
		case trial_test::EQUAL: return close;
		case trial_test::NOT_EQUAL: return !close;
		default: return false;

	}

}

bool play::proving_quiet ( const play_state& state, stock::text& why ) {

	if ( state.telling.wrong == 0 )
		return true;

	for ( const telling_line& one : state.telling.lines ) {

		if ( one.level != lathe::report_level::FAULT )
			continue;

		why = stock::writer ( ).add ( "the game told of a fault on tick " ).number ( one.tick ).add ( ": " ).add ( one.words ).take ( );

		return false;

	}

	return true;

}