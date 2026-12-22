#include "sound/mixing/rig/rig.h"
#include "stock/strings/writer/writer.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/allocator/allocator.h"

sound::desk_rig::~desk_rig ( ) {

	rig_forget ( *this );

}

void sound::rig_forget ( desk_rig& rig ) {

	for ( rig_bus& each : rig.buses )
		for ( rig_effect& one : each.effects )
			stock::destroy ( one.unit );

	for ( rig_retired& one : rig.retired )
		stock::destroy ( one.unit );

	rig.target = nullptr;
	rig.buses.clear ( );
	rig.retired.clear ( );
	rig.applied = desk ( );

}

void sound::rig_retire ( desk_rig& rig, effect_unit* unit, bool released ) {

	if ( !unit )
		return;

	rig_retired made;

	made.unit = unit;
	made.after = released && rig.target ? rig.target->blocks ( ) + 2 : RIG_NEVER;
	rig.retired.push ( made );

}

int32_t sound::rig_reclaim ( desk_rig& rig ) {

	int32_t freed = 0;

	if ( !rig.target || rig.retired.empty ( ) )
		return 0;

	int64_t now = rig.target->blocks ( );

	for ( int32_t i = rig.retired.count ( ) - 1; i >= 0; i-- ) {

		if ( rig.retired [ i ].after > now )
			continue;

		stock::destroy ( rig.retired [ i ].unit );
		rig.retired.remove ( i );
		freed++;

	}

	return freed;

}

bool sound::rig_apply ( desk_rig& rig, mixer& into, const desk& wanted, int32_t fade_frames, stock::text& why ) {

	if ( !into.started ( ) ) {

		why = stock::text ( "the mixer is not running" );

		return false;

	}

	if ( wanted.buses.empty ( ) || !( wanted.buses [ 0 ].name == DESK_MASTER ) ) {

		why = stock::text ( "a mixer starts with its master bus" );

		return false;

	}

	if ( rig.target != &into )
		rig_forget ( rig );

	rig.target = &into;
	rig_reclaim ( rig );

	if ( rig.buses.empty ( ) ) {

		rig_bus master;

		master.name = stock::text ( DESK_MASTER );
		master.id = MIXER_MASTER;
		rig.buses.push ( stock::move ( master ) );

	}

	stock::list < rig_bus > made;
	bool shaped = false;

	for ( int32_t b = 0; b < wanted.buses.count ( ); b++ ) {

		const desk_bus& one = wanted.buses [ b ];
		int32_t old = rig_find ( rig, one.name.get ( ) );
		int32_t above = b == 0 ? -1 : desk_find ( wanted, one.parent.get ( ) );
		rig_bus next;

		next.name = one.name;
		next.parent = above >= 0 && above < made.count ( ) ? made [ above ].id : ( b == 0 ? RIG_NONE : MIXER_MASTER );
		next.decibels = one.decibels;
		next.mute = one.mute;
		next.solo = one.solo;
		next.heard = one.heard;

		if ( old >= 0 ) {

			next.id = rig.buses [ old ].id;
			shaped = shaped || rig.buses [ old ].parent != next.parent;

		} else {

			next.id = into.open_bus ( next.parent );

			if ( next.id < 0 ) {

				why = stock::writer ( ).add ( "the mixer has no room for the bus " ).add ( one.name ).take ( );

				return false;

			}

			rig_bus fresh;

			fresh.name = one.name;
			fresh.id = next.id;
			fresh.parent = next.parent;
			rig.buses.push ( stock::move ( fresh ) );

		}

		made.push ( stock::move ( next ) );

	}

	for ( int32_t b = 0; b < wanted.buses.count ( ); b++ ) {

		const desk_bus& one = wanted.buses [ b ];

		for ( int32_t s = 0; s < one.sends.count ( ) && s < DESK_SENDS_MOST; s++ ) {

			int32_t to = desk_find ( wanted, one.sends [ s ].to.get ( ) );

			if ( to < 0 )
				continue;

			made [ b ].sends [ s ] = made [ to ].id;
			made [ b ].levels [ s ] = one.sends [ s ].decibels;

		}

		for ( int32_t e = 0; e < one.effects.count ( ) && e < DESK_EFFECTS_MOST; e++ ) {

			const desk_effect& from = one.effects [ e ];
			int32_t key = from.key.empty ( ) ? -1 : desk_find ( wanted, from.key.get ( ) );
			rig_effect next;

			next.name = from.name;
			next.kind = from.kind;
			next.off = from.off;
			next.file = from.file;
			next.key = key >= 0 ? made [ key ].id : RIG_NONE;

			if ( rig.find_block && !from.code.empty ( ) )
				next.code = rig.find_block ( rig.owner, from.code );

			if ( next.code )
				next.version = next.code->version.load ( );

			rig_settle_values ( from, next.code, next.values );

			made [ b ].effects.push ( stock::move ( next ) );

		}

	}

	for ( int32_t r = 1; r < rig.buses.count ( ); r++ )
		shaped = shaped || desk_find ( wanted, rig.buses [ r ].name.get ( ) ) < 0;

	for ( rig_bus& each : rig.buses ) {

		int32_t stays = desk_find ( wanted, each.name.get ( ) );

		rig_unlink ( rig, each, stays >= 0 ? made [ stays ] : each, shaped || stays < 0 );

	}

	if ( shaped ) {

		for ( int32_t b = 1; b < made.count ( ); b++ ) {

			rig_bus& each = rig.buses [ rig_find ( rig, made [ b ].name.get ( ) ) ];

			if ( each.parent == made [ b ].parent )
				continue;

			into.set_bus_parent ( each.id, made [ b ].parent );
			each.parent = made [ b ].parent;

		}

		for ( int32_t r = rig.buses.count ( ) - 1; r >= 1; r-- ) {

			if ( desk_find ( wanted, rig.buses [ r ].name.get ( ) ) >= 0 )
				continue;

			bool closed = into.close_bus ( rig.buses [ r ].id );

			for ( rig_effect& one : rig.buses [ r ].effects )
				rig_retire ( rig, one.unit, closed );

			rig.buses.remove ( r );

		}

	}

	for ( int32_t b = 0; b < made.count ( ); b++ ) {

		rig_bus& each = rig.buses [ rig_find ( rig, made [ b ].name.get ( ) ) ];
		int32_t was = desk_find ( rig.applied, made [ b ].name.get ( ) );
		const desk_bus* before = was >= 0 ? &rig.applied.buses [ was ] : nullptr;

		rig_values ( rig, each, made [ b ], before, fade_frames );

		if ( rig_effects ( rig, each, made [ b ], before, fade_frames ) )
			continue;

		why = stock::writer ( ).add ( "there is no memory for the effects of the bus " ).add ( made [ b ].name ).take ( );

		return false;

	}

	stock::list < rig_bus > ordered;

	for ( int32_t b = 0; b < made.count ( ); b++ )
		ordered.push ( rig.buses [ rig_find ( rig, made [ b ].name.get ( ) ) ] );

	rig.buses = stock::move ( ordered );
	rig.applied = wanted;

	return true;

}

void sound::rig_values ( desk_rig& rig, rig_bus& now, const rig_bus& wanted, const desk_bus* before, int32_t fade_frames ) {

	mixer& into = *rig.target;
	bool fresh = !before;

	if ( ( fresh || before->decibels != wanted.decibels ) && now.decibels != wanted.decibels ) {

		into.set_bus_gain ( now.id, desk_gain ( wanted.decibels ), fade_frames );
		now.decibels = wanted.decibels;

	}

	if ( ( fresh || before->mute != wanted.mute ) && now.mute != wanted.mute ) {

		into.set_bus_mute ( now.id, wanted.mute );
		now.mute = wanted.mute;

	}

	if ( ( fresh || before->solo != wanted.solo ) && now.solo != wanted.solo ) {

		into.set_bus_solo ( now.id, wanted.solo );
		now.solo = wanted.solo;

	}

	if ( now.heard != wanted.heard ) {

		into.set_bus_most ( now.id, wanted.heard );
		now.heard = wanted.heard;

	}

	for ( int32_t s = 0; s < DESK_SENDS_MOST; s++ ) {

		if ( now.sends [ s ] == wanted.sends [ s ] && now.levels [ s ] == wanted.levels [ s ] )
			continue;

		into.set_bus_send ( now.id, s, wanted.sends [ s ], wanted.sends [ s ] == RIG_NONE ? 0.0f : desk_gain ( wanted.levels [ s ] ), fade_frames );
		now.sends [ s ] = wanted.sends [ s ];
		now.levels [ s ] = wanted.levels [ s ];

	}

}

void sound::rig_unlink ( desk_rig& rig, rig_bus& now, const rig_bus& wanted, bool all ) {

	mixer& into = *rig.target;

	for ( int32_t s = 0; s < DESK_SENDS_MOST; s++ ) {

		if ( now.sends [ s ] == RIG_NONE || ( !all && now.sends [ s ] == wanted.sends [ s ] ) )
			continue;

		into.set_bus_send ( now.id, s, -1, 0.0f, 0 );
		now.sends [ s ] = RIG_NONE;
		now.levels [ s ] = 0.0f;

	}

	for ( int32_t e = 0; e < now.effects.count ( ); e++ ) {

		rig_effect& one = now.effects [ e ];
		int32_t next = rig_find_effect ( wanted, one.name.get ( ) );

		if ( one.key == RIG_NONE || ( !all && next == e && wanted.effects [ next ].key == one.key ) )
			continue;

		into.set_bus_insert ( now.id, e, one.unit, -1 );
		one.key = RIG_NONE;

	}

}

bool sound::rig_effects ( desk_rig& rig, rig_bus& now, const rig_bus& wanted, const desk_bus* before, int32_t fade_frames ) {

	mixer& into = *rig.target;
	stock::list < rig_effect > next;
	stock::list < effect_unit* > fresh;
	stock::list < effect_unit* > dropped;
	bool placed = true;

	for ( const rig_effect& one : wanted.effects ) {

		int32_t old = rig_find_effect ( now, one.name.get ( ) );
		bool kept = old >= 0 && now.effects [ old ].kind == one.kind && now.effects [ old ].file == one.file && now.effects [ old ].code == one.code && now.effects [ old ].version == one.version;
		rig_effect made = kept ? now.effects [ old ] : one;

		if ( !kept ) {

			made.unit = rig_unit ( rig, one, fade_frames );

			if ( !made.unit ) {

				for ( effect_unit* unit : fresh )
					stock::destroy ( unit );

				return false;

			}

			fresh.push ( made.unit );

		}

		next.push ( stock::move ( made ) );

	}

	for ( const rig_effect& old : now.effects ) {

		bool kept = false;

		for ( const rig_effect& one : next )
			kept = kept || one.unit == old.unit;

		if ( !kept )
			dropped.push ( old.unit );

	}

	for ( int32_t e = 0; e < DESK_EFFECTS_MOST; e++ ) {

		effect_unit* had = e < now.effects.count ( ) ? now.effects [ e ].unit : nullptr;
		int32_t had_key = e < now.effects.count ( ) ? now.effects [ e ].key : RIG_NONE;
		effect_unit* unit = e < next.count ( ) ? next [ e ].unit : nullptr;
		int32_t key = e < next.count ( ) ? wanted.effects [ e ].key : RIG_NONE;

		if ( had != unit || had_key != key )
			placed = into.set_bus_insert ( now.id, e, unit, key ) && placed;

		if ( e < next.count ( ) )
			next [ e ].key = key;

	}

	for ( effect_unit* unit : dropped )
		rig_retire ( rig, unit, placed );

	now.effects = stock::move ( next );

	for ( int32_t e = 0; e < now.effects.count ( ); e++ ) {

		rig_effect& each = now.effects [ e ];
		const rig_effect& one = wanted.effects [ e ];
		int32_t was = before ? desk_find_effect ( *before, one.name.get ( ) ) : -1;
		const desk_effect* file = was >= 0 && before->effects [ was ].kind == one.kind ? &before->effects [ was ] : nullptr;

		float filed [ CATALOG_VALUES_MOST ] = { };

		if ( file )
			rig_settle_values ( *file, one.code, filed );

		for ( int32_t p = 0; p < CATALOG_VALUES_MOST; p++ ) {

			if ( ( file && filed [ p ] == one.values [ p ] ) || each.values [ p ] == one.values [ p ] )
				continue;

			into.set_effect ( now.id, e, p, one.values [ p ], fade_frames );
			each.values [ p ] = one.values [ p ];

		}

		if ( ( !file || file->off != one.off ) && each.off != one.off ) {

			into.set_effect ( now.id, e, UNIT_ENABLED, one.off ? 0.0f : 1.0f, fade_frames );
			each.off = one.off;

		}

	}

	return true;

}

sound::effect_unit* sound::rig_unit ( const desk_rig& rig, const rig_effect& wanted, int32_t fade_frames ) {

	effect_unit* made = stock::create < effect_unit > ( stock::memory_tag::SOUND );

	if ( !unit_make ( *made, wanted.kind, rig.target->settings.channels, rig.target->settings.sample_rate ) ) {

		stock::destroy ( made );

		return nullptr;

	}

	const clip* recorded = catalog_about ( wanted.kind ).filed && rig.find_clip && !wanted.file.empty ( ) ? rig.find_clip ( rig.owner, wanted.file ) : nullptr;

	if ( recorded )
		made->place.make ( *recorded, rig.target->settings.channels, rig.target->settings.sample_rate );

	if ( wanted.code && !block_make ( made->code, *wanted.code ) ) {

		stock::destroy ( made );

		return nullptr;

	}

	for ( int32_t p = 0; p < CATALOG_VALUES_MOST; p++ )
		unit_set ( *made, p, wanted.values [ p ], 0 );

	if ( wanted.off || fade_frames > 0 )
		unit_enable ( *made, false, 0 );

	if ( !wanted.off && fade_frames > 0 )
		unit_enable ( *made, true, fade_frames );

	return made;

}

void sound::rig_settle_values ( const desk_effect& from, const block_kind* code, float* values ) {

	if ( !catalog_about ( from.kind ).coded ) {

		for ( int32_t p = 0; p < CATALOG_VALUES_MOST; p++ )
			values [ p ] = from.values [ p ];

		return;

	}

	for ( int32_t k = 0; code && k < code->knob_count; k++ )
		values [ k ] = code->knobs [ k ].usual;

	for ( int32_t s = 0; code && s < from.slots.count ( ); s++ ) {

		int32_t knob = block_find_knob ( *code, from.slots [ s ].get ( ) );

		if ( knob >= 0 )
			values [ knob ] = block_fit ( *code, knob, from.values [ s ] );

	}

}

int32_t sound::rig_find_effect ( const rig_bus& in, const char* name ) {

	for ( int32_t e = 0; e < in.effects.count ( ); e++ )
		if ( in.effects [ e ].name == name )
			return e;

	return -1;

}

int32_t sound::rig_find ( const desk_rig& rig, const char* name ) {

	for ( int32_t r = 0; r < rig.buses.count ( ); r++ )
		if ( rig.buses [ r ].name == name )
			return r;

	return -1;

}

int32_t sound::rig_bus_id ( const desk_rig& rig, const char* name ) {

	if ( !name || !name [ 0 ] )
		return MIXER_MASTER;

	int32_t at = rig_find ( rig, name );

	return at >= 0 ? rig.buses [ at ].id : RIG_NONE;

}

bool sound::rig_gain ( desk_rig& rig, const char* name, float decibels, int32_t fade_frames ) {

	int32_t at = rig_find ( rig, name );

	if ( at < 0 || !rig.target || stock::is_nan ( decibels ) )
		return false;

	rig_bus& each = rig.buses [ at ];
	float wanted = decibels < DESK_SILENT ? DESK_SILENT : ( decibels > DESK_LOUDEST ? DESK_LOUDEST : decibels );

	each.decibels = wanted;

	return rig.target->set_bus_gain ( each.id, desk_gain ( wanted ), fade_frames );

}

bool sound::rig_mute ( desk_rig& rig, const char* name, bool mute ) {

	int32_t at = rig_find ( rig, name );

	if ( at < 0 || !rig.target )
		return false;

	rig.buses [ at ].mute = mute;

	return rig.target->set_bus_mute ( rig.buses [ at ].id, mute );

}

bool sound::rig_solo ( desk_rig& rig, const char* name, bool solo ) {

	int32_t at = rig_find ( rig, name );

	if ( at < 0 || !rig.target )
		return false;

	rig.buses [ at ].solo = solo;

	return rig.target->set_bus_solo ( rig.buses [ at ].id, solo );

}

bool sound::rig_effect_set ( desk_rig& rig, const char* bus, const char* effect, const char* setting, float value, int32_t fade_frames ) {

	int32_t at = rig_find ( rig, bus );
	int32_t place = at >= 0 && rig.target ? rig_find_effect ( rig.buses [ at ], effect ) : -1;

	if ( place < 0 || stock::is_nan ( value ) )
		return false;

	rig_effect& one = rig.buses [ at ].effects [ place ];
	int32_t which = one.code ? block_find_knob ( *one.code, setting ) : catalog_parameter ( one.kind, setting );

	if ( which < 0 )
		return false;

	one.values [ which ] = one.code ? block_fit ( *one.code, which, value ) : catalog_fit ( one.kind, which, value );

	return rig.target->set_effect ( rig.buses [ at ].id, place, which, one.values [ which ], fade_frames );

}

bool sound::rig_effect_enable ( desk_rig& rig, const char* bus, const char* effect, bool enabled, int32_t fade_frames ) {

	int32_t at = rig_find ( rig, bus );
	int32_t place = at >= 0 && rig.target ? rig_find_effect ( rig.buses [ at ], effect ) : -1;

	if ( place < 0 )
		return false;

	rig.buses [ at ].effects [ place ].off = !enabled;

	return rig.target->set_effect ( rig.buses [ at ].id, place, UNIT_ENABLED, enabled ? 1.0f : 0.0f, fade_frames );

}