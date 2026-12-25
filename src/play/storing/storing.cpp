#include "play/storing/storing.h"
#include "play/session/session.h"
#include "os/time/clock/clock.h"

bool play::storing_hear ( void* given, lathe::save_act act, const char* slot, const char* title, int32_t& number, lathe::save_facts* out ) {

	play_state& state = *static_cast < play_state* > ( given );
	storing_state& of = state.storing;
	os::lock_hold hold ( of.guard );

	if ( of.folder.empty ( ) || state.watch.on )
		return false;

	if ( act == lathe::save_act::COUNT || act == lathe::save_act::LOOK || act == lathe::save_act::FIND ) {

		storing_look ( of );

		if ( act == lathe::save_act::COUNT )
			number = of.found.count ( );

		if ( act == lathe::save_act::FIND )
			number = storing_find ( of, stock::text ( slot ? slot : "" ) );

		if ( act == lathe::save_act::COUNT )
			return true;

		if ( number < 0 || number >= of.found.count ( ) )
			return false;

		if ( out ) {

			const slot_entry& one = of.found [ number ];

			out->slot = one.name.get ( );
			out->title = one.head.title.get ( );
			out->problem = one.problem.get ( );
			out->tick = static_cast < int64_t > ( one.head.tick );
			out->written = static_cast < int64_t > ( one.head.written / 1000000000ull );
			out->size = one.size;

		}

		return true;

	}

	if ( state.hearing.hushed || of.asks.count ( ) >= STORING_ASKS_MOST )
		return false;

	storing_ask made;

	made.act = act;
	made.slot = stock::text ( slot ? slot : "" );
	made.title = stock::text ( title ? title : "" );

	if ( !saving_slot ( made.slot ) || made.title.size ( ) > SAVING_TITLE_MOST )
		return false;

	if ( act == lathe::save_act::OPEN ) {

		storing_look ( of );

		int32_t at = storing_find ( of, made.slot );

		if ( at < 0 || !of.found [ at ].problem.empty ( ) )
			return false;

	}

	of.asks.push ( stock::move ( made ) );

	return true;

}

void play::storing_look ( storing_state& of ) {

	if ( of.listed )
		return;

	slots_list ( of.folder, of.found );
	of.listed = true;

}

int32_t play::storing_find ( const storing_state& of, const stock::text& slot ) {

	for ( int32_t i = 0; i < of.found.count ( ); i++ )
		if ( of.found [ i ].name == slot )
			return i;

	return -1;

}

bool play::storing_run ( play_state& state, const storing_ask& one, stock::text& why ) {

	storing_state& of = state.storing;
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > saved;
	save_head head;

	if ( one.act == lathe::save_act::DROP )
		return slots_drop ( of.folder, one.slot, why );

	if ( one.act == lathe::save_act::RESTORE )
		return slots_restore ( of.folder, one.slot, why );

	if ( one.act == lathe::save_act::OPEN )
		return slots_take ( of.folder, one.slot, bytes, why ) && saving_unpack ( bytes, of.game, head, saved, why ) && play_resume ( state, saved, why );

	head.game = of.game;
	head.title = one.title;
	head.tick = static_cast < uint64_t > ( state.ticks );
	head.written = static_cast < uint64_t > ( os::calendar_now ( ) );

	if ( saving_pack ( head, *state.in, bytes ) )
		return slots_keep ( of.folder, one.slot, bytes, why );

	why = "the game is too large to save";

	return false;

}

bool play::storing_settle ( play_state& state ) {

	stock::list < storing_ask > asks;
	bool opened = false;

	if ( !state.playing || !state.in )
		return false;

	{

		os::lock_hold hold ( state.storing.guard );

		asks = stock::move ( state.storing.asks );
		state.storing.asks.clear ( );

	}

	for ( const storing_ask& one : asks ) {

		stock::text why;
		bool fine = storing_run ( state, one, why );

		opened = opened || ( fine && one.act == lathe::save_act::OPEN );

		if ( !fine )
			telling_wrong ( state.telling, *state.in, why );

	}

	if ( asks.empty ( ) )
		return false;

	os::lock_hold hold ( state.storing.guard );

	state.storing.listed = false;

	return opened;

}

void play::storing_forget ( storing_state& of ) {

	os::lock_hold hold ( of.guard );

	of.asks.clear ( );
	of.listed = false;

}