#include "workshop/resting/resting.h"
#include "workshop/journal/journal.h"
#include "animation/channels/channels.h"
#include "animation/fields/fields.h"
#include "animation/posing/posing.h"
#include "world/lines/lines.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool workshop::resting_settle ( action_context& at ) {

	if ( !at.animation || !at.doc || !at.doc->in || at.animation->settled || at.animation->kept.empty ( ) )
		return false;

	world::world& in = *at.doc->in;

	for ( const kept_value& kept : at.animation->kept ) {

		world::entity one = journal_entity ( *at.doc, kept.id );
		animation::field_bits now;

		if ( one.valid ( ) && animation::fields_keep ( in, one, kept.place, now ) && stock::bytes_equal ( now.bytes, kept.posed.bytes, FIELDS_BYTES ) )
			animation::fields_return ( in, one, kept.place, kept.own );

	}

	at.animation->settled = true;

	return true;

}

void workshop::resting_take ( action_context& at, world::entity animator, const animation::clip_data& data ) {

	at.animation->kept.clear ( );
	at.animation->settled = false;
	resting_keep ( at, animator, data );

}

void workshop::resting_keep ( action_context& at, world::entity animator, const animation::clip_data& data ) {

	world::world& in = *at.doc->in;

	for ( const animation::clip_track& track : data.tracks ) {

		const char* field = animation::clips_field ( data, track.channel );
		world::entity one = track.target == CLIPS_SELF ? animator : animation::posing_find ( in, animator, data.names [ track.target ].get ( ) );
		kept_value kept;

		if ( !field || track.keys.empty ( ) || !one.valid ( ) || !animation::fields_find ( in.types, field, kept.place ) || !animation::fields_keep ( in, one, kept.place, kept.own ) )
			continue;

		kept.id = world::scene_key ( in, one );
		at.animation->kept.push ( kept );

	}

}

void workshop::resting_posed ( action_context& at ) {

	for ( kept_value& kept : at.animation->kept ) {

		world::entity one = journal_entity ( *at.doc, kept.id );

		animation::fields_keep ( *at.doc->in, one, kept.place, kept.posed );
		animation::fields_get ( *at.doc->in, one, kept.place, kept.shown );

	}

}

bool workshop::resting_shown ( const action_context& at, uint64_t id, const animation::field_place& place, float& out ) {

	if ( !at.animation || !at.animation->settled )
		return false;

	for ( const kept_value& kept : at.animation->kept ) {

		if ( kept.id != id || kept.place.type != place.type || kept.place.offset != place.offset || kept.place.meaning != place.meaning || kept.place.key != place.key )
			continue;

		out = kept.shown;

		return true;

	}

	return false;

}

void workshop::resting_resume ( action_context& at ) {

	if ( at.animation && at.animation->settled )
		keyframes_pose ( at );

}

bool workshop::resting_played ( const action_context& at, uint64_t id, const char* field ) {

	stock::list < stock::text > names;
	float shown = 0.0f;

	if ( !at.animation || !at.animation->clip )
		return false;

	animation::fields_list ( at.doc->in->types, field, names );

	for ( const stock::text& name : names ) {

		animation::field_place place;

		if ( animation::fields_find ( at.doc->in->types, name.get ( ), place ) && resting_shown ( at, id, place, shown ) )
			return true;

	}

	return false;

}

bool workshop::resting_solid ( const world::world& in, world::entity one ) {

	const int32_t flat [ ] = { in.types.position_2d, in.types.rotation_2d, in.types.scale_2d, in.types.sprite_2d, in.types.bone_2d };
	const int32_t solid [ ] = { in.types.rotation, in.types.mesh_3d, in.types.model_3d, in.types.light_3d, in.types.camera_3d, in.types.sprite_3d, in.types.sound_3d };

	for ( int32_t type : flat )
		if ( type >= 0 && world::world_has ( in, one, type ) )
			return false;

	for ( int32_t type : solid )
		if ( type >= 0 && world::world_has ( in, one, type ) )
			return true;

	return false;

}

void workshop::resting_parts ( const world::world& in, world::entity one, const char* field, stock::list < part_value >& out ) {

	stock::list < stock::text > names;

	out.clear ( );
	animation::fields_list ( in.types, field, names );

	for ( const stock::text& name : names ) {

		animation::field_place place;
		part_value made;

		made.field = name;

		if ( animation::fields_find ( in.types, name.get ( ), place ) && animation::fields_get ( in, one, place, made.value ) )
			out.push ( made );

	}

}

void workshop::resting_changed ( const stock::list < part_value >& before, stock::list < part_value >& after ) {

	stock::list < part_value > left;

	for ( int32_t i = 0; i < after.count ( ); i++ )
		if ( i >= before.count ( ) || stock::abs ( before [ i ].value - after [ i ].value ) > 1.0e-6f )
			left.push ( after [ i ] );

	if ( !left.empty ( ) )
		after = left;

}

bool workshop::resting_channel ( const world::world& in, world::entity one, uint32_t target, const char* field, animation::clip_data& data, uint32_t& out ) {

	const char* names [ 9 ] = { "position.value.x", "position.value.y", "position_2d.value.x", "position_2d.value.y", "scale.value.x", "scale.value.y", "rotation_2d.angle", "sprite_2d.color.w", "sprite_2d.frame" };
	const uint32_t channels [ 9 ] = { CHANNELS_X, CHANNELS_Y, CHANNELS_X, CHANNELS_Y, CHANNELS_SCALE_X, CHANNELS_SCALE_Y, CHANNELS_ANGLE, CHANNELS_ALPHA, CHANNELS_FRAME };

	for ( int32_t i = 0; i < 9; i++ ) {

		if ( !stock::equal ( field, names [ i ] ) || ( resting_solid ( in, one ) && animation::clips_track_find ( data, target, channels [ i ] ) < 0 ) )
			continue;

		out = channels [ i ];

		return true;

	}

	return animation::clips_channel_find ( data, field, true, out );

}

bool workshop::resting_recording ( const action_context& at, uint64_t id ) {

	return at.animation && at.animation->recording && at.animation->clip && at.animation->clip != id && !at.playing;

}

bool workshop::resting_key ( action_context& at, uint64_t id, const stock::list < part_value >& parts, stock::text& why ) {

	world::world& in = *at.doc->in;
	world::entity clip = journal_entity ( *at.doc, at.animation->clip );
	world::entity one = journal_entity ( *at.doc, id );
	world::entity animator = clip.valid ( ) ? keyframes_animator ( in, clip ) : world::entity ( );
	animation::clip_data data;
	stock::text path;
	uint32_t target = CLIPS_SELF;

	if ( !animator.valid ( ) || !animation::clips_read ( in, clip, data, why ) )
		return false;

	if ( one != animator ) {

		if ( !animation::posing_path ( in, animator, one, path, why ) )
			return false;

		int32_t found = animation::clips_name_find ( data, path.get ( ), true );

		if ( found < 0 ) {

			why = stock::text ( "the clip holds as many names as it can" );

			return false;

		}

		target = static_cast < uint32_t > ( found );

	}

	for ( const part_value& part : parts ) {

		animation::clip_key key;
		uint32_t channel = 0;

		if ( !resting_channel ( in, one, target, part.field.get ( ), data, channel ) ) {

			why = stock::text ( "the clip holds as many names as it can" );

			return false;

		}

		key.time = animation::clips_snap ( stock::clamp ( at.animation->time, 0.0f, data.length ), data.rate );
		key.value = keyframes_near ( in.types, data, target, channel, key.time, part.value );
		key.curve = keyframes_stepped ( in.types, data, channel ) ? CLIPS_STEP : CLIPS_LINEAR;
		keyframes_key_put ( data, target, channel, key );

	}

	return keyframes_store ( at, at.animation->clip, data, "Record keys" );

}

bool workshop::resting_set ( action_context& at, uint64_t id, const char* field, const char* values, stock::text& said ) {

	world::entity one = at.doc && at.doc->in ? journal_entity ( *at.doc, id ) : world::entity ( );
	stock::text whole ( field ? field : "" );
	int32_t type = whole.find ( "." ) > 0 ? journal_type ( *at.doc, whole.part ( 0, whole.find ( "." ) ).get ( ) ) : TYPES_NONE;
	stock::list < part_value > before;
	stock::list < part_value > after;
	stock::text why;

	if ( one.valid ( ) && type != TYPES_NONE )
		resting_parts ( *at.doc->in, one, field, before );

	if ( !resting_recording ( at, id ) || before.empty ( ) ) {

		if ( !journal_set ( *at.doc, id, field, values ) )
			return false;

		if ( !at.playing && !before.empty ( ) && resting_played ( at, id, field ) )
			said = stock::text ( stock::writer ( ).add ( "set, but " ).add ( RESTING_PLAYED ).get ( ) );

		return true;

	}

	stock::text was = journal_capture ( *at.doc->in, one, type );
	int32_t ops = at.doc->pending.ops.count ( );
	bool own = !at.doc->open;

	if ( own )
		journal_begin ( *at.doc, "Record keys", at.actor.get ( ) );

	if ( !journal_set ( *at.doc, id, field, values ) ) {

		if ( own )
			journal_cancel ( *at.doc );

		return false;

	}

	resting_parts ( *at.doc->in, one, field, after );
	resting_changed ( before, after );
	world::scene_apply ( *at.doc->in, journal_home ( *at.doc, id ), was.get ( ), was.size ( ), why );

	stock::text unkeyed;
	bool keyed = resting_key ( at, id, after, unkeyed );

	if ( keyed ) {

		at.doc->pending.ops.remove ( ops );
		said = stock::text ( "keyed" );

	} else {

		at.doc->pending.ops.remove ( ops );
		journal_set ( *at.doc, id, field, values );
		said = stock::text ( stock::writer ( ).add ( "set, but no key was written: " ).add ( unkeyed ).get ( ) );

	}

	if ( own )
		journal_end ( *at.doc );

	return true;

}

bool workshop::resting_drag ( action_context& at, uint64_t id, const char* field, const char* beside, stock::text& said ) {

	world::entity one = journal_entity ( *at.doc, id );
	stock::list < part_value > before;
	stock::list < part_value > after;
	stock::list < part_value > after_beside;

	if ( !resting_recording ( at, id ) || !at.doc->open || !one.valid ( ) )
		return false;

	resting_parts ( *at.doc->in, one, field, after );

	if ( beside )
		resting_parts ( *at.doc->in, one, beside, after_beside );

	for ( int32_t i = at.doc->pending.ops.count ( ) - 1; i >= 0; i-- )
		journal_apply ( *at.doc, at.doc->pending.ops [ i ], false );

	resting_parts ( *at.doc->in, one, field, before );
	resting_changed ( before, after );

	if ( beside ) {

		resting_parts ( *at.doc->in, one, beside, before );
		resting_changed ( before, after_beside );

		for ( const part_value& part : after_beside )
			after.push ( part );

	}

	stock::list < journal_op > ops = at.doc->pending.ops;

	at.doc->pending.ops.clear ( );

	if ( resting_key ( at, id, after, said ) )
		return true;

	for ( const journal_op& op : ops )
		journal_apply ( *at.doc, op, true );

	at.doc->pending.ops = ops;

	return false;

}