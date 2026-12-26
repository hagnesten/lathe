#include "workshop/motioning/motioning.h"
#include "workshop/bodies/bodies.h"
#include "workshop/figures/figures.h"
#include "workshop/keyframes/keyframes.h"
#include "workshop/rigging/rigging.h"
#include "os/files/files/files.h"
#include "play/characters/characters.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::motioning_register ( action_registry& registry ) {

	const uint32_t editing = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED;
	const argument_row id = { .name = "id", .kind = argument_kind::ENTITY, .tip = "The character, as @id", .required = true };
	const argument_row clip = { .name = "clip", .tip = "The clip, by name; the one the Animation view shows when left out" };
	const argument_row joint = { .name = "joint", .tip = "The joint, by name", .required = true };
	const argument_row any_joint = { .name = "joint", .tip = "The joint, by name, or several separated by commas; every joint with keys when left out" };
	const argument_row channel = { .name = "channel", .kind = argument_kind::CHOICE, .tip = "move, turn or size", .required = true, .choices = "move turn size" };
	const argument_row any_channel = { .name = "channel", .kind = argument_kind::CHOICE, .tip = "move, turn or size; all three when left out", .choices = "move turn size" };
	const argument_row times = { .name = "times", .tip = "The keys' times in seconds, separated by spaces", .required = true };
	const action_row rows [ ] = {
		{
			.name = "motion_key_set",
			.title = "Set joint key",
			.description = "Keys a joint of a character's clip at a time, adding the key or changing the one there. Kept in the .motions file beside the model, which is never written to; it is one step.",
			.keywords = "animation keyframe joint bone pose clip 3d key add",
			.needs = editing,
			.run = motioning_key_set,
			.arguments = {
				id,
				clip,
				joint,
				channel,
				{ .name = "time", .kind = argument_kind::NUMBER, .tip = "When, in seconds", .required = true, .least = 0.0 },
				{ .name = "value", .tip = "Three numbers: a place, degrees about x, y and z, or a size; as the clip has it then when left out" }
			}
		},
		{
			.name = "motion_key_delete",
			.title = "Delete joint keys",
			.description = "Takes keys out of a character's clip. It is one step.",
			.keywords = "animation keyframe joint bone clip 3d key remove",
			.needs = editing,
			.run = motioning_key_delete,
			.arguments = { id, clip, any_joint, any_channel, times }
		},
		{
			.name = "motion_keys_move",
			.title = "Move joint keys",
			.description = "Moves keys of a character's clip in time. A key moved onto another replaces it. It is one step.",
			.keywords = "animation keyframe joint bone clip 3d timing retime shift",
			.needs = editing,
			.run = motioning_keys_move,
			.arguments = { id, clip, any_joint, any_channel, times, { .name = "by", .kind = argument_kind::NUMBER, .tip = "Seconds to move them by, back when below 0", .required = true } }
		},
		{
			.name = "motion_keys_copy",
			.title = "Copy joint keys",
			.description = "Copies keys of a character's clip to another time, and to another joint or clip when given. It is one step.",
			.keywords = "animation keyframe joint bone clip 3d paste duplicate",
			.needs = editing,
			.run = motioning_keys_copy,
			.arguments = {
				id,
				clip,
				any_joint,
				any_channel,
				times,
				{ .name = "to", .kind = argument_kind::NUMBER, .tip = "Where the first of them lands, in seconds", .required = true, .least = 0.0 },
				{ .name = "into_joint", .tip = "The joint that gets them; the same one when left out" },
				{ .name = "into_clip", .tip = "The clip that gets them; the same one when left out" }
			}
		},
		{
			.name = "motion_curve_set",
			.title = "Set joint key curve",
			.description = "Sets how a joint goes from a key to the next: in a line, in one step, along a bezier curve, or smoothly through its keys. It is one step.",
			.keywords = "animation keyframe joint bone clip 3d ease interpolation tangent bezier",
			.needs = editing,
			.run = motioning_curve_set,
			.arguments = {
				id,
				clip,
				any_joint,
				any_channel,
				times,
				{ .name = "curve", .kind = argument_kind::CHOICE, .tip = "How it goes on from those keys", .required = true, .choices = "linear step bezier smooth" },
				{ .name = "handles", .tip = "For bezier, the two handles as x y x y; time from 0 to 1 and how far" }
			}
		},
		{
			.name = "motion_keys_thin",
			.title = "Thin joint keys",
			.description = "Drops the keys a straight line between the others gives back, so a clip recorded at every frame can be keyed by hand. Eased and held keys stay. It is one step.",
			.keywords = "animation keyframe joint bone clip 3d reduce simplify baked decimate",
			.needs = editing,
			.run = motioning_keys_thin,
			.arguments = {
				id,
				clip,
				any_joint,
				any_channel,
				{ .name = "within", .kind = argument_kind::NUMBER, .tip = "How far a joint may stray: degrees for turn, units for move and size; 0.5 degrees and 0.002 when left out", .least = 0.0 }
			}
		},
		{
			.name = "motion_track_reset",
			.title = "Reset joint keys",
			.description = "Drops what was keyed for a joint, so it plays the model's own keys again. It is one step.",
			.keywords = "animation keyframe joint bone clip 3d revert original",
			.needs = editing,
			.run = motioning_track_reset,
			.arguments = { id, clip, any_joint, any_channel }
		},
		{
			.name = "motion_clip_create",
			.title = "Create joint clip",
			.description = "Gives a character a new clip to key, empty, as a copy of another, or, with start, as a stretch cut out of one of the model's clips, which follows the model when it is exported again. It is one step.",
			.keywords = "animation clip new 3d joint bone duplicate cut split stretch take",
			.needs = editing,
			.run = motioning_clip_create,
			.arguments = {
				id,
				{ .name = "name", .tip = "The clip's name", .required = true },
				{ .name = "length", .kind = argument_kind::NUMBER, .tip = "Its length in seconds; as long as what it copies, or 1, when left out", .least = 0.001, .most = MOTIONS_LENGTH_MOST },
				{ .name = "from", .tip = "A clip to copy; the rest pose when left out" },
				{ .name = "start", .kind = argument_kind::NUMBER, .tip = "Where in from the new clip starts, in seconds; it is then a cut of it and not a copy", .least = 0.0, .most = MOTIONS_LENGTH_MOST }
			}
		},
		{
			.name = "motion_clip_length",
			.title = "Set joint clip length",
			.description = "Makes a character's clip longer or shorter, or moves where a clip cut from another starts in it. A clip is not cut shorter than its last key set here. It is one step.",
			.keywords = "animation clip length duration 3d joint start cut trim",
			.needs = editing,
			.run = motioning_clip_length,
			.arguments = {
				id,
				clip,
				{ .name = "length", .kind = argument_kind::NUMBER, .tip = "Its length in seconds; kept when left out", .least = 0.001, .most = MOTIONS_LENGTH_MOST },
				{ .name = "start", .kind = argument_kind::NUMBER, .tip = "Where in the clip it is cut from it starts, in seconds; kept when left out", .least = 0.0, .most = MOTIONS_LENGTH_MOST }
			}
		},
		{
			.name = "motion_clip_rename",
			.title = "Rename joint clip",
			.description = "Gives a clip made here another name. State machines that play it under the old name are not changed. It is one step.",
			.keywords = "animation clip name 3d joint cut",
			.needs = editing,
			.run = motioning_clip_rename,
			.arguments = { id, clip, { .name = "name", .tip = "Its new name", .required = true } }
		},
		{
			.name = "motion_clip_delete",
			.title = "Delete joint clip",
			.description = "Deletes a clip made here, or drops every change made to one of the model's own. It is one step.",
			.keywords = "animation clip remove 3d joint revert",
			.needs = editing,
			.run = motioning_clip_delete,
			.arguments = { id, clip }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::motioning_open ( action_context& at, const action_values& given, motion_edit& out, action_result& result ) {

	stock::list < uint8_t > bytes;

	out.id = actions_id ( given.get ( "id" ) );

	world::entity one = journal_entity ( *at.doc, out.id );

	if ( !one.valid ( ) ) {

		result.message = stock::text ( "there is no entity with that id in the document" );

		return false;

	}

	out.model = figures_model ( *at.doc->in, one, result );

	if ( !out.model )
		return false;

	if ( !out.model->motions_problem.empty ( ) ) {

		result.message = out.model->motions_problem;

		return false;

	}

	out.set = out.model->motions;
	out.path = animation::shelf_beside ( out.model->path, ".motions" );

	if ( os::file_load ( out.model->motions_full, bytes ) == os::file_error::NONE )
		out.before.set ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	return true;

}

bool workshop::motioning_clip ( action_context& at, const action_values& given, motion_edit& out, action_result& result ) {

	const char* clip = given.get ( "clip" );

	if ( !motioning_open ( at, given, out, result ) )
		return false;

	if ( clip && clip [ 0 ] )
		out.name = stock::text ( clip );
	else if ( at.animation && at.animation->figure.id == out.id && !at.animation->figure.clip.empty ( ) )
		out.name = at.animation->figure.clip;
	else if ( !out.model->clips.empty ( ) )
		out.name = out.model->clips [ 0 ].name;

	out.source = animation::shelf_clip_find ( *out.model, out.name.get ( ) );

	if ( out.source < 0 )
		result.message = out.name.empty ( ) ? stock::text ( "the model has no clips; run motion_clip_create first" ) : stock::writer ( ).add ( "the model has no clip named " ).add ( out.name ).take ( );

	return out.source >= 0;

}

bool workshop::motioning_store ( action_context& at, const motion_edit& edit, const char* title, action_result& out ) {

	stock::text after;

	if ( !animation::motions_check ( edit.set, out.message ) )
		return false;

	if ( !edit.set.clips.empty ( ) )
		animation::motions_write ( edit.set, after );

	if ( after != edit.before && !journal_file ( *at.doc, edit.path.get ( ), edit.before, after, bodies_write, title ) ) {

		out.message = at.doc->problem;

		return false;

	}

	motioning_show ( at, edit );

	return true;

}

void workshop::motioning_show ( action_context& at, const motion_edit& edit ) {

	world::world& in = *at.doc->in;
	world::entity one = journal_entity ( *at.doc, edit.id );
	const animation::shelf_model* model = play::characters_model ( in, one );
	animation::pose posed;
	stock::text why;

	if ( !at.animation || at.animation->figure.id != edit.id || !model || model->failed || !world::world_has ( in, one, in.types.skeleton_3d ) )
		return;

	shown_figure& shown = at.animation->figure;

	if ( !shown.clip.empty ( ) && animation::shelf_clip_find ( *model, shown.clip.get ( ) ) < 0 )
		shown = figures_first ( edit.id, *model );

	if ( figures_preview_pose ( *model, figures_machine ( in, one ), shown, posed, why ) )
		play::characters_pose_write ( in, one, posed );

}

animation::motion_clip& workshop::motioning_record ( motion_edit& edit ) {

	int32_t found = animation::motions_clip_find ( edit.set, edit.name.get ( ) );

	if ( found >= 0 )
		return edit.set.clips [ found ];

	animation::motion_clip made;

	made.name = edit.name;
	made.length = edit.source >= 0 ? stock::max ( edit.model->clips [ edit.source ].length, 0.001f ) : 1.0f;

	return edit.set.clips.push ( stock::move ( made ) );

}

animation::motion_track& workshop::motioning_track ( motion_edit& edit, const motion_pick& on ) {

	animation::motion_clip& clip = motioning_record ( edit );
	int32_t found = animation::motions_track_find ( clip, edit.model->bones.joints [ on.joint ].name.get ( ), on.channel );

	if ( found >= 0 )
		return clip.tracks [ found ];

	models::model_clip empty;
	animation::motion_track made;

	animation::motions_track_copy ( edit.source >= 0 ? edit.model->clips [ edit.source ] : empty, on.joint, on.channel, edit.model->bones, MOTIONS_SAME, made );

	return clip.tracks.push ( stock::move ( made ) );

}

void workshop::motioning_tidy ( motion_edit& edit ) {

	for ( int32_t c = edit.set.clips.count ( ) - 1; c >= 0; c-- ) {

		animation::motion_clip& clip = edit.set.clips [ c ];
		int32_t own = animation::shelf_clip_find ( *edit.model, clip.name.get ( ) );

		for ( int32_t t = clip.tracks.count ( ) - 1; t >= 0; t-- )
			if ( clip.tracks [ t ].keys.empty ( ) )
				clip.tracks.remove ( t );

		if ( clip.of.empty ( ) && clip.tracks.empty ( ) && own >= 0 && own < edit.model->clips_own && clip.length == edit.model->clip_lengths [ own ] )
			edit.set.clips.remove ( c );

	}

}

bool workshop::motioning_picks ( const motion_edit& edit, const action_values& given, stock::list < motion_pick >& out, action_result& result ) {

	stock::list < int32_t > joints;
	int32_t channel = -1;

	out.clear ( );

	if ( !motioning_channel ( given, false, channel, result ) || !motioning_joints ( edit, given.get ( "joint" ), joints, result ) )
		return false;

	for ( const models::model_channel& one : edit.model->clips [ edit.source ].channels ) {

		motion_pick made;

		if ( one.path == MODEL_WEIGHTS || one.node < 0 || one.node >= edit.model->bones.joints.count ( ) || ( !joints.empty ( ) && !joints.has ( one.node ) ) || ( channel >= 0 && one.path != channel ) )
			continue;

		made.joint = one.node;
		made.channel = one.path;
		out.push ( made );

	}

	if ( out.empty ( ) )
		result.message = stock::text ( "the clip has no such keys" );

	return !out.empty ( );

}

bool workshop::motioning_joints ( const motion_edit& edit, const char* names, stock::list < int32_t >& out, action_result& result ) {

	stock::text all ( names ? names : "" );
	int32_t start = 0;

	out.clear ( );

	for ( int32_t i = 0; i <= all.size ( ); i++ ) {

		if ( i < all.size ( ) && all [ i ] != ',' )
			continue;

		stock::text name ( all.get ( ) + start, i - start );
		int32_t joint = animation::skeletons_find ( edit.model->bones, name.get ( ) );

		start = i + 1;

		if ( name.empty ( ) )
			continue;

		if ( joint < 0 ) {

			result.message = stock::writer ( ).add ( "the model has no joint named " ).add ( name ).take ( );

			return false;

		}

		out.push ( joint );

	}

	return true;

}

bool workshop::motioning_channel ( const action_values& given, bool needed, int32_t& out, action_result& result ) {

	const char* named = given.get ( "channel" );

	out = named && named [ 0 ] ? animation::motions_channel_find ( named ) : -1;

	if ( out >= 0 || ( !needed && ( !named || !named [ 0 ] ) ) )
		return true;

	result.message = stock::text ( "a joint is keyed by move, turn or size" );

	return false;

}

bool workshop::motioning_times ( const action_values& given, stock::list < float >& out, action_result& result ) {

	if ( keyframes_times ( given.get ( "times" ), out ) )
		return true;

	result.message = stock::text ( "times are seconds separated by spaces" );

	return false;

}

bool workshop::motioning_value ( const char* words, int32_t channel, float* out, action_result& result ) {

	stock::list < float > numbers;

	if ( !keyframes_times ( words, numbers ) || numbers.count ( ) != 3 ) {

		result.message = stock::text ( "a value is three numbers separated by spaces" );

		return false;

	}

	motioning_value_made ( channel, numbers.data ( ), out );

	return true;

}

void workshop::motioning_value_made ( int32_t channel, const float* shown, float* out ) {

	stock::quaternion turned = { shown [ 0 ], shown [ 1 ], shown [ 2 ], 0.0f };

	if ( channel == MODEL_TURN )
		turned = stock::from_euler ( stock::radians ( shown [ 1 ] ), stock::radians ( shown [ 0 ] ), stock::radians ( shown [ 2 ] ) );

	out [ 0 ] = turned.x;
	out [ 1 ] = turned.y;
	out [ 2 ] = turned.z;
	out [ 3 ] = turned.w;

}

void workshop::motioning_value_shown ( int32_t channel, const float* value, float* out ) {

	for ( int32_t p = 0; p < 3; p++ )
		out [ p ] = value [ p ];

	if ( channel != MODEL_TURN )
		return;

	stock::to_euler ( { value [ 0 ], value [ 1 ], value [ 2 ], value [ 3 ] }, out [ 1 ], out [ 0 ], out [ 2 ] );

	for ( int32_t p = 0; p < 3; p++ )
		out [ p ] *= stock::degrees_per_radian_float;

}

void workshop::motioning_count ( int32_t keys, const char* what, action_result& out ) {

	out.message = stock::writer ( ).add ( what ).add ( " " ).number ( keys ).add ( keys == 1 ? " key" : " keys" ).take ( );

}

bool workshop::motioning_key_set ( action_context& at, const action_values& given, action_result& out ) {

	motion_edit edit;
	motion_pick on;
	animation::motion_key key;
	const char* value = given.get ( "value" );
	const char* joint = given.get ( "joint" );

	key.time = static_cast < float > ( rigging_number ( given, "time", 0.0 ) );

	if ( !motioning_clip ( at, given, edit, out ) || !motioning_channel ( given, true, on.channel, out ) )
		return false;

	on.joint = animation::skeletons_find ( edit.model->bones, joint );

	if ( on.joint < 0 ) {

		out.message = stock::writer ( ).add ( "the model has no joint named " ).add ( joint ).take ( );

		return false;

	}

	if ( value && value [ 0 ] ) {

		if ( !motioning_value ( value, on.channel, key.value, out ) )
			return false;

	} else {

		animation::motions_value ( &edit.model->clips [ edit.source ], edit.model->bones, on.joint, on.channel, key.time, key.value );

	}

	animation::motion_track& track = motioning_track ( edit, on );
	int32_t before = animation::motions_key_before ( track, key.time );

	key.curve = track.keys [ before ].curve;

	for ( int32_t h = 0; h < 4; h++ )
		key.handles [ h ] = track.keys [ before ].handles [ h ];

	animation::motions_key_put ( track, key );

	if ( !motioning_store ( at, edit, "Set joint key", out ) )
		return false;

	out.message = stock::writer ( ).add ( "keyed " ).add ( joint ).add ( " at " ).fixed ( key.time, 2 ).add ( " s" ).take ( );

	return true;

}

bool workshop::motioning_key_delete ( action_context& at, const action_values& given, action_result& out ) {

	motion_edit edit;
	stock::list < motion_pick > picks;
	stock::list < float > times;
	int32_t taken = 0;

	if ( !motioning_clip ( at, given, edit, out ) || !motioning_times ( given, times, out ) || !motioning_picks ( edit, given, picks, out ) )
		return false;

	for ( const motion_pick& on : picks ) {

		animation::motion_track& track = motioning_track ( edit, on );

		for ( float time : times ) {

			int32_t found = animation::motions_key_find ( track, time );

			if ( found < 0 )
				continue;

			if ( track.keys.count ( ) == 1 ) {

				out.message = stock::writer ( ).add ( "a joint keeps one key; run motion_track_reset to give " ).add ( track.joint ).add ( " the model's own again" ).take ( );

				return false;

			}

			track.keys.remove ( found );
			taken++;

		}

	}

	if ( taken == 0 ) {

		out.message = stock::text ( "there are no keys at those times" );

		return false;

	}

	if ( !motioning_store ( at, edit, "Delete joint keys", out ) )
		return false;

	motioning_count ( taken, "deleted", out );

	return true;

}

bool workshop::motioning_keys_move ( action_context& at, const action_values& given, action_result& out ) {

	motion_edit edit;
	stock::list < motion_pick > picks;
	stock::list < float > times;
	float by = static_cast < float > ( rigging_number ( given, "by", 0.0 ) );
	int32_t moved = 0;

	if ( !motioning_clip ( at, given, edit, out ) || !motioning_times ( given, times, out ) || !motioning_picks ( edit, given, picks, out ) )
		return false;

	float length = edit.model->clips [ edit.source ].length;

	for ( const motion_pick& on : picks ) {

		animation::motion_track& track = motioning_track ( edit, on );
		stock::list < animation::motion_key > lifted;

		for ( float time : times ) {

			int32_t found = animation::motions_key_find ( track, time );

			if ( found < 0 )
				continue;

			lifted.push ( track.keys [ found ] );
			track.keys.remove ( found );

		}

		for ( animation::motion_key& key : lifted ) {

			key.time = stock::clamp ( key.time + by, 0.0f, length );
			animation::motions_key_put ( track, key );
			moved++;

		}

	}

	if ( moved == 0 ) {

		out.message = stock::text ( "there are no keys at those times" );

		return false;

	}

	if ( !motioning_store ( at, edit, "Move joint keys", out ) )
		return false;

	motioning_count ( moved, "moved", out );

	return true;

}

bool workshop::motioning_keys_copy ( action_context& at, const action_values& given, action_result& out ) {

	motion_edit edit;
	motion_edit into;
	stock::list < motion_pick > picks;
	stock::list < float > times;
	const char* joint = given.get ( "into_joint" );
	const char* clip = given.get ( "into_clip" );
	float to = static_cast < float > ( rigging_number ( given, "to", 0.0 ) );
	int32_t copied = 0;

	if ( !motioning_clip ( at, given, edit, out ) || !motioning_times ( given, times, out ) || !motioning_picks ( edit, given, picks, out ) )
		return false;

	int32_t other = joint && joint [ 0 ] ? animation::skeletons_find ( edit.model->bones, joint ) : -1;

	into = edit;

	if ( clip && clip [ 0 ] ) {

		into.name = stock::text ( clip );
		into.source = animation::shelf_clip_find ( *edit.model, clip );

	}

	if ( into.source < 0 || ( joint && joint [ 0 ] && other < 0 ) ) {

		out.message = into.source < 0 ? stock::writer ( ).add ( "the model has no clip named " ).add ( clip ).take ( ) : stock::writer ( ).add ( "the model has no joint named " ).add ( joint ).take ( );

		return false;

	}

	for ( const motion_pick& on : picks ) {

		if ( other >= 0 && on.joint != picks [ 0 ].joint ) {

			out.message = stock::text ( "keys go to another joint from one joint at a time" );

			return false;

		}

	}

	float first = times [ 0 ];

	for ( float time : times )
		first = stock::min ( first, time );

	float length = into.model->clips [ into.source ].length;

	for ( const motion_pick& on : picks ) {

		const animation::motion_track from = motioning_track ( edit, on );
		motion_pick target = on;

		target.joint = other >= 0 ? other : on.joint;

		for ( float time : times ) {

			int32_t found = animation::motions_key_find ( from, time );

			if ( found < 0 )
				continue;

			animation::motion_key key = from.keys [ found ];

			key.time += to - first;

			if ( key.time > length ) {

				out.message = stock::writer ( ).add ( "the last key would land at " ).fixed ( key.time, 2 ).add ( " s, past the end of " ).add ( into.name ).take ( );

				return false;

			}

			animation::motions_key_put ( motioning_track ( into, target ), key );
			copied++;

		}

	}

	if ( copied == 0 ) {

		out.message = stock::text ( "there are no keys at those times" );

		return false;

	}

	if ( !motioning_store ( at, into, "Copy joint keys", out ) )
		return false;

	motioning_count ( copied, "copied", out );

	return true;

}

bool workshop::motioning_curve_set ( action_context& at, const action_values& given, action_result& out ) {

	motion_edit edit;
	stock::list < motion_pick > picks;
	stock::list < float > times;
	stock::list < float > handles;
	const char* words = given.get ( "handles" );
	uint32_t curve = CLIPS_LINEAR;
	int32_t changed = 0;

	if ( !motioning_clip ( at, given, edit, out ) || !motioning_times ( given, times, out ) || !motioning_picks ( edit, given, picks, out ) )
		return false;

	if ( !animation::motions_curve_find ( given.get ( "curve" ), curve ) ) {

		out.message = stock::text ( "a curve is linear, step, bezier or smooth" );

		return false;

	}

	if ( words && words [ 0 ] && ( !keyframes_times ( words, handles ) || handles.count ( ) != 4 ) ) {

		out.message = stock::text ( "handles are four numbers separated by spaces" );

		return false;

	}

	for ( const motion_pick& on : picks ) {

		animation::motion_track& track = motioning_track ( edit, on );

		for ( float time : times ) {

			int32_t found = animation::motions_key_find ( track, time );

			if ( found < 0 )
				continue;

			animation::motion_key& key = track.keys [ found ];

			key.curve = curve;
			changed++;

			for ( int32_t h = 0; h < handles.count ( ); h++ )
				key.handles [ h ] = handles [ h ];

		}

	}

	if ( changed == 0 ) {

		out.message = stock::text ( "there are no keys at those times" );

		return false;

	}

	if ( !motioning_store ( at, edit, "Set joint key curve", out ) )
		return false;

	motioning_count ( changed, "changed", out );

	return true;

}

bool workshop::motioning_keys_thin ( action_context& at, const action_values& given, action_result& out ) {

	motion_edit edit;
	stock::list < motion_pick > picks;
	int32_t dropped = 0;
	float turn = stock::radians ( static_cast < float > ( rigging_number ( given, "within", MOTIONING_THIN_TURN ) ) );
	float place = static_cast < float > ( rigging_number ( given, "within", MOTIONING_THIN_PLACE ) );

	if ( !motioning_clip ( at, given, edit, out ) || !motioning_picks ( edit, given, picks, out ) )
		return false;

	for ( const motion_pick& on : picks )
		dropped += animation::motions_thin ( motioning_track ( edit, on ), on.channel == MODEL_TURN ? turn : place );

	if ( dropped == 0 ) {

		out.message = stock::text ( "no key can go without the joint straying further than that" );

		return false;

	}

	if ( !motioning_store ( at, edit, "Thin joint keys", out ) )
		return false;

	motioning_count ( dropped, "dropped", out );

	return true;

}

bool workshop::motioning_track_reset ( action_context& at, const action_values& given, action_result& out ) {

	motion_edit edit;
	stock::list < motion_pick > picks;
	int32_t dropped = 0;

	if ( !motioning_clip ( at, given, edit, out ) || !motioning_picks ( edit, given, picks, out ) )
		return false;

	int32_t record = animation::motions_clip_find ( edit.set, edit.name.get ( ) );

	for ( int32_t p = 0; record >= 0 && p < picks.count ( ); p++ ) {

		animation::motion_clip& clip = edit.set.clips [ record ];
		int32_t found = animation::motions_track_find ( clip, edit.model->bones.joints [ picks [ p ].joint ].name.get ( ), picks [ p ].channel );

		if ( found < 0 )
			continue;

		clip.tracks.remove ( found );
		dropped++;

	}

	if ( dropped == 0 ) {

		out.message = stock::text ( "nothing was keyed there" );

		return false;

	}

	motioning_tidy ( edit );

	if ( !motioning_store ( at, edit, "Reset joint keys", out ) )
		return false;

	out.message = stock::writer ( ).add ( "reset " ).number ( dropped ).add ( dropped == 1 ? " track" : " tracks" ).take ( );

	return true;

}

bool workshop::motioning_clip_create ( action_context& at, const action_values& given, action_result& out ) {

	motion_edit edit;
	animation::motion_clip made;
	const char* name = given.get ( "name" );
	const char* from = given.get ( "from" );
	bool copies = from && from [ 0 ];

	if ( !motioning_open ( at, given, edit, out ) )
		return false;

	int32_t source = copies ? animation::shelf_clip_find ( *edit.model, from ) : -1;

	if ( animation::shelf_clip_find ( *edit.model, name ) >= 0 || ( copies && source < 0 ) ) {

		out.message = copies && source < 0 ? stock::writer ( ).add ( "the model has no clip named " ).add ( from ).take ( ) : stock::writer ( ).add ( "the model already has a clip named " ).add ( name ).take ( );

		return false;

	}

	made.name = stock::text ( name );
	made.length = static_cast < float > ( rigging_number ( given, "length", source >= 0 ? static_cast < double > ( edit.model->clips [ source ].length ) : 1.0 ) );

	const char* start = given.get ( "start" );
	bool cuts = start && start [ 0 ];

	if ( cuts && !motioning_clip_cut ( edit, from, source, given, made, out ) )
		return false;

	for ( int32_t c = 0; !cuts && source >= 0 && c < edit.model->clips [ source ].channels.count ( ); c++ ) {

		const models::model_clip& copied = edit.model->clips [ source ];
		const models::model_channel& channel = copied.channels [ c ];
		animation::motion_track track;

		if ( channel.path == MODEL_WEIGHTS || channel.node < 0 || channel.node >= edit.model->bones.joints.count ( ) )
			continue;

		int32_t record = animation::motions_clip_find ( edit.set, from );
		const char* joint = edit.model->bones.joints [ channel.node ].name.get ( );
		int32_t edited = record >= 0 ? animation::motions_track_find ( edit.set.clips [ record ], joint, channel.path ) : -1;

		if ( edited >= 0 )
			track = edit.set.clips [ record ].tracks [ edited ];
		else
			animation::motions_track_copy ( copied, channel.node, channel.path, edit.model->bones, MOTIONS_SAME, track );

		while ( track.keys.count ( ) > 1 && track.keys.back ( ).time > made.length )
			track.keys.pop ( );

		if ( animation::motions_track_find ( made, joint, channel.path ) < 0 )
			made.tracks.push ( stock::move ( track ) );

	}

	edit.name = made.name;
	edit.set.clips.push ( stock::move ( made ) );

	if ( !motioning_store ( at, edit, "Create joint clip", out ) )
		return false;

	out.message = stock::writer ( ).add ( "made the clip " ).add ( name ).take ( );

	return true;

}

bool workshop::motioning_clip_cut ( const motion_edit& edit, const char* from, int32_t source, const action_values& given, animation::motion_clip& made, action_result& out ) {

	int32_t record = animation::motions_clip_find ( edit.set, from );
	bool again = record >= 0 && !edit.set.clips [ record ].of.empty ( );
	float start = static_cast < float > ( rigging_number ( given, "start", 0.0 ) );

	if ( source < 0 || ( source >= edit.model->clips_own && !again ) ) {

		out.message = stock::text ( source < 0 ? "a cut needs from, the clip it is cut out of" : "only a clip that comes with the model can be cut" );

		return false;

	}

	float left = edit.model->clips [ source ].length - start;
	const char* length = given.get ( "length" );

	if ( !( left > 0.001f ) ) {

		out.message = stock::writer ( ).add ( from ).add ( " is over at " ).fixed ( edit.model->clips [ source ].length, 2 ).add ( " s" ).take ( );

		return false;

	}

	made.of = again ? edit.set.clips [ record ].of : stock::text ( from );
	made.start = again ? edit.set.clips [ record ].start + start : start;
	made.length = length && length [ 0 ] ? made.length : left;

	return true;

}

bool workshop::motioning_clip_length ( action_context& at, const action_values& given, action_result& out ) {

	motion_edit edit;

	if ( !motioning_clip ( at, given, edit, out ) )
		return false;

	animation::motion_clip& clip = motioning_record ( edit );
	const char* start = given.get ( "start" );

	if ( start && start [ 0 ] && clip.of.empty ( ) ) {

		out.message = stock::writer ( ).add ( edit.name ).add ( " is not cut from another clip, so it has no start to move" ).take ( );

		return false;

	}

	clip.start = static_cast < float > ( rigging_number ( given, "start", static_cast < double > ( clip.start ) ) );
	clip.length = static_cast < float > ( rigging_number ( given, "length", static_cast < double > ( clip.length ) ) );

	for ( const animation::motion_track& track : clip.tracks ) {

		if ( track.keys.back ( ).time <= clip.length )
			continue;

		out.message = stock::writer ( ).add ( track.joint ).add ( " has a key at " ).fixed ( track.keys.back ( ).time, 2 ).add ( " s, past that end" ).take ( );

		return false;

	}

	out.message = stock::writer ( ).add ( edit.name ).add ( " is " ).real ( static_cast < double > ( clip.length ) ).add ( " s long" ).take ( );

	stock::text said = out.message;

	motioning_tidy ( edit );

	if ( !motioning_store ( at, edit, "Set joint clip length", out ) )
		return false;

	out.message = said;

	return true;

}

bool workshop::motioning_clip_rename ( action_context& at, const action_values& given, action_result& out ) {

	motion_edit edit;
	const char* name = given.get ( "name" );

	if ( !motioning_clip ( at, given, edit, out ) )
		return false;

	int32_t found = animation::motions_clip_find ( edit.set, edit.name.get ( ) );
	int32_t other = animation::shelf_clip_find ( *edit.model, name );

	if ( found < 0 || edit.source < edit.model->clips_own || !name [ 0 ] || ( other >= 0 && other != edit.source ) ) {

		out.message = other >= 0 && other != edit.source ? stock::writer ( ).add ( "the model already has a clip named " ).add ( name ).take ( ) : !name [ 0 ] ? stock::text ( "a clip needs a name" ) : stock::writer ( ).add ( edit.name ).add ( " comes with the model and keeps its name" ).take ( );

		return false;

	}

	bool shown = at.animation && at.animation->figure.id == edit.id && at.animation->figure.clip == edit.name;

	edit.set.clips [ found ].name = stock::text ( name );

	if ( !motioning_store ( at, edit, "Rename joint clip", out ) )
		return false;

	if ( shown ) {

		at.animation->figure.clip = stock::text ( name );
		motioning_show ( at, edit );

	}

	out.message = stock::writer ( ).add ( edit.name ).add ( " is now " ).add ( name ).take ( );

	return true;

}

bool workshop::motioning_clip_delete ( action_context& at, const action_values& given, action_result& out ) {

	motion_edit edit;

	if ( !motioning_clip ( at, given, edit, out ) )
		return false;

	int32_t found = animation::motions_clip_find ( edit.set, edit.name.get ( ) );
	bool own = edit.source < edit.model->clips_own;

	if ( found < 0 ) {

		out.message = stock::writer ( ).add ( edit.name ).add ( " comes with the model and has no changes to drop" ).take ( );

		return false;

	}

	edit.set.clips.remove ( found );

	if ( !motioning_store ( at, edit, "Delete joint clip", out ) )
		return false;

	out.message = stock::writer ( ).add ( edit.name ).add ( own ? " is as the model has it again" : " is deleted" ).take ( );

	return true;

}