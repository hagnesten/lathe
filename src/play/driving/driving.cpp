#include "play/driving/driving.h"
#include "sound/mixing/drives/drives.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

void play::driving_set ( driving_state& state, const char* name, float value ) {

	for ( driving_value& one : state.values ) {

		if ( !( one.name == name ) )
			continue;

		one.value = value;

		return;

	}

	state.values.push ( { stock::text ( name ), value } );

}

float play::driving_get ( const driving_state& state, const stock::text& name ) {

	for ( const driving_value& one : state.values )
		if ( one.name == name )
			return one.value;

	return 0.0f;

}

void play::driving_again ( driving_state& state ) {

	state.last.clear ( );

}

void play::driving_send ( driving_state& state, sound::desk_rig& rig, const sound::desk& from, int32_t drive, float at, int32_t least_frames ) {

	const sound::desk_drive& one = from.drives [ drive ];
	float value = sound::drives_value ( one, at, sound::drives_even ( from, one ) );
	int32_t frames = stock::max ( static_cast < int32_t > ( one.over * static_cast < float > ( rig.target->settings.sample_rate ) ), least_frames );

	state.last.resize ( from.drives.count ( ) );

	driving_last& last = state.last [ drive ];

	if ( last.sent && last.value == value )
		return;

	last.value = value;
	last.sent = true;

	if ( one.effect.empty ( ) )
		sound::rig_gain ( rig, one.bus.get ( ), value, frames );
	else
		sound::rig_effect_set ( rig, one.bus.get ( ), one.effect.get ( ), one.setting.get ( ), value, frames );

}