#include "play/sound_log/sound_log.h"
#include "play/hearing/hearing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/writer/writer.h"

const char* play::log_word ( log_kind kind ) {

	const char* words [ 7 ] = { "started", "ended", "heard again", "unheard", "asked", "problem", "refused" };

	return words [ static_cast < int32_t > ( kind ) ];

}

void play::log_add ( sound_log& log, double second, log_kind kind, const stock::text& name, const stock::text& bus, double value ) {

	bool joins = kind == log_kind::ASKED || kind == log_kind::PROBLEM;

	for ( int32_t i = log.entries.count ( ) - 1; joins && i >= 0 && i >= log.entries.count ( ) - SOUND_LOG_NEAR; i-- ) {

		log_entry& before = log.entries [ i ];

		if ( before.kind != kind || !( before.name == name ) || !( before.bus == bus ) || second - before.second > SOUND_LOG_JOIN )
			continue;

		before.times++;
		before.value = value;
		before.second = second;
		log.written++;

		return;

	}

	if ( log.entries.count ( ) >= SOUND_LOG_KEPT ) {

		stock::list < log_entry > kept;

		for ( int32_t i = SOUND_LOG_KEPT / 4; i < log.entries.count ( ); i++ )
			kept.push ( stock::move ( log.entries [ i ] ) );

		log.entries = stock::move ( kept );

	}

	log_entry made;

	made.second = second;
	made.kind = kind;
	made.name = name;
	made.bus = bus;
	made.value = value;
	log.entries.push ( stock::move ( made ) );
	log.written++;

}

void play::log_follow ( hearing_state& state ) {

	sound_log& log = state.log;
	const sound::mixer& mixer = state.mixer;

	if ( !log.on || !mixer.started ( ) )
		return;

	double now = static_cast < double > ( mixer.now ( ) ) / mixer.settings.sample_rate;

	log.slots.resize ( mixer.settings.voices );

	for ( int32_t i = 0; i < log.slots.count ( ); i++ ) {

		const sound::voice_report& each = mixer.reports [ i ];
		log_slot& slot = log.slots [ i ];
		uint32_t generation = each.generation.load ( );
		bool taken = each.taken.load ( ) != 0;

		if ( slot.taken && ( !taken || slot.generation != generation ) )
			log_add ( log, now, log_kind::ENDED, slot.name, slot.bus, now - slot.started );

		if ( taken && ( !slot.taken || slot.generation != generation ) ) {

			slot.name = hearing_source_name ( state, each.source.load ( ) );
			slot.bus = hearing_bus_name ( state, each.bus.load ( ) );
			slot.started = now;
			slot.mixed = true;
			log_add ( log, now, log_kind::STARTED, slot.name, slot.bus );

		}

		slot.taken = taken;
		slot.generation = generation;

	}

	for ( int32_t i = 0; i < log.slots.count ( ); i++ ) {

		log_slot& slot = log.slots [ i ];
		bool mixed = mixer.reports [ i ].mixed.load ( ) != 0;

		if ( !slot.taken || mixed == slot.mixed )
			continue;

		slot.mixed = mixed;
		log_add ( log, now, mixed ? log_kind::HEARD : log_kind::UNHEARD, slot.name, slot.bus );

	}

	int32_t refused = mixer.counts ( ).refused;

	if ( refused > log.refused )
		log_add ( log, now, log_kind::REFUSED, stock::text ( "no voice was free" ), stock::text ( ), refused - log.refused );

	log.refused = refused;

	if ( !state.problem.empty ( ) && !( state.problem == log.problem ) )
		log_add ( log, now, log_kind::PROBLEM, state.problem, stock::text ( ) );

	log.problem = state.problem;

}

void play::log_asked ( hearing_state& state, const lathe::sound_request& one ) {

	stock::writer said;
	const char* name = one.name ? one.name : "";
	double value = 0.0;

	if ( !state.log.on )
		return;

	switch ( one.act ) {

		case lathe::sound_act::BUS_GAIN:

			said.add ( "level" );
			value = static_cast < double > ( one.value );

			break;

		case lathe::sound_act::BUS_MUTE:

			said.add ( one.value != 0.0f ? "mute" : "unmute" );

			break;

		case lathe::sound_act::EFFECT:

			said.add ( name ).letter ( ' ' ).add ( one.setting ? one.setting : "" );
			value = static_cast < double > ( one.value );

			break;

		case lathe::sound_act::EFFECT_ENABLE:

			said.add ( name ).add ( one.value != 0.0f ? " on" : " off" );

			break;

		case lathe::sound_act::MUSIC:

			said.add ( one.name ? "music " : "music ends" ).add ( name );

			break;

		case lathe::sound_act::CHOOSE:

			said.add ( name ).letter ( ' ' ).add ( one.setting ? one.setting : "" );

			break;

		case lathe::sound_act::SCORE:

			said.add ( "score " ).add ( name );

			break;

		case lathe::sound_act::PART:

			said.add ( "part " ).add ( name );

			break;

		case lathe::sound_act::SCORE_END:

			said.add ( "score ends" );

			break;

		case lathe::sound_act::LAYER:

			said.add ( "layer " ).add ( name );
			value = static_cast < double > ( one.value );

			break;

		case lathe::sound_act::VALUE:

			said.add ( "value " ).add ( name );
			value = static_cast < double > ( one.value );

			break;

		case lathe::sound_act::TUNE:

			said.add ( "tune " ).add ( name ).letter ( ' ' ).add ( one.setting ? one.setting : "" );
			value = static_cast < double > ( one.value );

			break;

		case lathe::sound_act::MOOD:

			said.add ( one.name ? "mood " : "no mood" ).add ( name );

			break;

		default:

			return;

	}

	log_add ( state.log, static_cast < double > ( state.mixer.now ( ) ) / state.mixer.settings.sample_rate, log_kind::ASKED, said.take ( ), stock::text ( one.bus ? one.bus : "" ), value );

}

stock::text play::log_words ( const log_entry& one ) {

	stock::writer said;

	said.add ( one.name );

	if ( one.kind == log_kind::ENDED )
		said.add ( " after " ).fixed ( one.value, 2 ).add ( " s" );
	else if ( one.value != 0.0 )
		said.letter ( ' ' ).fixed ( one.value, one.kind == log_kind::REFUSED ? 0 : 2 );

	if ( one.times > 1 )
		said.add ( ", " ).number ( one.times ).add ( " times" );

	return said.take ( );

}

stock::text play::log_line ( const log_entry& one ) {

	stock::writer said;

	said.fixed ( one.second, 3 ).add ( "  " ).add ( log_word ( one.kind ) ).add ( "  " ).add ( log_words ( one ) );

	if ( !one.bus.empty ( ) )
		said.add ( " on " ).add ( one.bus );

	return said.take ( );

}

bool play::log_matches ( const log_entry& one, const char* find ) {

	return !find || !find [ 0 ] || stock::contains_folded ( log_line ( one ).get ( ), find );

}