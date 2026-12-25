#include "workshop/takes/takes.h"
#include "workshop/actions/actions.h"
#include "workshop/keyframes/keyframes.h"
#include "workshop/naming/naming.h"
#include "workshop/networking/networking.h"
#include "workshop/rigging/rigging.h"
#include "animation/channels/channels.h"
#include "animation/fields/fields.h"
#include "animation/posing/posing.h"
#include "animation/skeletal/packing/packing.h"
#include "world/cells/cells.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::takes_register ( action_registry& registry ) {

	const action_row row = {
		.name = "play_take",
		.title = "Record into a clip",
		.description = "Records fields of an entity on every frame while the game plays: a whole component, one field such as light_3d.intensity, or several with spaces between them. Everything recorded on one entity goes into one clip, and when play stops the scene gets it as an animation clip under that entity, its keys thinned, as one undoable step. Run again, or with record=false, to stop recording those fields.",
		.menu = "Play/Recordings/Record into a clip",
		.keywords = "record animation clip take capture runtime physics keyframes play mode",
		.needs = ACTION_NEEDS_PLAYING,
		.journaled = false,
		.run = takes_take,
		.arguments = {
			{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity to record, as @id", .required = true },
			{ .name = "fields", .tip = "What to record: components, fields or channels, with spaces between them", .fallback = "position rotation" },
			{ .name = "below", .kind = argument_kind::TRUTH, .tip = "Whether everything under the entity is recorded too", .fallback = "false" },
			{ .name = "record", .kind = argument_kind::TRUTH, .tip = "true records, false stops recording; left out, it switches" },
			{ .name = "name", .tip = "The clip's name", .fallback = TAKES_NAME },
			{ .name = "rate", .kind = argument_kind::WHOLE, .tip = "Frames a second, for the first fields recorded of the entity", .fallback = "30", .least = 1.0, .most = TAKES_RATE_MOST }
		}
	};

	actions_row ( registry, row );

}

int32_t workshop::takes_find ( const stock::list < play_take >& takes, uint64_t id ) {

	for ( int32_t i = 0; i < takes.count ( ); i++ )
		if ( takes [ i ].id == id )
			return i;

	return -1;

}

bool workshop::takes_going ( const stock::list < play_take >& takes, uint64_t id, const char* field ) {

	int32_t at = takes_find ( takes, id );

	if ( at < 0 )
		return false;

	for ( const take_field& one : takes [ at ].fields )
		if ( one.name == field )
			return one.going;

	return false;

}

bool workshop::takes_take ( action_context& at, const action_values& given, action_result& out ) {

	if ( !at.takes || !at.play || !at.play->in || !at.doc || !at.doc->in ) {

		out.message = stock::text ( "there is nothing to record into" );

		return false;

	}

	if ( at.network && at.network->running ) {

		out.message = stock::text ( "a networked game is not recorded into clips, because each player sees its own copy" );

		return false;

	}

	uint64_t id = actions_id ( given.get ( "id" ) );
	world::entity one = journal_entity ( *at.doc, id );
	const char* fields = given.get ( "fields" ) && given.get ( "fields" ) [ 0 ] ? given.get ( "fields" ) : "position rotation";
	const char* wanted = given.get ( "record" );
	const char* below = given.get ( "below" );
	const char* name = given.get ( "name" );

	if ( !one.valid ( ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "the scene has no entity @" ).natural ( id ).add ( " to give a clip; only its own entities are recorded" ).get ( ) );

		return false;

	}

	stock::text title = naming_title ( *at.doc->in, one );
	bool going = takes_going ( *at.takes, id, fields );
	bool record = wanted && wanted [ 0 ] ? stock::text ( wanted ) == "true" : !going;
	int32_t found = takes_find ( *at.takes, id );
	int32_t field = -1;

	for ( int32_t f = 0; found >= 0 && f < ( *at.takes ) [ found ].fields.count ( ); f++ )
		if ( ( *at.takes ) [ found ].fields [ f ].name == fields )
			field = f;

	if ( field >= 0 || !record ) {

		if ( field >= 0 )
			( *at.takes ) [ found ].fields [ field ].going = record;

		out.message = stock::text ( stock::writer ( ).add ( record ? "recording " : "no longer recording " ).add ( fields ).add ( " of " ).add ( title ).get ( ) );

		return true;

	}

	play_take made;
	double step = takes_step ( *at.play->in );

	if ( found >= 0 ) {

		made = ( *at.takes ) [ found ];

	} else {

		made.began = at.play->ticks;
		made.id = id;
		made.name = stock::text ( name && name [ 0 ] ? name : TAKES_NAME );
		made.data.loop = false;
		made.data.rate = static_cast < float > ( stock::min ( rigging_number ( given, "rate", TAKES_RATE ), step > 0.0 ? 1.0 / step : TAKES_RATE ) );

	}

	take_field added;
	stock::text why;

	added.name = stock::text ( fields );
	made.fields.push ( added );

	int32_t skipped = 0;
	int32_t before = made.channels.count ( );
	bool own = takes_add ( made, *at.doc->in, one, made.fields.count ( ) - 1, why );

	if ( below && stock::text ( below ) == "true" )
		skipped = takes_add_below ( made, *at.doc->in, one, made.fields.count ( ) - 1, 0 );

	if ( !own && made.channels.count ( ) == before ) {

		out.message = why;

		return false;

	}

	if ( found >= 0 )
		( *at.takes ) [ found ] = stock::move ( made );
	else
		at.takes->push ( stock::move ( made ) );

	takes_tick ( *at.takes, *at.play->in, at.play->ticks );

	stock::writer said;

	said.add ( "recording " ).add ( fields ).add ( " of " ).add ( title ).add ( " into a clip" );

	if ( skipped > 0 )
		said.add ( "; " ).number ( skipped ).add ( skipped == 1 ? " entity below it has none of them or no name of its own" : " entities below it have none of them or no name of their own" );

	out.message = said.take ( );

	return true;

}

bool workshop::takes_add ( play_take& into, const world::world& authored, world::entity one, int32_t field, stock::text& why ) {

	world::entity root = world::scenes_find ( authored, into.id );
	uint64_t id = world::scene_key ( authored, one );
	stock::list < uint32_t > channels;
	stock::text path;
	uint32_t target = CLIPS_SELF;
	int32_t before = into.channels.count ( );

	if ( one != root ) {

		if ( !animation::posing_path ( authored, root, one, path, why ) )
			return false;

		int32_t found = animation::clips_name_find ( into.data, path.get ( ), true );

		if ( found < 0 ) {

			why = stock::text ( "the clip holds as many names as it can" );

			return false;

		}

		target = static_cast < uint32_t > ( found );

	}

	if ( !keyframes_channels ( authored, one, target, into.fields [ field ].name.get ( ), into.data, channels ) ) {

		why = stock::text ( stock::writer ( ).add ( into.fields [ field ].name ).add ( " has no numbers to record; name components or fields, such as position or light_3d.intensity" ).get ( ) );

		return false;

	}

	for ( uint32_t channel : channels ) {

		animation::field_place place;
		take_channel made;
		const char* name = animation::clips_field ( into.data, channel );
		float value = 0.0f;
		bool there = name ? animation::fields_find ( authored.types, name, place ) && animation::fields_get ( authored, one, place, value ) : animation::channels_get ( authored, one, channel, value );
		bool twice = false;

		for ( const take_channel& other : into.channels )
			twice = twice || ( other.target == target && other.channel == channel );

		if ( !there || twice )
			continue;

		if ( into.channels.count ( ) >= CLIPS_TRACKS_MOST ) {

			why = stock::text ( "a clip holds at most 1024 tracks; record fewer fields" );

			return false;

		}

		made.id = id;
		made.field = field;
		made.target = target;
		made.channel = channel;
		into.channels.push ( made );

	}

	if ( into.channels.count ( ) > before )
		return true;

	why = stock::text ( stock::writer ( ).add ( "that entity has nothing new to record under " ).add ( into.fields [ field ].name ).get ( ) );

	return false;

}

int32_t workshop::takes_add_below ( play_take& into, const world::world& authored, world::entity one, int32_t field, int32_t depth ) {

	const world::entity* children = nullptr;
	int32_t count = world::hierarchy_children ( authored, one, children );
	int32_t skipped = 0;

	for ( int32_t c = 0; c < count && depth < POSING_DEPTH; c++ ) {

		stock::text why;

		if ( animation::clips_is ( authored, children [ c ] ) )
			continue;

		if ( !takes_add ( into, authored, children [ c ], field, why ) )
			skipped++;

		skipped += takes_add_below ( into, authored, children [ c ], field, depth + 1 );

	}

	return skipped;

}

double workshop::takes_step ( const world::world& in ) {

	lathe::tick clock;

	return world::cells_resource ( in, in.types.tick, clock ) ? static_cast < double > ( clock.step ) : 0.0;

}

void workshop::takes_tick ( stock::list < play_take >& takes, const world::world& in, int64_t ticks ) {

	double step = takes_step ( in );

	for ( play_take& one : takes ) {

		int64_t frame = static_cast < int64_t > ( stock::floor ( static_cast < double > ( ticks - one.began ) * step * static_cast < double > ( one.data.rate ) + TAKES_CLOSE ) );

		if ( frame <= one.last )
			takes_back ( one, frame );

		if ( frame > one.last && frame >= 0 && static_cast < float > ( frame ) <= CLIPS_LENGTH_MOST * one.data.rate )
			takes_sample ( one, in, frame );

	}

}

void workshop::takes_back ( play_take& into, int64_t frame ) {

	if ( frame == into.last )
		return;

	float time = static_cast < float > ( static_cast < double > ( stock::max ( frame, 0ll ) ) / static_cast < double > ( into.data.rate ) );

	for ( animation::clip_track& track : into.data.tracks )
		while ( !track.keys.empty ( ) && track.keys.back ( ).time >= time )
			track.keys.pop ( );

	into.last = stock::max ( frame, 0ll ) - 1;

}

void workshop::takes_sample ( play_take& into, const world::world& in, int64_t frame ) {

	world::entity one;
	uint64_t id = 0;
	float time = static_cast < float > ( static_cast < double > ( frame ) / static_cast < double > ( into.data.rate ) );

	for ( int32_t c = 0; c < into.channels.count ( ); c++ ) {

		const take_channel& channel = into.channels [ c ];
		animation::field_place place;
		const char* name = animation::clips_field ( into.data, channel.channel );
		float values [ 3 ] = { };
		int32_t parts = 1;

		if ( !into.fields [ channel.field ].going )
			continue;

		if ( channel.id != id ) {

			id = channel.id;
			one = world::scenes_find ( in, id );

		}

		if ( !one.valid ( ) || ( name && !animation::fields_find ( in.types, name, place ) ) || !( name ? animation::fields_get ( in, one, place, values [ 0 ] ) : animation::channels_get ( in, one, channel.channel, values [ 0 ] ) ) )
			continue;

		if ( place.meaning == FIELDS_YAW && c + 2 < into.channels.count ( ) && into.channels [ c + 2 ].id == id ) {

			animation::field_place pitch;
			animation::field_place roll;
			const char* second = animation::clips_field ( into.data, into.channels [ c + 1 ].channel );
			const char* third = animation::clips_field ( into.data, into.channels [ c + 2 ].channel );

			if ( second && third && animation::fields_find ( in.types, second, pitch ) && animation::fields_find ( in.types, third, roll ) && pitch.meaning == FIELDS_PITCH && roll.meaning == FIELDS_ROLL && pitch.type == place.type && roll.type == place.type && animation::fields_get ( in, one, pitch, values [ 1 ] ) && animation::fields_get ( in, one, roll, values [ 2 ] ) )
				parts = 3;

		}

		if ( parts == 3 ) {

			float last [ 3 ] = { };
			bool known = true;

			for ( int32_t p = 0; p < 3; p++ ) {

				int32_t track = animation::clips_track_find ( into.data, channel.target, into.channels [ c + p ].channel );

				known = known && track >= 0 && !into.data.tracks [ track ].keys.empty ( );
				last [ p ] = known ? into.data.tracks [ track ].keys.back ( ).value : 0.0f;

			}

			if ( known )
				takes_nearest ( last, values );

		} else {

			values [ 0 ] = keyframes_near ( in.types, into.data, channel.target, channel.channel, time, values [ 0 ] );

		}

		for ( int32_t p = 0; p < parts; p++ ) {

			animation::clip_key key;

			key.time = time;
			key.value = values [ p ];
			key.curve = keyframes_stepped ( in.types, into.data, into.channels [ c + p ].channel ) ? CLIPS_STEP : CLIPS_LINEAR;

			if ( stock::is_finite ( key.value ) )
				keyframes_key_put ( into.data, channel.target, into.channels [ c + p ].channel, key );

		}

		c += parts - 1;

	}

	into.last = frame;

}

void workshop::takes_nearest ( const float* last, float* turn ) {

	const float whole = stock::pi_float * 2.0f;
	float other [ 3 ] = { turn [ 0 ] + stock::pi_float, stock::pi_float - turn [ 1 ], turn [ 2 ] + stock::pi_float };
	float gap = 0.0f;
	float other_gap = 0.0f;

	for ( int32_t p = 0; p < 3; p++ ) {

		turn [ p ] += stock::round ( ( last [ p ] - turn [ p ] ) / whole ) * whole;
		other [ p ] += stock::round ( ( last [ p ] - other [ p ] ) / whole ) * whole;
		gap += stock::abs ( turn [ p ] - last [ p ] );
		other_gap += stock::abs ( other [ p ] - last [ p ] );

	}

	for ( int32_t p = 0; p < 3 && other_gap < gap; p++ )
		turn [ p ] = other [ p ];

}

int32_t workshop::takes_thin ( animation::clip_track& track, float tolerance ) {

	models::model_channel line;
	stock::list < int32_t > places;
	stock::list < animation::clip_key > kept;
	int32_t count = track.keys.count ( );
	bool stepped = count > 0 && track.keys [ 0 ].curve == CLIPS_STEP;

	line.path = MODEL_WEIGHTS;
	line.parts = 1;

	for ( const animation::clip_key& key : track.keys ) {

		line.times.push ( key.time );
		line.values.push ( key.value );

	}

	animation::packing_reduce ( line, stepped ? MODEL_STEP : MODEL_LINEAR, stepped ? 0.0f : tolerance, line.times, line.values, places );

	for ( int32_t place : places )
		kept.push ( track.keys [ place ] );

	track.keys = stock::move ( kept );

	return count - track.keys.count ( );

}

float workshop::takes_tolerance ( const world::type_registry& types, const animation::clip_data& data, const animation::clip_track& track ) {

	animation::field_place place;
	const char* name = animation::clips_field ( data, track.channel );

	if ( track.channel == CHANNELS_ANGLE || ( name && animation::fields_find ( types, name, place ) && place.meaning >= FIELDS_YAW && place.meaning <= FIELDS_ROLL ) )
		return TAKES_THIN_TURN;

	float least = track.keys.empty ( ) ? 0.0f : track.keys [ 0 ].value;
	float most = least;

	for ( const animation::clip_key& key : track.keys ) {

		least = stock::min ( least, key.value );
		most = stock::max ( most, key.value );

	}

	bool moved = name ? place.type >= 0 && ( place.type == types.position || place.type == types.scale ) : track.channel == CHANNELS_X || track.channel == CHANNELS_Y || track.channel == CHANNELS_SCALE_X || track.channel == CHANNELS_SCALE_Y;

	return stock::max ( ( most - least ) * TAKES_THIN, moved ? TAKES_THIN_PLACE : TAKES_THIN_LEAST );

}

bool workshop::takes_turning ( const play_take& of, const world::type_registry& types, const animation::clip_track& track ) {

	animation::field_place place;
	const char* name = animation::clips_field ( of.data, track.channel );

	if ( !name || !animation::fields_find ( types, name, place ) || place.meaning < FIELDS_YAW || place.meaning > FIELDS_ROLL )
		return false;

	for ( const animation::clip_track& other : of.data.tracks ) {

		animation::field_place beside;
		const char* named = animation::clips_field ( of.data, other.channel );

		if ( other.target == track.target && other.keys.count ( ) > 1 && named && animation::fields_find ( types, named, beside ) && beside.type == place.type && beside.offset == place.offset && beside.meaning >= FIELDS_YAW && beside.meaning <= FIELDS_ROLL )
			return true;

	}

	return false;

}

void workshop::takes_drop_still ( play_take& of, const world::world& authored ) {

	for ( int32_t t = of.data.tracks.count ( ) - 1; t >= 0; t-- ) {

		const animation::clip_track& track = of.data.tracks [ t ];
		const char* name = animation::clips_field ( of.data, track.channel );
		animation::field_place place;
		float value = 0.0f;

		if ( track.keys.count ( ) > 1 || takes_turning ( of, authored.types, track ) )
			continue;

		for ( const take_channel& channel : of.channels ) {

			if ( channel.target != track.target || channel.channel != track.channel )
				continue;

			world::entity one = world::scenes_find ( authored, channel.id );
			bool read = one.valid ( ) && ( name ? animation::fields_find ( authored.types, name, place ) && animation::fields_get ( authored, one, place, value ) : animation::channels_get ( authored, one, track.channel, value ) );

			if ( track.keys.empty ( ) || ( read && stock::abs ( track.keys [ 0 ].value - value ) <= takes_tolerance ( authored.types, of.data, track ) ) )
				of.data.tracks.remove ( t );

			break;

		}

	}

}

int32_t workshop::takes_apply ( document& doc, stock::list < play_take >& takes, const char* actor, uint64_t& clip ) {

	int32_t made = 0;

	clip = 0;

	if ( takes.empty ( ) || !doc.in )
		return 0;

	journal_begin ( doc, "Record into clips", actor ? actor : "" );

	for ( play_take& one : takes ) {

		if ( one.last < 1 || !journal_entity ( doc, one.id ).valid ( ) )
			continue;

		one.data.length = static_cast < float > ( static_cast < double > ( one.last ) / static_cast < double > ( one.data.rate ) );

		for ( animation::clip_track& track : one.data.tracks )
			takes_thin ( track, takes_tolerance ( doc.in->types, one.data, track ) );

		takes_drop_still ( one, *doc.in );

		uint64_t id = keyframes_clip_make ( doc, one.id, one.name.get ( ), static_cast < double > ( one.data.length ), static_cast < double > ( one.data.rate ), false );

		if ( !id )
			continue;

		world::entity into = journal_entity ( doc, id );
		stock::text before = journal_capture ( *doc.in, into, doc.in->types.clip_2d );

		if ( !animation::clips_write ( *doc.in, into, one.data ) )
			continue;

		journal_record ( doc, id, doc.in->types.clip_2d, before, "Record into clips" );
		clip = id;
		made++;

	}

	if ( made > 0 )
		journal_end ( doc );
	else
		journal_cancel ( doc );

	return made;

}