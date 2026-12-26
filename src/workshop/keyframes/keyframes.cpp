#include "workshop/keyframes/keyframes.h"
#include "workshop/directing/directing.h"
#include "workshop/resting/resting.h"
#include "workshop/rigging/rigging.h"
#include "workshop/journal/journal.h"
#include "workshop/naming/naming.h"
#include "workshop/docking/docking.h"
#include "animation/channels/channels.h"
#include "animation/fields/fields.h"
#include "animation/posing/posing.h"
#include "animation/reaching/reaching.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/lines/lines.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::keyframes_register ( action_registry& registry ) {

	const char* curves = "linear step bezier";
	const uint32_t editing = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	const argument_row clip = { .name = "id", .kind = argument_kind::ENTITY, .tip = "The clip: an entity with a clip_2d, as @id", .required = true };
	const argument_row target = { .name = "target", .kind = argument_kind::ENTITY, .tip = "The entity the keys move, as @id: a bone or sprite under the clip's animated entity, or that entity itself", .required = true };
	const argument_row any_target = { .name = "target", .kind = argument_kind::ENTITY, .tip = "Only keys moving this entity, as @id; none for every entity", .fallback = "none" };
	const argument_row any_channel = { .name = "channel", .tip = "Only keys of this channel, such as angle or light_3d.intensity; every channel when left out" };
	const argument_row time = { .name = "time", .kind = argument_kind::NUMBER, .tip = "Seconds into the clip", .required = true, .least = 0.0 };
	const argument_row times = { .name = "times", .tip = "The times of the keys in seconds, separated by spaces", .required = true };
	const action_row rows [ ] = {
		{
			.name = "animation_clip_create",
			.title = "Create clip",
			.description = "Makes an animation clip under an entity, giving the entity an animator_2d that plays it when it has none. It is one step.",
			.menu = "Entity/Animation/Animation clip",
			.keywords = "animation clip new create keyframes timeline",
			.needs = editing,
			.run = keyframes_clip_create,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity to animate, as @id; it gets an animator_2d if it has none", .required = true },
				{ .name = "name", .tip = "The clip's name", .fallback = KEYFRAMES_NAME },
				{ .name = "length", .kind = argument_kind::NUMBER, .tip = "How long the clip is, in seconds", .fallback = "1", .least = 0.001, .most = 3600.0 },
				{ .name = "rate", .kind = argument_kind::WHOLE, .tip = "Frames a second the keys snap to", .fallback = "30", .least = 1.0, .most = 240.0 },
				{ .name = "loop", .kind = argument_kind::TRUTH, .tip = "Whether it starts over at its end", .fallback = "true" }
			}
		},
		{
			.name = "animation_edit",
			.title = "Edit clip",
			.description = "Shows a clip in the Animation view, its playhead at the start.",
			.keywords = "animation clip open edit dopesheet",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = keyframes_edit,
			.arguments = { clip }
		},
		{
			.name = "animation_time",
			.title = "Move playhead",
			.description = "Moves the Animation view's playhead, snapped to the clip's frames, and poses the scene there.",
			.keywords = "animation playhead scrub time frame seek",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = keyframes_time,
			.arguments = { time }
		},
		{
			.name = "animation_play",
			.title = "Play clip",
			.description = "Plays the clip shown in the Animation view in the scene, without playing the game, or pauses it.",
			.menu = "Play/Recordings/Play clip",
			.keywords = "animation preview play pause clip",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = keyframes_play,
			.arguments = { { .name = "playing", .kind = argument_kind::TRUTH, .tip = "true plays the clip in the Animation view, false pauses it; left out it switches" } }
		},
		{
			.name = "animation_record",
			.title = "Record keys",
			.description = "While recording, moving, turning or sizing an entity in the scene view, or changing its fields, writes keys for it at the playhead.",
			.menu = "Edit/Keys/Record keys",
			.keywords = "animation record keys auto key",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = keyframes_record,
			.arguments = { { .name = "recording", .kind = argument_kind::TRUTH, .tip = "true records, false stops; left out it switches" } }
		},
		{
			.name = "animation_zoom",
			.title = "Zoom the keys",
			.description = "Shows a stretch of the clip across the Animation view, or all of it when no times are given. It is not a step.",
			.keywords = "animation keys dopesheet zoom time closer range",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = keyframes_zoom,
			.arguments = {
				{ .name = "from", .kind = argument_kind::NUMBER, .tip = "The time at the left, in seconds", .least = 0.0 },
				{ .name = "to", .kind = argument_kind::NUMBER, .tip = "The time at the right, in seconds; the clip's end when left out", .least = 0.0 }
			}
		},
		{
			.name = "animation_curves",
			.title = "Show curves",
			.description = "Shows or hides the curve view under the Animation view's keys, showing one entity's channel when given.",
			.keywords = "animation curves graph editor tangents values",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = keyframes_curves,
			.arguments = {
				{ .name = "shown", .kind = argument_kind::TRUTH, .tip = "true shows the curve view, false hides it; left out it switches" },
				{ .name = "target", .kind = argument_kind::ENTITY, .tip = "The entity whose channel the curve view shows, as @id", .fallback = "none" },
				{ .name = "channel", .tip = "The channel the curve view shows, such as angle or light_3d.intensity" }
			}
		},
		{
			.name = "animation_key",
			.title = "Key",
			.description = "Writes keys for an entity's channels as they are now, at a time in a clip. It is one step.",
			.menu = "Edit/Keys/Key",
			.shortcut = "K",
			.keywords = "animation key keyframe set record pose",
			.needs = editing,
			.run = keyframes_key,
			.arguments = {
				{ .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity to key, as @id: a bone or sprite under the clip's animated entity, or that entity itself", .required = true },
				{ .name = "clip", .kind = argument_kind::ENTITY, .tip = "The clip, as @id; the one the Animation view shows when none", .fallback = "none" },
				{ .name = "channels", .tip = "all, place, turn or size, or names separated by spaces: a channel such as alpha, a number of a component such as light_3d.intensity, or a field with all its parts such as mesh_3d.color", .fallback = "all" },
				{ .name = "time", .kind = argument_kind::NUMBER, .tip = "Seconds into the clip; the Animation view's playhead when left out" }
			}
		},
		{
			.name = "animation_key_set",
			.title = "Set key",
			.description = "Writes one key with a value at a time in a clip. It is one step.",
			.keywords = "animation key keyframe value set",
			.needs = editing,
			.run = keyframes_key_set,
			.arguments = {
				clip,
				target,
				{ .name = "channel", .tip = "What the key sets: x, y, angle, scale_x, scale_y, picture, alpha, frame or event, or a number of a component, such as light_3d.intensity or position.value.z", .required = true },
				time,
				{ .name = "value", .tip = "The value: a number, or for picture the picture's path and for event its name", .required = true },
				{ .name = "curve", .kind = argument_kind::CHOICE, .tip = "How the value goes on to the next key: linear, step or bezier; a key already there keeps its own when left out, a new one is linear", .choices = curves }
			}
		},
		{
			.name = "animation_key_delete",
			.title = "Delete keys",
			.description = "Deletes the keys at some times in a clip, of one entity or channel when given. It is one step.",
			.keywords = "animation key keyframe delete remove",
			.needs = editing,
			.run = keyframes_key_delete,
			.arguments = { clip, times, any_target, any_channel }
		},
		{
			.name = "animation_keys_move",
			.title = "Move keys",
			.description = "Moves the keys at some times in a clip later or earlier, snapped to its frames. It is one step.",
			.keywords = "animation key keyframe move shift retime",
			.needs = editing,
			.run = keyframes_keys_move,
			.arguments = {
				clip,
				times,
				{ .name = "by", .kind = argument_kind::NUMBER, .tip = "Seconds to move them, later when above zero", .required = true },
				any_target,
				any_channel
			}
		},
		{
			.name = "animation_keys_copy",
			.title = "Copy keys",
			.description = "Copies the keys at some times to another time, or into another clip, taking the place of keys already there. The first lands at the time given and the others as far behind it as they were. It is one step.",
			.keywords = "animation key keyframe copy paste duplicate repeat",
			.needs = editing,
			.run = keyframes_keys_copy,
			.arguments = {
				clip,
				times,
				{ .name = "to", .kind = argument_kind::NUMBER, .tip = "Where the first of them goes, in seconds", .required = true, .least = 0.0 },
				any_target,
				any_channel,
				{ .name = "into", .kind = argument_kind::ENTITY, .tip = "The clip they go into, as @id; the same one when left out", .fallback = "none" }
			}
		},
		{
			.name = "animation_curve",
			.title = "Set curve",
			.description = "Sets how the value goes from keys to the next ones: in a straight line, holding until the next key, or along a bezier curve. It is one step.",
			.keywords = "animation curve ease bezier linear step tangent interpolation",
			.needs = editing,
			.run = keyframes_curve_set,
			.arguments = {
				clip,
				times,
				any_target,
				any_channel,
				{ .name = "curve", .kind = argument_kind::CHOICE, .tip = "How the value goes on to the next key: linear, step or bezier", .required = true, .choices = curves },
				{ .name = "handles", .tip = "For bezier, the two handles as four numbers, x1 y1 x2 y2, each x from 0 to 1 of the way to the next key and each y of the change", .fallback = "0.333 0 0.667 1" }
			}
		},
		{
			.name = "animation_event",
			.title = "Add event",
			.description = "Puts an event on a frame of a clip: game code reading animation_event_2d hears it when the clip plays past it. It is one step.",
			.keywords = "animation event frame notify footstep callback",
			.needs = editing,
			.run = keyframes_event,
			.arguments = {
				clip,
				time,
				{ .name = "name", .tip = "The event's name, sent to game code as its key", .required = true }
			}
		}
	};

	actions_rows ( registry, rows );

}

world::entity workshop::keyframes_animator ( const world::world& in, world::entity clip ) {

	world::entity at = world::hierarchy_parent ( in, clip );

	for ( int32_t steps = 0; at.valid ( ) && steps < POSING_DEPTH; steps++ ) {

		if ( in.types.animator_2d >= 0 && world::world_has ( in, at, in.types.animator_2d ) )
			return at;

		at = world::hierarchy_parent ( in, at );

	}

	return world::entity ( );

}

world::entity workshop::keyframes_clip ( action_context& at, const action_values& given, uint64_t& id, world::entity& animator, animation::clip_data& data, action_result& out ) {

	world::entity one = rigging_entity ( at, given, "id", id, out );
	world::world& in = *at.doc->in;
	stock::text why;

	if ( !one.valid ( ) )
		return world::entity ( );

	if ( !animation::clips_is ( in, one ) ) {

		out.message = stock::text ( "the entity has no clip_2d" );

		return world::entity ( );

	}

	if ( !animation::clips_read ( in, one, data, why ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "the clip cannot be read: " ).add ( why ).get ( ) );

		return world::entity ( );

	}

	animator = keyframes_animator ( in, one );

	if ( !animator.valid ( ) ) {

		out.message = stock::text ( "the clip is not under an entity with an animator_2d" );

		return world::entity ( );

	}

	return one;

}

bool workshop::keyframes_store ( action_context& at, uint64_t id, const animation::clip_data& data, const char* title ) {

	world::world& in = *at.doc->in;
	world::entity one = journal_entity ( *at.doc, id );
	stock::text before = journal_capture ( in, one, in.types.clip_2d );

	if ( !animation::clips_write ( in, one, data ) )
		return false;

	journal_record ( *at.doc, id, in.types.clip_2d, before, title );
	keyframes_pose ( at );

	return true;

}

bool workshop::keyframes_channel ( action_context& at, animation::clip_data& data, const char* name, bool add, uint32_t& channel, action_result& out ) {

	animation::field_place place;

	if ( animation::channels_find ( name, channel ) )
		return true;

	if ( !animation::fields_find ( at.doc->in->types, name, place ) ) {

		out.message = stock::text ( stock::writer ( ).add ( name ? name : "" ).add ( " is no channel; it is x, y, angle, scale_x, scale_y, picture, alpha, frame or event, or a number of a component, such as light_3d.intensity" ).get ( ) );

		return false;

	}

	if ( animation::clips_channel_find ( data, name, add, channel ) )
		return true;

	out.message = stock::text ( add ? "the clip holds as many names as it can" : "the clip has no keys for that channel" );

	return false;

}

float workshop::keyframes_near ( const world::type_registry& types, const animation::clip_data& data, uint32_t target, uint32_t channel, float time, float value ) {

	animation::field_place place;
	const char* field = animation::clips_field ( data, channel );
	int32_t track = animation::clips_track_find ( data, target, channel );

	if ( !field || track < 0 || data.tracks [ track ].keys.empty ( ) || !animation::fields_find ( types, field, place ) )
		return value;

	if ( place.meaning != FIELDS_YAW && place.meaning != FIELDS_PITCH && place.meaning != FIELDS_ROLL )
		return value;

	float whole = stock::pi_float * 2.0f;

	return value + stock::round ( ( animation::clips_sample ( data.tracks [ track ], time ) - value ) / whole ) * whole;

}

void workshop::keyframes_key_put ( animation::clip_data& data, uint32_t target, uint32_t channel, const animation::clip_key& key ) {

	int32_t track = animation::clips_track_find ( data, target, channel );

	if ( track < 0 ) {

		animation::clip_track made;

		made.target = target;
		made.channel = channel;
		data.tracks.push ( made );
		track = data.tracks.count ( ) - 1;

	}

	animation::clips_key_set ( data.tracks [ track ], key );

}

bool workshop::keyframes_channels ( const world::world& in, world::entity one, uint32_t target, const char* names, animation::clip_data& data, stock::list < uint32_t >& out ) {

	const world::type_registry& types = in.types;
	stock::text all ( names && names [ 0 ] ? names : "all" );
	animation::field_place whole;
	uint32_t only = 0;
	bool solid = resting_solid ( in, one );

	if ( animation::fields_find ( types, all.get ( ), whole ) ) {

		out.clear ( );

		if ( !resting_channel ( in, one, target, all.get ( ), data, only ) )
			return false;

		out.push ( only );

		return true;

	}

	if ( solid && all == "all" )
		all = stock::text ( "position rotation scale" );
	else if ( solid && all == "place" )
		all = stock::text ( "position" );
	else if ( solid && all == "turn" )
		all = stock::text ( "rotation" );
	else if ( solid && all == "size" )
		all = stock::text ( "scale" );

	int32_t start = 0;

	out.clear ( );

	for ( int32_t i = 0; i <= all.size ( ); i++ ) {

		if ( i < all.size ( ) && all [ i ] != ' ' && all [ i ] != ',' )
			continue;

		stock::text word = all.part ( start, i - start );
		uint32_t channel = 0;

		start = i + 1;

		if ( word.empty ( ) )
			continue;

		if ( word == "all" || word == "place" ) {

			out.push ( CHANNELS_X );
			out.push ( CHANNELS_Y );

		}

		if ( word == "all" || word == "turn" )
			out.push ( CHANNELS_ANGLE );

		if ( word == "all" || word == "size" ) {

			out.push ( CHANNELS_SCALE_X );
			out.push ( CHANNELS_SCALE_Y );

		}

		if ( word == "all" || word == "place" || word == "turn" || word == "size" )
			continue;

		if ( animation::channels_find ( word.get ( ), channel ) ) {

			if ( channel == CHANNELS_EVENT )
				return false;

			out.push ( channel );

			continue;

		}

		animation::field_place place;
		stock::list < stock::text > parts;

		if ( animation::fields_find ( types, word.get ( ), place ) )
			parts.push ( word );
		else
			animation::fields_list ( types, word.get ( ), parts );

		if ( parts.empty ( ) )
			return false;

		for ( const stock::text& part : parts ) {

			if ( !resting_channel ( in, one, target, part.get ( ), data, channel ) )
				return false;

			out.push ( channel );

		}

	}

	return !out.empty ( );

}

bool workshop::keyframes_stepped ( const world::type_registry& types, const animation::clip_data& data, uint32_t channel ) {

	animation::field_place place;
	const char* field = animation::clips_field ( data, channel );

	if ( !field )
		return animation::channels_stepped ( channel );

	return animation::fields_find ( types, field, place ) && animation::fields_whole ( place );

}

bool workshop::keyframes_curve ( const char* name, uint32_t& out ) {

	for ( uint32_t c = 0; c < CLIPS_CURVES; c++ ) {

		if ( !stock::equal ( name ? name : "", keyframes_curve_name ( c ) ) )
			continue;

		out = c;

		return true;

	}

	return false;

}

const char* workshop::keyframes_curve_name ( uint32_t curve ) {

	const char* names [ CLIPS_CURVES ] = { "linear", "step", "bezier" };

	return curve < CLIPS_CURVES ? names [ curve ] : "";

}

bool workshop::keyframes_target ( action_context& at, const action_values& given, world::entity animator, animation::clip_data& data, uint32_t& target, action_result& out ) {

	uint64_t id = 0;
	world::entity one = rigging_entity ( at, given, "target", id, out );
	stock::text path;
	stock::text why;

	if ( !one.valid ( ) )
		return false;

	if ( one == animator ) {

		target = CLIPS_SELF;

		return true;

	}

	if ( !animation::posing_path ( *at.doc->in, animator, one, path, why ) ) {

		out.message = stock::text ( stock::writer ( ).add ( "a key cannot find " ).add ( naming_title ( *at.doc->in, one ) ).add ( ": " ).add ( why ).get ( ) );

		return false;

	}

	int32_t found = animation::clips_name_find ( data, path.get ( ), true );

	if ( found < 0 ) {

		out.message = stock::text ( "the clip holds as many names as it can" );

		return false;

	}

	target = static_cast < uint32_t > ( found );

	return true;

}

void workshop::keyframes_pose ( action_context& at ) {

	if ( at.directing && at.directing->posing ) {

		directing_pose ( at );

		return;

	}

	if ( !at.animation || !at.doc || !at.doc->in || at.playing || !at.animation->clip )
		return;

	world::world& in = *at.doc->in;
	world::entity clip = journal_entity ( *at.doc, at.animation->clip );
	world::entity animator = clip.valid ( ) ? keyframes_animator ( in, clip ) : world::entity ( );
	animation::clip_data data;
	stock::text why;

	if ( !animator.valid ( ) || !animation::clips_read ( in, clip, data, why ) )
		return;

	resting_settle ( at );
	resting_take ( at, animator, data );
	animation::posing_apply ( in, animator, data, animation::clips_wrap ( at.animation->time, data.length, false ), nullptr, 0.0f, 0.0f );
	animation::reaching_solve_all ( in );
	resting_posed ( at );
	at.animation->posed = true;

}

void workshop::keyframes_lead ( action_context& at ) {

	if ( !at.directing )
		return;

	at.directing->posing = false;
	at.directing->playing = false;

}

bool workshop::keyframes_capture ( action_context& at, uint64_t id, const uint32_t* channels, int32_t count, stock::text& why ) {

	if ( !at.animation || !at.animation->recording || !at.doc || !at.doc->in )
		return false;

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

	float time = animation::clips_snap ( stock::clamp ( at.animation->time, 0.0f, data.length ), data.rate );

	for ( int32_t c = 0; c < count; c++ ) {

		animation::clip_key key;
		int32_t track = animation::clips_track_find ( data, target, channels [ c ] );

		if ( !animation::channels_get ( in, one, channels [ c ], key.value ) )
			continue;

		if ( track < 0 ) {

			animation::clip_track made;

			made.target = target;
			made.channel = channels [ c ];
			data.tracks.push ( made );
			track = data.tracks.count ( ) - 1;

		}

		key.time = time;
		animation::clips_key_set ( data.tracks [ track ], key );

	}

	return keyframes_store ( at, at.animation->clip, data, "Record keys" );

}

bool workshop::keyframes_times ( const char* list, stock::list < float >& out ) {

	stock::text all ( list ? list : "" );
	int32_t start = 0;

	out.clear ( );

	for ( int32_t i = 0; i <= all.size ( ); i++ ) {

		if ( i < all.size ( ) && all [ i ] != ' ' && all [ i ] != ',' )
			continue;

		float value = 0.0f;
		int32_t size = i - start;

		if ( size > 0 && !stock::scan_real ( all.get ( ) + start, size, value ).fine )
			return false;

		if ( size > 0 )
			out.push ( value );

		start = i + 1;

	}

	return !out.empty ( );

}

bool workshop::keyframes_matches ( const animation::clip_data& data, const animation::clip_track& track, int32_t target, int32_t channel ) {

	if ( channel >= 0 && track.channel != static_cast < uint32_t > ( channel ) )
		return false;

	if ( target == -1 )
		return true;

	return target == -2 ? track.target == CLIPS_SELF : track.target == static_cast < uint32_t > ( target );

}

bool workshop::keyframes_only ( action_context& at, const action_values& given, world::entity animator, animation::clip_data& data, int32_t& target, int32_t& channel, action_result& out ) {

	const char* named = given.get ( "channel" );
	uint32_t found = 0;
	uint32_t index = CLIPS_SELF;

	if ( named && named [ 0 ] ) {

		if ( !keyframes_channel ( at, data, named, false, found, out ) )
			return false;

		channel = static_cast < int32_t > ( found );

	}

	if ( !actions_id ( given.get ( "target" ) ) )
		return true;

	if ( !keyframes_target ( at, given, animator, data, index, out ) )
		return false;

	target = index == CLIPS_SELF ? -2 : static_cast < int32_t > ( index );

	return true;

}

bool workshop::keyframes_put ( const animation::clip_data& from, const animation::clip_track& track, const animation::clip_key& key, animation::clip_data& into ) {

	animation::clip_key put = key;
	int32_t target = track.target == CLIPS_SELF ? 0 : animation::clips_name_find ( into, from.names [ track.target ].get ( ), true );
	bool named = track.channel == CHANNELS_PICTURE || track.channel == CHANNELS_EVENT;
	int32_t value = named && key.value >= 0.0f && key.value < static_cast < float > ( from.names.count ( ) ) ? animation::clips_name_find ( into, from.names [ static_cast < int32_t > ( key.value ) ].get ( ), true ) : 0;

	uint32_t channel = track.channel;
	const char* field = animation::clips_field ( from, track.channel );

	if ( target < 0 || value < 0 || ( field && !animation::clips_channel_find ( into, field, true, channel ) ) )
		return false;

	uint32_t moves = track.target == CLIPS_SELF ? CLIPS_SELF : static_cast < uint32_t > ( target );
	int32_t at = animation::clips_track_find ( into, moves, channel );

	if ( at < 0 ) {

		animation::clip_track made;

		made.target = moves;
		made.channel = channel;
		at = into.tracks.count ( );
		into.tracks.push ( made );

	}

	if ( named )
		put.value = static_cast < float > ( value );

	animation::clips_key_set ( into.tracks [ at ], put );

	return true;

}

uint64_t workshop::keyframes_clip_make ( document& doc, uint64_t root, const char* name, double length, double rate, bool loop ) {

	world::entity above = journal_entity ( doc, root );
	const world::entity* children = nullptr;
	int32_t order = world::hierarchy_children ( *doc.in, above, children );
	bool fresh = !world::world_has ( *doc.in, above, doc.in->types.animator_2d );
	uint64_t clip = journal_create ( doc );
	stock::writer seconds;
	stock::writer frames;

	seconds.real ( length );
	frames.real ( rate );

	bool fine = journal_set ( doc, clip, "name.value", actions_quoted ( stock::text ( name && name [ 0 ] ? name : KEYFRAMES_NAME ) ).get ( ) ) && journal_move ( doc, clip, root, order ) && journal_set ( doc, clip, "clip_2d.length", seconds.get ( ) ) && journal_set ( doc, clip, "clip_2d.rate", frames.get ( ) ) && journal_set ( doc, clip, "clip_2d.loop", loop ? "true" : "false" );

	if ( fine && fresh )
		fine = journal_add ( doc, root, "animator_2d" );

	return fine ? clip : 0;

}

bool workshop::keyframes_clip_create ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity root = rigging_entity ( at, given, "id", id, out );
	const char* name = given.get ( "name" );
	const char* loop = given.get ( "loop" );

	if ( !root.valid ( ) )
		return false;

	world::world& in = *at.doc->in;
	uint64_t clip = keyframes_clip_make ( *at.doc, id, name, rigging_number ( given, "length", 1.0 ), rigging_number ( given, "rate", 30.0 ), !loop || !stock::equal ( loop, "false" ) );
	bool fine = clip != 0;
	stock::writer link;

	link.letter ( '@' ).natural ( clip );

	animation::animator_state state;

	animation::posing_read ( in, journal_entity ( *at.doc, id ), state );

	if ( fine && !state.clip.valid ( ) )
		fine = journal_set ( *at.doc, id, "animator_2d.clip", link.get ( ) );

	if ( !fine ) {

		out.message = at.doc->problem;

		return false;

	}

	if ( at.animation ) {

		at.animation->clip = clip;
		at.animation->time = 0.0f;
		at.animation->picked.clear ( );
		at.animation->curve_track = -1;

	}

	out.value = stock::text ( link.get ( ) );
	out.message = stock::text ( stock::writer ( ).add ( "made clip " ).add ( name && name [ 0 ] ? name : KEYFRAMES_NAME ).add ( " for " ).add ( naming_title ( in, journal_entity ( *at.doc, id ) ) ).get ( ) );

	return true;

}

void workshop::keyframes_open ( action_context& at, uint64_t clip ) {

	if ( !at.animation )
		return;

	keyframes_lead ( at );

	at.animation->clip = clip;
	at.animation->near = sheet_zoom ( );
	at.animation->time = 0.0f;
	at.animation->playing = false;
	at.animation->picked.clear ( );
	at.animation->curve_track = -1;

	if ( at.layout )
		dock_show ( *at.layout, static_cast < int32_t > ( dock_view::ANIMATION ) );

	keyframes_pose ( at );

}

bool workshop::keyframes_edit ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity animator;
	animation::clip_data data;

	if ( !at.animation ) {

		out.message = stock::text ( "there is no Animation view here" );

		return false;

	}

	if ( !keyframes_clip ( at, given, id, animator, data, out ).valid ( ) )
		return false;

	keyframes_open ( at, id );
	out.message = stock::text ( stock::writer ( ).add ( "editing " ).add ( naming_title ( *at.doc->in, journal_entity ( *at.doc, id ) ) ).get ( ) );

	return true;

}

bool workshop::keyframes_time ( action_context& at, const action_values& given, action_result& out ) {

	animation::clip_data data;
	world::entity clip = at.animation && at.doc && at.doc->in ? journal_entity ( *at.doc, at.animation->clip ) : world::entity ( );
	stock::text why;

	if ( !clip.valid ( ) || !animation::clips_read ( *at.doc->in, clip, data, why ) ) {

		out.message = stock::text ( "the Animation view shows no clip" );

		return false;

	}

	float time = animation::clips_snap ( stock::clamp ( static_cast < float > ( rigging_number ( given, "time", 0.0 ) ), 0.0f, data.length ), data.rate );

	at.animation->time = time;
	keyframes_lead ( at );
	keyframes_pose ( at );
	out.message = stock::text ( stock::writer ( ).add ( "at " ).fixed ( time, 2 ).add ( " s, frame " ).number ( static_cast < int64_t > ( stock::round ( time * data.rate ) ) ).get ( ) );

	return true;

}

bool workshop::keyframes_zoom ( action_context& at, const action_values& given, action_result& out ) {

	float from = static_cast < float > ( rigging_number ( given, "from", 0.0 ) );
	float to = static_cast < float > ( rigging_number ( given, "to", CLIPS_LENGTH_MOST ) );

	if ( !at.animation || !at.doc || !at.doc->in )
		return false;

	if ( to <= from ) {

		out.message = stock::text ( "to has to be later than from" );

		return false;

	}

	sheet_zoom& near = journal_entity ( *at.doc, at.animation->clip ).valid ( ) ? at.animation->near : at.animation->joints.near;

	near.asked_from = from;
	near.asked_to = to;
	out.message = stock::text ( stock::writer ( ).add ( "showing from " ).fixed ( from, 2 ).add ( " s" ).get ( ) );

	return true;

}

bool workshop::keyframes_play ( action_context& at, const action_values& given, action_result& out ) {

	const char* wanted = given.get ( "playing" );

	if ( !at.animation || !at.animation->clip ) {

		out.message = stock::text ( "the Animation view shows no clip" );

		return false;

	}

	at.animation->playing = wanted && wanted [ 0 ] ? stock::equal ( wanted, "true" ) : !at.animation->playing;

	keyframes_lead ( at );

	if ( at.animation->playing )
		at.animation->recording = false;

	out.message = stock::text ( at.animation->playing ? "playing the clip" : "paused the clip" );

	return true;

}

bool workshop::keyframes_record ( action_context& at, const action_values& given, action_result& out ) {

	const char* wanted = given.get ( "recording" );

	if ( !at.animation || !at.animation->clip ) {

		out.message = stock::text ( "the Animation view shows no clip" );

		return false;

	}

	at.animation->recording = wanted && wanted [ 0 ] ? stock::equal ( wanted, "true" ) : !at.animation->recording;

	if ( at.animation->recording )
		at.animation->playing = false;

	out.message = stock::text ( at.animation->recording ? "recording keys" : "stopped recording" );

	return true;

}

bool workshop::keyframes_curves ( action_context& at, const action_values& given, action_result& out ) {

	const char* wanted = given.get ( "shown" );
	const char* named = given.get ( "channel" );

	if ( !at.animation || ( !at.animation->clip && !at.animation->figure.id ) || !at.doc || !at.doc->in ) {

		out.message = stock::text ( "the Animation view shows no clip" );

		return false;

	}

	at.animation->curves = wanted && wanted [ 0 ] ? stock::equal ( wanted, "true" ) : !at.animation->curves;

	if ( actions_id ( given.get ( "target" ) ) && named && named [ 0 ] ) {

		uint64_t id = 0;
		world::entity animator;
		animation::clip_data data;
		action_values named_clip;
		uint32_t target = CLIPS_SELF;
		uint32_t channel = 0;

		named_clip.names.push ( stock::text ( "id" ) );
		named_clip.values.push ( stock::text ( stock::writer ( ).letter ( '@' ).natural ( at.animation->clip ).get ( ) ) );

		if ( !keyframes_clip ( at, named_clip, id, animator, data, out ).valid ( ) || !keyframes_target ( at, given, animator, data, target, out ) )
			return false;

		if ( !keyframes_channel ( at, data, named, false, channel, out ) )
			return false;

		int32_t track = animation::clips_track_find ( data, target, channel );

		if ( track < 0 ) {

			out.message = stock::text ( "the clip has no keys for that channel" );

			return false;

		}

		at.animation->curve_track = track;

	}

	out.message = stock::text ( at.animation->curves ? "showing the curves" : "hid the curves" );

	return true;

}

bool workshop::keyframes_key ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity animator;
	animation::clip_data data;
	stock::list < uint32_t > channels;
	uint32_t target = CLIPS_SELF;
	const char* when = given.get ( "time" );
	uint64_t clip = actions_id ( given.get ( "clip" ) );
	action_values named_clip;
	action_values named_target;

	if ( !clip && at.animation )
		clip = at.animation->clip;

	if ( !clip ) {

		out.message = stock::text ( "name a clip, or show one in the Animation view" );

		return false;

	}

	named_clip.names.push ( stock::text ( "id" ) );
	named_clip.values.push ( stock::text ( stock::writer ( ).letter ( '@' ).natural ( clip ).get ( ) ) );
	named_target.names.push ( stock::text ( "target" ) );
	named_target.values.push ( stock::text ( given.get ( "id" ) ) );

	if ( !keyframes_clip ( at, named_clip, id, animator, data, out ).valid ( ) || !keyframes_target ( at, named_target, animator, data, target, out ) )
		return false;

	uint64_t keyed_id = actions_id ( given.get ( "id" ) );
	world::world& in = *at.doc->in;
	world::entity one = journal_entity ( *at.doc, keyed_id );

	if ( !keyframes_channels ( in, one, target, given.get ( "channels" ), data, channels ) ) {

		out.message = stock::text ( "channels are all, place, turn, size, or x, y, angle, scale_x, scale_y, picture, alpha and frame, or numbers of components, such as light_3d.intensity" );

		return false;

	}

	float time = when && when [ 0 ] ? static_cast < float > ( rigging_number ( given, "time", 0.0 ) ) : at.animation ? at.animation->time : 0.0f;
	int32_t keyed = 0;

	time = animation::clips_snap ( stock::clamp ( time, 0.0f, data.length ), data.rate );

	for ( uint32_t channel : channels ) {

		animation::clip_key key;
		float value = 0.0f;

		if ( channel == CHANNELS_PICTURE ) {

			const char* picture = animation::channels_picture ( in, one );

			if ( !picture )
				continue;

			value = static_cast < float > ( animation::clips_name_find ( data, picture, true ) );

		} else if ( !animation::posing_get ( in, one, data, channel, value ) ) {

			continue;

		}

		animation::field_place place;
		const char* field = animation::clips_field ( data, channel );

		if ( field && animation::fields_find ( in.types, field, place ) )
			resting_shown ( at, keyed_id, place, value );

		key.time = time;
		key.value = keyframes_near ( in.types, data, target, channel, time, value );
		key.curve = keyframes_stepped ( in.types, data, channel ) ? CLIPS_STEP : CLIPS_LINEAR;
		keyframes_key_put ( data, target, channel, key );
		keyed++;

	}

	if ( keyed == 0 ) {

		out.message = stock::text ( "the entity has none of those channels" );

		return false;

	}

	if ( !keyframes_store ( at, id, data, "Key" ) ) {

		out.message = stock::text ( "the keys could not be stored" );

		return false;

	}

	out.message = stock::text ( stock::writer ( ).add ( "keyed " ).number ( keyed ).add ( keyed == 1 ? " channel of " : " channels of " ).add ( naming_title ( in, one ) ).add ( " at " ).fixed ( time, 2 ).add ( " s" ).get ( ) );

	return true;

}

bool workshop::keyframes_key_set ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity animator;
	animation::clip_data data;
	uint32_t target = CLIPS_SELF;
	uint32_t channel = 0;
	uint32_t curve = CLIPS_LINEAR;
	const char* value = given.get ( "value" );
	animation::clip_key key;

	if ( !keyframes_clip ( at, given, id, animator, data, out ).valid ( ) || !keyframes_target ( at, given, animator, data, target, out ) )
		return false;

	if ( !keyframes_channel ( at, data, given.get ( "channel" ), true, channel, out ) )
		return false;

	bool curved = keyframes_curve ( given.get ( "curve" ), curve );

	if ( channel == CHANNELS_PICTURE || channel == CHANNELS_EVENT ) {

		key.value = static_cast < float > ( animation::clips_name_find ( data, value, true ) );

	} else if ( !value || !stock::scan_real ( value, stock::length ( value ), key.value ).fine || !stock::is_finite ( key.value ) ) {

		out.message = stock::text ( "the value must be a number" );

		return false;

	}

	key.time = animation::clips_snap ( stock::clamp ( static_cast < float > ( rigging_number ( given, "time", 0.0 ) ), 0.0f, data.length ), data.rate );
	key.curve = keyframes_stepped ( at.doc->in->types, data, channel ) ? CLIPS_STEP : curve;

	int32_t track = animation::clips_track_find ( data, target, channel );

	if ( track < 0 ) {

		animation::clip_track made;

		made.target = target;
		made.channel = channel;
		data.tracks.push ( made );
		track = data.tracks.count ( ) - 1;

	}

	for ( const animation::clip_key& held : data.tracks [ track ].keys ) {

		if ( curved || stock::abs ( held.time - key.time ) >= 1.0e-5f )
			continue;

		key.curve = held.curve;

		for ( int32_t h = 0; h < 4; h++ )
			key.handles [ h ] = held.handles [ h ];

	}

	animation::clips_key_set ( data.tracks [ track ], key );

	if ( !keyframes_store ( at, id, data, "Set key" ) ) {

		out.message = stock::text ( "the key could not be stored" );

		return false;

	}

	out.message = stock::text ( stock::writer ( ).add ( "set " ).add ( animation::clips_channel_name ( data, channel ) ).add ( " at " ).fixed ( key.time, 2 ).add ( " s" ).get ( ) );

	return true;

}

bool workshop::keyframes_key_delete ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity animator;
	animation::clip_data data;
	stock::list < float > times;
	int32_t target = -1;
	int32_t channel = -1;

	if ( !keyframes_clip ( at, given, id, animator, data, out ).valid ( ) )
		return false;

	if ( !keyframes_times ( given.get ( "times" ), times ) ) {

		out.message = stock::text ( "times are seconds separated by spaces" );

		return false;

	}

	if ( !keyframes_only ( at, given, animator, data, target, channel, out ) )
		return false;

	int32_t removed = 0;

	for ( int32_t t = data.tracks.count ( ) - 1; t >= 0; t-- ) {

		if ( !keyframes_matches ( data, data.tracks [ t ], target, channel ) )
			continue;

		for ( float time : times )
			if ( animation::clips_key_remove ( data.tracks [ t ], animation::clips_snap ( time, data.rate ) ) )
				removed++;

		if ( data.tracks [ t ].keys.empty ( ) )
			data.tracks.remove ( t );

	}

	if ( removed == 0 ) {

		out.message = stock::text ( "there is no key there" );

		return false;

	}

	if ( !keyframes_store ( at, id, data, "Delete keys" ) ) {

		out.message = stock::text ( "the clip could not be stored" );

		return false;

	}

	if ( at.animation )
		at.animation->picked.clear ( );

	out.message = stock::text ( stock::writer ( ).add ( "deleted " ).number ( removed ).add ( removed == 1 ? " key" : " keys" ).get ( ) );

	return true;

}

bool workshop::keyframes_keys_move ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity animator;
	animation::clip_data data;
	stock::list < float > times;
	int32_t target = -1;
	int32_t channel = -1;
	float by = static_cast < float > ( rigging_number ( given, "by", 0.0 ) );

	if ( !keyframes_clip ( at, given, id, animator, data, out ).valid ( ) )
		return false;

	if ( !keyframes_times ( given.get ( "times" ), times ) ) {

		out.message = stock::text ( "times are seconds separated by spaces" );

		return false;

	}

	if ( !keyframes_only ( at, given, animator, data, target, channel, out ) )
		return false;

	int32_t moved = 0;

	for ( animation::clip_track& track : data.tracks ) {

		if ( !keyframes_matches ( data, track, target, channel ) )
			continue;

		stock::list < animation::clip_key > taken;

		for ( float time : times ) {

			float snapped = animation::clips_snap ( time, data.rate );

			for ( int32_t k = 0; k < track.keys.count ( ); k++ ) {

				if ( stock::abs ( track.keys [ k ].time - snapped ) >= 1.0e-5f )
					continue;

				taken.push ( track.keys [ k ] );
				track.keys.remove ( k );

				break;

			}

		}

		for ( animation::clip_key key : taken ) {

			key.time = animation::clips_snap ( key.time + by, data.rate );

			if ( key.time < 0.0f || key.time > data.length + 1.0e-5f ) {

				out.message = stock::text ( "keys cannot move past the start or the end of the clip" );

				return false;

			}

			for ( const animation::clip_key& still : track.keys ) {

				if ( stock::abs ( still.time - key.time ) >= 1.0e-5f )
					continue;

				out.message = stock::text ( stock::writer ( ).add ( "a key is already at " ).fixed ( key.time, 2 ).add ( " s on " ).add ( animation::clips_channel_name ( data, track.channel ) ).get ( ) );

				return false;

			}

			animation::clips_key_set ( track, key );
			moved++;

		}

	}

	if ( moved == 0 ) {

		out.message = stock::text ( "there is no key there" );

		return false;

	}

	if ( !keyframes_store ( at, id, data, "Move keys" ) ) {

		out.message = stock::text ( "the clip could not be stored" );

		return false;

	}

	for ( int32_t i = 0; at.animation && at.animation->clip == id && i < at.animation->picked.count ( ); i++ ) {

		key_pick& pick = at.animation->picked [ i ];

		if ( pick.track < 0 || pick.track >= data.tracks.count ( ) || !keyframes_matches ( data, data.tracks [ pick.track ], target, channel ) )
			continue;

		for ( float time : times ) {

			if ( stock::abs ( animation::clips_snap ( time, data.rate ) - pick.time ) >= 1.0e-5f )
				continue;

			pick.time = animation::clips_snap ( pick.time + by, data.rate );

			break;

		}

	}

	out.message = stock::text ( stock::writer ( ).add ( "moved " ).number ( moved ).add ( moved == 1 ? " key" : " keys" ).get ( ) );

	return true;

}

bool workshop::keyframes_keys_copy ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	uint64_t into = actions_id ( given.get ( "into" ) );
	world::entity animator;
	animation::clip_data data;
	animation::clip_data made;
	stock::list < float > times;
	int32_t target = -1;
	int32_t channel = -1;
	int32_t copied = 0;
	float first = CLIPS_LENGTH_MOST;
	float to = static_cast < float > ( rigging_number ( given, "to", 0.0 ) );
	stock::text why;

	if ( !keyframes_clip ( at, given, id, animator, data, out ).valid ( ) )
		return false;

	if ( !keyframes_times ( given.get ( "times" ), times ) ) {

		out.message = stock::text ( "times are seconds separated by spaces" );

		return false;

	}

	if ( !keyframes_only ( at, given, animator, data, target, channel, out ) )
		return false;

	into = into ? into : id;

	if ( !animation::clips_read ( *at.doc->in, journal_entity ( *at.doc, into ), made, why ) ) {

		out.message = stock::text ( "keys can only be copied into a clip" );

		return false;

	}

	for ( float& time : times ) {

		time = animation::clips_snap ( time, data.rate );
		first = stock::min ( first, time );

	}

	for ( const animation::clip_track& track : data.tracks ) {

		if ( !keyframes_matches ( data, track, target, channel ) )
			continue;

		for ( const animation::clip_key& key : track.keys ) {

			bool wanted = false;

			for ( float time : times )
				wanted = wanted || stock::abs ( key.time - time ) < 1.0e-5f;

			if ( !wanted )
				continue;

			animation::clip_key put = key;

			put.time = animation::clips_snap ( to + key.time - first, made.rate );

			if ( put.time > made.length + 1.0e-5f ) {

				out.message = stock::text ( "keys cannot go past the end of the clip" );

				return false;

			}

			if ( !keyframes_put ( data, track, put, made ) ) {

				out.message = stock::text ( "the clip holds as many names as it can" );

				return false;

			}

			copied++;

		}

	}

	if ( copied == 0 ) {

		out.message = stock::text ( "there is no key there" );

		return false;

	}

	if ( !keyframes_store ( at, into, made, "Copy keys" ) ) {

		out.message = stock::text ( "the clip could not be stored" );

		return false;

	}

	out.message = stock::text ( stock::writer ( ).add ( "copied " ).number ( copied ).add ( copied == 1 ? " key" : " keys" ).get ( ) );

	return true;

}

bool workshop::keyframes_curve_set ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity animator;
	animation::clip_data data;
	stock::list < float > times;
	stock::list < float > handles;
	int32_t target = -1;
	int32_t channel = -1;
	uint32_t curve = CLIPS_LINEAR;

	if ( !keyframes_clip ( at, given, id, animator, data, out ).valid ( ) )
		return false;

	if ( !keyframes_times ( given.get ( "times" ), times ) || !keyframes_curve ( given.get ( "curve" ), curve ) ) {

		out.message = stock::text ( "times are seconds separated by spaces, and curve is linear, step or bezier" );

		return false;

	}

	if ( !keyframes_times ( given.get ( "handles" ), handles ) || handles.count ( ) != 4 || handles [ 0 ] < 0.0f || handles [ 0 ] > 1.0f || handles [ 2 ] < 0.0f || handles [ 2 ] > 1.0f ) {

		out.message = stock::text ( "handles are four numbers, x1 y1 x2 y2, each x from 0 to 1" );

		return false;

	}

	if ( !keyframes_only ( at, given, animator, data, target, channel, out ) )
		return false;

	int32_t changed = 0;

	for ( animation::clip_track& track : data.tracks ) {

		if ( !keyframes_matches ( data, track, target, channel ) || animation::channels_stepped ( track.channel ) )
			continue;

		for ( animation::clip_key& key : track.keys ) {

			bool listed = false;

			for ( float time : times )
				listed = listed || stock::abs ( key.time - animation::clips_snap ( time, data.rate ) ) < 1.0e-5f;

			if ( !listed )
				continue;

			key.curve = curve;

			for ( int32_t h = 0; h < 4; h++ )
				key.handles [ h ] = handles [ h ];

			changed++;

		}

	}

	if ( changed == 0 ) {

		out.message = stock::text ( "there is no key there whose curve can change" );

		return false;

	}

	if ( !keyframes_store ( at, id, data, "Set curve" ) ) {

		out.message = stock::text ( "the clip could not be stored" );

		return false;

	}

	out.message = stock::text ( stock::writer ( ).add ( "made " ).number ( changed ).add ( changed == 1 ? " key " : " keys " ).add ( keyframes_curve_name ( curve ) ).get ( ) );

	return true;

}

bool workshop::keyframes_event ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity animator;
	animation::clip_data data;
	const char* name = given.get ( "name" );

	if ( !keyframes_clip ( at, given, id, animator, data, out ).valid ( ) )
		return false;

	if ( !name || !name [ 0 ] || stock::text ( name ).find ( "\n" ) >= 0 ) {

		out.message = stock::text ( "an event needs a name on one line" );

		return false;

	}

	animation::clip_key key;
	int32_t track = animation::clips_track_find ( data, CLIPS_SELF, CHANNELS_EVENT );

	key.time = animation::clips_snap ( stock::clamp ( static_cast < float > ( rigging_number ( given, "time", 0.0 ) ), 0.0f, data.length ), data.rate );
	key.value = static_cast < float > ( animation::clips_name_find ( data, name, true ) );
	key.curve = CLIPS_STEP;

	if ( track < 0 ) {

		animation::clip_track made;

		made.target = CLIPS_SELF;
		made.channel = CHANNELS_EVENT;
		data.tracks.push ( made );
		track = data.tracks.count ( ) - 1;

	}

	animation::clips_key_set ( data.tracks [ track ], key );

	if ( !keyframes_store ( at, id, data, "Add event" ) ) {

		out.message = stock::text ( "the clip could not be stored" );

		return false;

	}

	out.message = stock::text ( stock::writer ( ).add ( "added event " ).add ( name ).add ( " at " ).fixed ( key.time, 2 ).add ( " s" ).get ( ) );

	return true;

}