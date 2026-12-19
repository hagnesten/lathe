#include "workshop/keyframes/keyframes.h"
#include "workshop/rigging/rigging.h"
#include "workshop/journal/journal.h"
#include "workshop/naming/naming.h"
#include "workshop/docking/docking.h"
#include "animation/channels/channels.h"
#include "animation/posing/posing.h"
#include "animation/reaching/reaching.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/lines/lines.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::keyframes_register ( action_registry& registry ) {

	stock::text why;
	action_definition made;
	action_argument clip = actions_argument ( "id", argument_kind::ENTITY, "The clip: an entity with a clip_2d, as @id", true, nullptr );
	action_argument target = actions_argument ( "target", argument_kind::ENTITY, "The entity the keys move, as @id: a bone or sprite under the clip's animated entity, or that entity itself", true, nullptr );
	action_argument channel = actions_argument ( "channel", argument_kind::CHOICE, "What the key sets: x, y, angle, scale_x, scale_y, picture, alpha, frame or event", true, nullptr );
	action_argument curve = actions_argument ( "curve", argument_kind::CHOICE, "How the value goes on to the next key: linear, step or bezier; a key already there keeps its own when left out, a new one is linear", false, "" );
	action_argument times = actions_argument ( "times", argument_kind::TEXT, "The times of the keys in seconds, separated by spaces", true, nullptr );

	for ( uint32_t c = 0; c < CHANNELS_COUNT; c++ )
		channel.choices.push ( stock::text ( animation::channels_name ( c ) ) );

	for ( uint32_t c = 0; c < CLIPS_CURVES; c++ )
		curve.choices.push ( stock::text ( keyframes_curve_name ( c ) ) );

	auto add = [ & ] ( const char* name, const char* title, const char* description, const char* menu, const char* keywords, uint32_t needs, bool journaled, action_run run ) {

		made.name = stock::text ( name );
		made.title = stock::text ( title );
		made.description = stock::text ( description );
		made.menu = stock::text ( menu );
		made.keywords = stock::text ( keywords );
		made.needs = needs;
		made.journaled = journaled;
		made.run = run;
		actions_register ( registry, made, why );
		made.arguments.clear ( );

	};

	action_argument length = actions_argument ( "length", argument_kind::NUMBER, "How long the clip is, in seconds", false, "1" );
	action_argument rate = actions_argument ( "rate", argument_kind::WHOLE, "Frames a second the keys snap to", false, "30" );

	length.least = 0.001;
	length.most = 3600.0;
	rate.least = 1.0;
	rate.most = 240.0;
	made.arguments.push ( actions_argument ( "id", argument_kind::ENTITY, "The entity to animate, as @id; it gets an animator_2d if it has none", true, nullptr ) );
	made.arguments.push ( actions_argument ( "name", argument_kind::TEXT, "The clip's name", false, KEYFRAMES_NAME ) );
	made.arguments.push ( length );
	made.arguments.push ( rate );
	made.arguments.push ( actions_argument ( "loop", argument_kind::TRUTH, "Whether it starts over at its end", false, "true" ) );
	add ( "animation_clip_create", "Create clip", "Makes an animation clip under an entity, giving the entity an animator_2d that plays it when it has none. It is one step.", "Entity/Animation clip", "animation clip new create keyframes timeline", ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED, true, keyframes_clip_create );

	made.arguments.push ( clip );
	add ( "animation_edit", "Edit clip", "Shows a clip in the Animation view, its playhead at the start.", "", "animation clip open edit dopesheet", ACTION_NEEDS_WINDOW, false, keyframes_edit );

	action_argument at_time = actions_argument ( "time", argument_kind::NUMBER, "Seconds into the clip", true, nullptr );

	at_time.least = 0.0;
	made.arguments.push ( at_time );
	add ( "animation_time", "Move playhead", "Moves the Animation view's playhead, snapped to the clip's frames, and poses the scene there.", "", "animation playhead scrub time frame seek", ACTION_NEEDS_WINDOW, false, keyframes_time );

	made.arguments.push ( actions_argument ( "playing", argument_kind::TRUTH, "true plays the clip in the Animation view, false pauses it; left out it switches", false, "" ) );
	add ( "animation_play", "Play clip", "Plays the clip shown in the Animation view in the scene, without playing the game, or pauses it.", "Play/Play clip", "animation preview play pause clip", ACTION_NEEDS_WINDOW, false, keyframes_play );

	made.arguments.push ( actions_argument ( "recording", argument_kind::TRUTH, "true records, false stops; left out it switches", false, "" ) );
	add ( "animation_record", "Record keys", "While recording, moving, turning or sizing an entity in the scene view writes keys for it at the playhead.", "Edit/Record keys", "animation record keys auto key", ACTION_NEEDS_WINDOW, false, keyframes_record );

	action_argument shown_target = target;
	action_argument shown_channel = channel;

	shown_target.required = false;
	shown_target.fallback = stock::text ( "none" );
	shown_target.tip = stock::text ( "The entity whose channel the curve view shows, as @id" );
	shown_channel.required = false;
	shown_channel.fallback = stock::text ( );
	shown_channel.tip = stock::text ( "The channel the curve view shows" );
	made.arguments.push ( actions_argument ( "shown", argument_kind::TRUTH, "true shows the curve view, false hides it; left out it switches", false, "" ) );
	made.arguments.push ( shown_target );
	made.arguments.push ( shown_channel );
	add ( "animation_curves", "Show curves", "Shows or hides the curve view under the Animation view's keys, showing one entity's channel when given.", "", "animation curves graph editor tangents values", ACTION_NEEDS_WINDOW, false, keyframes_curves );

	made.arguments.push ( actions_argument ( "id", argument_kind::ENTITY, "The entity to key, as @id: a bone or sprite under the clip's animated entity, or that entity itself", true, nullptr ) );
	made.arguments.push ( actions_argument ( "clip", argument_kind::ENTITY, "The clip, as @id; the one the Animation view shows when none", false, "none" ) );
	made.arguments.push ( actions_argument ( "channels", argument_kind::TEXT, "all, place, turn or size, or channel names separated by spaces", false, "all" ) );
	made.arguments.push ( actions_argument ( "time", argument_kind::NUMBER, "Seconds into the clip; the Animation view's playhead when left out", false, "" ) );
	made.shortcut = stock::text ( "K" );
	add ( "animation_key", "Key", "Writes keys for an entity's channels as they are now, at a time in a clip. It is one step.", "Edit/Key", "animation key keyframe set record pose", ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED, true, keyframes_key );
	made.shortcut = stock::text ( );

	made.arguments.push ( clip );
	made.arguments.push ( target );
	made.arguments.push ( channel );
	made.arguments.push ( at_time );
	made.arguments.push ( actions_argument ( "value", argument_kind::TEXT, "The value: a number, or for picture the picture's path and for event its name", true, nullptr ) );
	made.arguments.push ( curve );
	add ( "animation_key_set", "Set key", "Writes one key with a value at a time in a clip. It is one step.", "", "animation key keyframe value set", ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED, true, keyframes_key_set );

	action_argument any_target = target;
	action_argument any_channel = channel;

	any_target.required = false;
	any_target.fallback = stock::text ( "none" );
	any_target.tip = stock::text ( "Only keys moving this entity, as @id; none for every entity" );
	any_channel.required = false;
	any_channel.fallback = stock::text ( );
	any_channel.tip = stock::text ( "Only keys of this channel; every channel when left out" );
	made.arguments.push ( clip );
	made.arguments.push ( times );
	made.arguments.push ( any_target );
	made.arguments.push ( any_channel );
	add ( "animation_key_delete", "Delete keys", "Deletes the keys at some times in a clip, of one entity or channel when given. It is one step.", "", "animation key keyframe delete remove", ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED, true, keyframes_key_delete );

	made.arguments.push ( clip );
	made.arguments.push ( times );
	made.arguments.push ( actions_argument ( "by", argument_kind::NUMBER, "Seconds to move them, later when above zero", true, nullptr ) );
	made.arguments.push ( any_target );
	made.arguments.push ( any_channel );
	add ( "animation_keys_move", "Move keys", "Moves the keys at some times in a clip later or earlier, snapped to its frames. It is one step.", "", "animation key keyframe move shift retime", ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED, true, keyframes_keys_move );

	action_argument curve_needed = curve;

	curve_needed.required = true;
	curve_needed.fallback = stock::text ( );
	made.arguments.push ( clip );
	made.arguments.push ( times );
	made.arguments.push ( any_target );
	made.arguments.push ( any_channel );
	made.arguments.push ( curve_needed );
	made.arguments.push ( actions_argument ( "handles", argument_kind::TEXT, "For bezier, the two handles as four numbers, x1 y1 x2 y2, each x from 0 to 1 of the way to the next key and each y of the change", false, "0.333 0 0.667 1" ) );
	add ( "animation_curve", "Set curve", "Sets how the value goes from keys to the next ones: in a straight line, holding until the next key, or along a bezier curve. It is one step.", "", "animation curve ease bezier linear step tangent interpolation", ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED, true, keyframes_curve_set );

	made.arguments.push ( clip );
	made.arguments.push ( at_time );
	made.arguments.push ( actions_argument ( "name", argument_kind::TEXT, "The event's name, sent to game code as its key", true, nullptr ) );
	add ( "animation_event", "Add event", "Puts an event on a frame of a clip: game code reading animation_event_2d hears it when the clip plays past it. It is one step.", "", "animation event frame notify footstep callback", ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED, true, keyframes_event );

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

bool workshop::keyframes_channels ( const char* names, stock::list < uint32_t >& out ) {

	stock::text all ( names && names [ 0 ] ? names : "all" );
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

		if ( !animation::channels_find ( word.get ( ), channel ) || channel == CHANNELS_EVENT )
			return false;

		out.push ( channel );

	}

	return !out.empty ( );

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

	if ( !at.animation || !at.doc || !at.doc->in || at.playing || !at.animation->clip )
		return;

	world::world& in = *at.doc->in;
	world::entity clip = journal_entity ( *at.doc, at.animation->clip );
	world::entity animator = clip.valid ( ) ? keyframes_animator ( in, clip ) : world::entity ( );
	animation::clip_data data;
	stock::text why;

	if ( !animator.valid ( ) || !animation::clips_read ( in, clip, data, why ) )
		return;

	animation::posing_apply ( in, animator, data, animation::clips_wrap ( at.animation->time, data.length, false ), nullptr, 0.0f, 0.0f );
	animation::reaching_solve_all ( in );
	at.animation->posed = true;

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

bool workshop::keyframes_clip_create ( action_context& at, const action_values& given, action_result& out ) {

	uint64_t id = 0;
	world::entity root = rigging_entity ( at, given, "id", id, out );
	const char* name = given.get ( "name" );
	const char* loop = given.get ( "loop" );

	if ( !root.valid ( ) )
		return false;

	world::world& in = *at.doc->in;
	bool fresh = !world::world_has ( in, root, in.types.animator_2d );
	const world::entity* children = nullptr;
	int32_t order = world::hierarchy_children ( in, root, children );
	uint64_t clip = journal_create ( *at.doc );
	stock::writer length;
	stock::writer rate;
	stock::writer link;

	length.real ( rigging_number ( given, "length", 1.0 ) );
	rate.real ( rigging_number ( given, "rate", 30.0 ) );
	link.letter ( '@' ).natural ( clip );

	bool fine = journal_set ( *at.doc, clip, "name.value", actions_quoted ( stock::text ( name && name [ 0 ] ? name : KEYFRAMES_NAME ) ).get ( ) ) && journal_move ( *at.doc, clip, id, order ) && journal_set ( *at.doc, clip, "clip_2d.length", length.get ( ) ) && journal_set ( *at.doc, clip, "clip_2d.rate", rate.get ( ) ) && journal_set ( *at.doc, clip, "clip_2d.loop", loop && stock::equal ( loop, "false" ) ? "false" : "true" );

	if ( fine && fresh )
		fine = journal_add ( *at.doc, id, "animator_2d" );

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

	at.animation->clip = id;
	at.animation->time = 0.0f;
	at.animation->playing = false;
	at.animation->picked.clear ( );
	at.animation->curve_track = -1;

	if ( at.layout )
		dock_show ( *at.layout, static_cast < int32_t > ( dock_view::ANIMATION ) );

	keyframes_pose ( at );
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
	keyframes_pose ( at );
	out.message = stock::text ( stock::writer ( ).add ( "at " ).fixed ( time, 2 ).add ( " s, frame " ).number ( static_cast < int64_t > ( stock::round ( time * data.rate ) ) ).get ( ) );

	return true;

}

bool workshop::keyframes_play ( action_context& at, const action_values& given, action_result& out ) {

	const char* wanted = given.get ( "playing" );

	if ( !at.animation || !at.animation->clip ) {

		out.message = stock::text ( "the Animation view shows no clip" );

		return false;

	}

	at.animation->playing = wanted && wanted [ 0 ] ? stock::equal ( wanted, "true" ) : !at.animation->playing;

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

	if ( !at.animation || !at.animation->clip || !at.doc || !at.doc->in ) {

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

		animation::channels_find ( named, channel );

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

	if ( !keyframes_channels ( given.get ( "channels" ), channels ) ) {

		out.message = stock::text ( "channels are all, place, turn, size, or x, y, angle, scale_x, scale_y, picture, alpha and frame" );

		return false;

	}

	world::world& in = *at.doc->in;
	world::entity one = journal_entity ( *at.doc, actions_id ( given.get ( "id" ) ) );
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

		} else if ( !animation::channels_get ( in, one, channel, value ) ) {

			continue;

		}

		int32_t track = animation::clips_track_find ( data, target, channel );

		if ( track < 0 ) {

			animation::clip_track made;

			made.target = target;
			made.channel = channel;
			data.tracks.push ( made );
			track = data.tracks.count ( ) - 1;

		}

		key.time = time;
		key.value = value;
		key.curve = animation::channels_stepped ( channel ) ? CLIPS_STEP : CLIPS_LINEAR;
		animation::clips_key_set ( data.tracks [ track ], key );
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

	animation::channels_find ( given.get ( "channel" ), channel );

	bool curved = keyframes_curve ( given.get ( "curve" ), curve );

	if ( channel == CHANNELS_PICTURE || channel == CHANNELS_EVENT ) {

		key.value = static_cast < float > ( animation::clips_name_find ( data, value, true ) );

	} else if ( !value || !stock::scan_real ( value, stock::length ( value ), key.value ).fine || !stock::is_finite ( key.value ) ) {

		out.message = stock::text ( "the value must be a number" );

		return false;

	}

	key.time = animation::clips_snap ( stock::clamp ( static_cast < float > ( rigging_number ( given, "time", 0.0 ) ), 0.0f, data.length ), data.rate );
	key.curve = animation::channels_stepped ( channel ) ? CLIPS_STEP : curve;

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

	out.message = stock::text ( stock::writer ( ).add ( "set " ).add ( animation::channels_name ( channel ) ).add ( " at " ).fixed ( key.time, 2 ).add ( " s" ).get ( ) );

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

	const char* named = given.get ( "channel" );
	uint32_t found = 0;

	if ( named && named [ 0 ] && animation::channels_find ( named, found ) )
		channel = static_cast < int32_t > ( found );

	if ( actions_id ( given.get ( "target" ) ) ) {

		uint32_t index = CLIPS_SELF;

		if ( !keyframes_target ( at, given, animator, data, index, out ) )
			return false;

		target = index == CLIPS_SELF ? -2 : static_cast < int32_t > ( index );

	}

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

	const char* named = given.get ( "channel" );
	uint32_t found = 0;

	if ( named && named [ 0 ] && animation::channels_find ( named, found ) )
		channel = static_cast < int32_t > ( found );

	if ( actions_id ( given.get ( "target" ) ) ) {

		uint32_t index = CLIPS_SELF;

		if ( !keyframes_target ( at, given, animator, data, index, out ) )
			return false;

		target = index == CLIPS_SELF ? -2 : static_cast < int32_t > ( index );

	}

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

				out.message = stock::text ( stock::writer ( ).add ( "a key is already at " ).fixed ( key.time, 2 ).add ( " s on " ).add ( animation::channels_name ( track.channel ) ).get ( ) );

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

	if ( at.animation )
		for ( key_pick& pick : at.animation->picked )
			pick.time = animation::clips_snap ( pick.time + by, data.rate );

	out.message = stock::text ( stock::writer ( ).add ( "moved " ).number ( moved ).add ( moved == 1 ? " key" : " keys" ).get ( ) );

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

	const char* named = given.get ( "channel" );
	uint32_t found = 0;

	if ( named && named [ 0 ] && animation::channels_find ( named, found ) )
		channel = static_cast < int32_t > ( found );

	if ( actions_id ( given.get ( "target" ) ) ) {

		uint32_t index = CLIPS_SELF;

		if ( !keyframes_target ( at, given, animator, data, index, out ) )
			return false;

		target = index == CLIPS_SELF ? -2 : static_cast < int32_t > ( index );

	}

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