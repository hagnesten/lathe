#include "sound/mixing/rig/rig.h"
#include "stock/strings/writer/writer.h"
#include "stock/math/scalar/scalar.h"

void sound::rig_forget ( desk_rig& rig ) {

	rig.target = nullptr;
	rig.buses.clear ( );
	rig.applied = desk ( );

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

	}

	for ( int32_t r = 1; r < rig.buses.count ( ); r++ )
		shaped = shaped || desk_find ( wanted, rig.buses [ r ].name.get ( ) ) < 0;

	if ( shaped ) {

		for ( rig_bus& each : rig.buses ) {

			for ( int32_t s = 0; s < DESK_SENDS_MOST; s++ ) {

				if ( each.sends [ s ] == RIG_NONE )
					continue;

				into.set_bus_send ( each.id, s, -1, 0.0f, 0 );
				each.sends [ s ] = RIG_NONE;
				each.levels [ s ] = 0.0f;

			}

		}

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

			into.close_bus ( rig.buses [ r ].id );
			rig.buses.remove ( r );

		}

	}

	for ( int32_t b = 0; b < made.count ( ); b++ ) {

		int32_t before = desk_find ( rig.applied, made [ b ].name.get ( ) );

		rig_values ( rig, rig.buses [ rig_find ( rig, made [ b ].name.get ( ) ) ], made [ b ], before >= 0 ? &rig.applied.buses [ before ] : nullptr, fade_frames );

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

	for ( int32_t s = 0; s < DESK_SENDS_MOST; s++ ) {

		if ( now.sends [ s ] == wanted.sends [ s ] && now.levels [ s ] == wanted.levels [ s ] )
			continue;

		into.set_bus_send ( now.id, s, wanted.sends [ s ], wanted.sends [ s ] == RIG_NONE ? 0.0f : desk_gain ( wanted.levels [ s ] ), fade_frames );
		now.sends [ s ] = wanted.sends [ s ];
		now.levels [ s ] = wanted.levels [ s ];

	}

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