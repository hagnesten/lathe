#include "animation/skeletal/motions/motions.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool animation::motions_read ( const char* letters, int32_t size, motion_set& out, stock::text& why ) {

	stock::json_document json;

	out.clips.clear ( );

	if ( !stock::json_read ( letters, size, json ) || stock::json_kind_of ( json, 0 ) != stock::json_kind::OBJECT ) {

		why = stock::text ( "the clip file is not a JSON object" );

		return false;

	}

	int32_t clips = stock::json_member ( json, 0, "clips" );

	for ( int32_t c = 0; stock::json_item ( json, clips, c ) >= 0; c++ ) {

		motion_clip made;

		if ( !motions_read_clip ( json, stock::json_item ( json, clips, c ), made, why ) )
			return false;

		out.clips.push ( stock::move ( made ) );

	}

	return motions_check ( out, why );

}

bool animation::motions_read_clip ( const stock::json_document& json, int32_t node, motion_clip& out, stock::text& why ) {

	const char* name = stock::json_text_of ( json, stock::json_member ( json, node, "name" ) );
	const char* of = stock::json_text_of ( json, stock::json_member ( json, node, "of" ) );
	int32_t tracks = stock::json_member ( json, node, "tracks" );

	out.name = stock::text ( name ? name : "" );
	out.of = stock::text ( of ? of : "" );
	out.start = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "start" ), 0.0 ) );
	out.length = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "length" ), 1.0 ) );

	for ( int32_t t = 0; stock::json_item ( json, tracks, t ) >= 0; t++ ) {

		motion_track made;

		if ( !motions_read_track ( json, stock::json_item ( json, tracks, t ), out.name, made, why ) )
			return false;

		out.tracks.push ( stock::move ( made ) );

	}

	return true;

}

bool animation::motions_read_track ( const stock::json_document& json, int32_t node, const stock::text& clip, motion_track& out, stock::text& why ) {

	const char* joint = stock::json_text_of ( json, stock::json_member ( json, node, "joint" ) );
	const char* channel = stock::json_text_of ( json, stock::json_member ( json, node, "channel" ) );
	int32_t keys = stock::json_member ( json, node, "keys" );

	out.joint = stock::text ( joint ? joint : "" );
	out.channel = motions_channel_find ( channel ? channel : "" );

	if ( out.joint.empty ( ) || out.channel < 0 ) {

		why = stock::writer ( ).add ( "clip " ).add ( clip ).add ( out.joint.empty ( ) ? " has a track without a joint" : " has a track whose channel is not move, turn or size" ).take ( );

		return false;

	}

	for ( int32_t k = 0; stock::json_item ( json, keys, k ) >= 0; k++ ) {

		motion_key made;

		if ( !motions_read_key ( json, stock::json_item ( json, keys, k ), out.channel, made ) ) {

			why = stock::writer ( ).add ( "key " ).number ( k ).add ( " of " ).add ( out.joint ).add ( " in clip " ).add ( clip ).add ( " has no value of " ).number ( motions_parts ( out.channel ) ).add ( " numbers, or a curve that is not linear, step, bezier or smooth" ).take ( );

			return false;

		}

		out.keys.push ( made );

	}

	return true;

}

bool animation::motions_read_key ( const stock::json_document& json, int32_t node, int32_t channel, motion_key& out ) {

	const char* curve = stock::json_text_of ( json, stock::json_member ( json, node, "curve" ) );
	int32_t value = stock::json_member ( json, node, "value" );
	int32_t handles = stock::json_member ( json, node, "handles" );
	int32_t parts = motions_parts ( channel );

	out.time = static_cast < float > ( stock::json_number_of ( json, stock::json_member ( json, node, "time" ), 0.0 ) );

	for ( int32_t p = 0; p < parts; p++ ) {

		if ( stock::json_item ( json, value, p ) < 0 )
			return false;

		out.value [ p ] = static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, value, p ), 0.0 ) );

	}

	for ( int32_t h = 0; h < 4; h++ )
		out.handles [ h ] = static_cast < float > ( stock::json_number_of ( json, stock::json_item ( json, handles, h ), static_cast < double > ( out.handles [ h ] ) ) );

	return motions_curve_find ( curve ? curve : "linear", out.curve );

}

bool animation::motions_check ( const motion_set& made, stock::text& why ) {

	if ( made.clips.count ( ) > MOTIONS_CLIPS_MOST ) {

		why = stock::writer ( ).add ( "a clip file holds at most " ).number ( MOTIONS_CLIPS_MOST ).add ( " clips" ).take ( );

		return false;

	}

	for ( int32_t c = 0; c < made.clips.count ( ); c++ ) {

		const motion_clip& clip = made.clips [ c ];
		bool named = !clip.name.empty ( ) && motions_clip_find ( made, clip.name.get ( ) ) == c;

		if ( !named || !( clip.length > 0.0f ) || clip.length > MOTIONS_LENGTH_MOST || clip.tracks.count ( ) > MOTIONS_TRACKS_MOST ) {

			why = stock::writer ( ).add ( "clip " ).add ( clip.name ).add ( clip.name.empty ( ) ? "has no name" : !named ? " is there twice" : clip.tracks.count ( ) > MOTIONS_TRACKS_MOST ? " has too many tracks" : " is not longer than 0 and at most 3600 seconds" ).take ( );

			return false;

		}

		if ( !( clip.start >= 0.0f ) || clip.start > MOTIONS_LENGTH_MOST ) {

			why = stock::writer ( ).add ( "clip " ).add ( clip.name ).add ( " starts before 0 or past 3600 seconds of the clip it is cut from" ).take ( );

			return false;

		}

		for ( int32_t t = 0; t < clip.tracks.count ( ); t++ ) {

			const motion_track& track = clip.tracks [ t ];
			bool once = motions_track_find ( clip, track.joint.get ( ), track.channel ) == t;

			if ( !once || !motions_check_track ( track, clip.length ) ) {

				why = stock::writer ( ).add ( "the " ).add ( motions_channel_name ( track.channel ) ).add ( " track of " ).add ( track.joint ).add ( " in clip " ).add ( clip.name ).add ( once ? " has no keys, too many, or one out of order, past the clip's end or holding what is not a number" : " is there twice" ).take ( );

				return false;

			}

		}

	}

	return true;

}

bool animation::motions_check_track ( const motion_track& track, float length ) {

	bool fine = !track.keys.empty ( ) && track.keys.count ( ) <= MOTIONS_KEYS_MOST;

	for ( int32_t k = 0; fine && k < track.keys.count ( ); k++ ) {

		const motion_key& key = track.keys [ k ];
		float size = 0.0f;

		fine = key.time >= 0.0f && key.time <= length && ( k == 0 || key.time - track.keys [ k - 1 ].time >= MOTIONS_SAME );

		for ( int32_t p = 0; p < 4; p++ ) {

			fine = fine && stock::is_finite ( key.value [ p ] ) && stock::is_finite ( key.handles [ p ] );
			size += key.value [ p ] * key.value [ p ];

		}

		fine = fine && key.handles [ 0 ] >= 0.0f && key.handles [ 0 ] <= 1.0f && key.handles [ 2 ] >= 0.0f && key.handles [ 2 ] <= 1.0f;
		fine = fine && ( track.channel != MODEL_TURN || size > 0.0f );

	}

	return fine;

}

void animation::motions_write ( const motion_set& from, stock::text& out ) {

	stock::json_writer to;

	stock::json_begin_object ( to );
	stock::json_key ( to, "clips" );
	stock::json_begin_list ( to );

	for ( const motion_clip& clip : from.clips ) {

		stock::json_begin_object ( to );
		stock::json_key ( to, "name" );
		stock::json_write_text ( to, clip.name.get ( ) );

		if ( !clip.of.empty ( ) ) {

			stock::json_key ( to, "of" );
			stock::json_write_text ( to, clip.of.get ( ) );
			stock::json_key ( to, "start" );
			stock::json_write_number ( to, clip.start );

		}

		stock::json_key ( to, "length" );
		stock::json_write_number ( to, clip.length );
		stock::json_key ( to, "tracks" );
		stock::json_begin_list ( to );

		for ( const motion_track& track : clip.tracks ) {

			stock::json_begin_object ( to );
			stock::json_key ( to, "joint" );
			stock::json_write_text ( to, track.joint.get ( ) );
			stock::json_key ( to, "channel" );
			stock::json_write_text ( to, motions_channel_name ( track.channel ) );
			stock::json_key ( to, "keys" );
			stock::json_begin_list ( to );

			for ( const motion_key& key : track.keys )
				motions_write_key ( to, key, track.channel );

			stock::json_end ( to );
			stock::json_end ( to );

		}

		stock::json_end ( to );
		stock::json_end ( to );

	}

	stock::json_end ( to );
	stock::json_end ( to );
	out = to.out.take ( );

}

void animation::motions_write_key ( stock::json_writer& to, const motion_key& key, int32_t channel ) {

	stock::json_begin_object ( to );
	stock::json_key ( to, "time" );
	stock::json_write_number ( to, key.time );
	stock::json_key ( to, "value" );
	stock::json_begin_list ( to );

	for ( int32_t p = 0; p < motions_parts ( channel ); p++ )
		stock::json_write_number ( to, key.value [ p ] );

	stock::json_end ( to );

	if ( key.curve != CLIPS_LINEAR ) {

		stock::json_key ( to, "curve" );
		stock::json_write_text ( to, motions_curve_name ( key.curve ) );

	}

	if ( key.curve == CLIPS_BEZIER ) {

		stock::json_key ( to, "handles" );
		stock::json_begin_list ( to );

		for ( float handle : key.handles )
			stock::json_write_number ( to, handle );

		stock::json_end ( to );

	}

	stock::json_end ( to );

}

const char* animation::motions_channel_name ( int32_t channel ) {

	return channel == MODEL_MOVE ? "move" : channel == MODEL_TURN ? "turn" : "size";

}

int32_t animation::motions_channel_find ( const char* name ) {

	for ( int32_t c = 0; c < MOTIONS_CHANNELS; c++ )
		if ( stock::equal ( motions_channel_name ( c ), name ) )
			return c;

	return -1;

}

const char* animation::motions_curve_name ( uint32_t curve ) {

	return curve == CLIPS_STEP ? "step" : curve == CLIPS_BEZIER ? "bezier" : curve == MOTIONS_SMOOTH ? "smooth" : "linear";

}

bool animation::motions_curve_find ( const char* name, uint32_t& out ) {

	for ( uint32_t c = 0; c < MOTIONS_CURVES; c++ ) {

		if ( !stock::equal ( motions_curve_name ( c ), name ) )
			continue;

		out = c;

		return true;

	}

	return false;

}

int32_t animation::motions_parts ( int32_t channel ) {

	return channel == MODEL_TURN ? 4 : 3;

}

int32_t animation::motions_clip_find ( const motion_set& in, const char* name ) {

	for ( int32_t i = 0; name && i < in.clips.count ( ); i++ )
		if ( in.clips [ i ].name == name )
			return i;

	return -1;

}

int32_t animation::motions_track_find ( const motion_clip& in, const char* joint, int32_t channel ) {

	for ( int32_t i = 0; joint && i < in.tracks.count ( ); i++ )
		if ( in.tracks [ i ].channel == channel && in.tracks [ i ].joint == joint )
			return i;

	return -1;

}

int32_t animation::motions_key_find ( const motion_track& in, float time ) {

	for ( int32_t i = 0; i < in.keys.count ( ); i++ )
		if ( stock::abs ( in.keys [ i ].time - time ) < MOTIONS_SAME )
			return i;

	return -1;

}

int32_t animation::motions_key_put ( motion_track& into, const motion_key& key ) {

	int32_t found = motions_key_find ( into, key.time );

	if ( found >= 0 ) {

		into.keys [ found ] = key;

		return found;

	}

	int32_t at = 0;

	while ( at < into.keys.count ( ) && into.keys [ at ].time < key.time )
		at++;

	into.keys.insert ( at, key );

	return at;

}

void animation::motions_unit ( float* value, const float* beside ) {

	float size = 0.0f;
	float along = 0.0f;

	for ( int32_t p = 0; p < 4; p++ ) {

		size += value [ p ] * value [ p ];
		along += beside ? value [ p ] * beside [ p ] : 0.0f;

	}

	float scale = size > 0.0f ? ( along < 0.0f ? -1.0f : 1.0f ) / stock::sqrt ( size ) : 0.0f;

	for ( int32_t p = 0; p < 4; p++ )
		value [ p ] *= scale;

}

void animation::motions_slope ( const motion_track& on, int32_t key, float* out ) {

	int32_t parts = motions_parts ( on.channel );
	const motion_key& now = on.keys [ key ];

	for ( int32_t p = 0; p < 4; p++ )
		out [ p ] = 0.0f;

	if ( key == 0 || key + 1 >= on.keys.count ( ) )
		return;

	float before [ 4 ] = { };
	float after [ 4 ] = { };
	float span = on.keys [ key + 1 ].time - on.keys [ key - 1 ].time;

	for ( int32_t p = 0; p < parts; p++ ) {

		before [ p ] = on.keys [ key - 1 ].value [ p ];
		after [ p ] = on.keys [ key + 1 ].value [ p ];

	}

	if ( on.channel == MODEL_TURN ) {

		motions_unit ( before, now.value );
		motions_unit ( after, now.value );

	}

	for ( int32_t p = 0; p < parts; p++ )
		if ( ( now.value [ p ] - before [ p ] ) * ( after [ p ] - now.value [ p ] ) > 0.0f )
			out [ p ] = ( after [ p ] - before [ p ] ) / span;

}

int32_t animation::motions_key_before ( const motion_track& in, float time ) {

	int32_t low = 0;
	int32_t high = in.keys.count ( );

	while ( high - low > 1 ) {

		int32_t middle = ( low + high ) / 2;

		if ( in.keys [ middle ].time <= time )
			low = middle;
		else
			high = middle;

	}

	return low;

}

void animation::motions_sample ( const motion_track& on, float time, float* out ) {

	motions_between ( on, motions_key_before ( on, time ), time, out );

}

void animation::motions_between ( const motion_track& on, int32_t at, float time, float* out ) {

	int32_t parts = motions_parts ( on.channel );
	const motion_key& from = on.keys [ at ];

	for ( int32_t p = 0; p < parts; p++ )
		out [ p ] = from.value [ p ];

	if ( at + 1 >= on.keys.count ( ) || time <= from.time || from.curve == CLIPS_STEP )
		return;

	const motion_key& to = on.keys [ at + 1 ];
	float span = to.time - from.time;
	float share = ( time - from.time ) / span;

	if ( from.curve != MOTIONS_SMOOTH ) {

		clip_key pace;

		pace.curve = from.curve;

		for ( int32_t h = 0; h < 4; h++ )
			pace.handles [ h ] = from.handles [ h ];

		share = clips_curve ( pace, share );

		for ( int32_t p = 0; p < parts; p++ )
			out [ p ] = from.value [ p ] + ( to.value [ p ] - from.value [ p ] ) * share;

		if ( on.channel != MODEL_TURN )
			return;

		stock::quaternion turned = stock::slerp ( { from.value [ 0 ], from.value [ 1 ], from.value [ 2 ], from.value [ 3 ] }, { to.value [ 0 ], to.value [ 1 ], to.value [ 2 ], to.value [ 3 ] }, share );

		out [ 0 ] = turned.x;
		out [ 1 ] = turned.y;
		out [ 2 ] = turned.z;
		out [ 3 ] = turned.w;

		return;

	}

	float leave [ 4 ] = { };
	float reach [ 4 ] = { };
	float goal [ 4 ] = { to.value [ 0 ], to.value [ 1 ], to.value [ 2 ], to.value [ 3 ] };
	float squared = share * share;
	float cubed = squared * share;
	float flip = 1.0f;

	motions_slope ( on, at, leave );
	motions_slope ( on, at + 1, reach );

	if ( on.channel == MODEL_TURN ) {

		float along = 0.0f;

		for ( int32_t p = 0; p < 4; p++ )
			along += from.value [ p ] * goal [ p ];

		flip = along < 0.0f ? -1.0f : 1.0f;

	}

	for ( int32_t p = 0; p < parts; p++ )
		out [ p ] = ( 2.0f * cubed - 3.0f * squared + 1.0f ) * from.value [ p ] + ( cubed - 2.0f * squared + share ) * span * leave [ p ] + ( 3.0f * squared - 2.0f * cubed ) * goal [ p ] * flip + ( cubed - squared ) * span * reach [ p ] * flip;

	if ( on.channel == MODEL_TURN )
		motions_unit ( out, nullptr );

}

void animation::motions_channel ( const motion_track& from, int32_t joint, models::model_channel& out ) {

	int32_t parts = motions_parts ( from.channel );
	bool steps = true;

	for ( const motion_key& key : from.keys )
		steps = steps && key.curve == CLIPS_STEP;

	out.node = joint;
	out.path = from.channel;
	out.blend = steps ? MODEL_STEP : MODEL_LINEAR;
	out.parts = parts;
	out.times.clear ( );
	out.values.clear ( );

	for ( int32_t k = 0; k < from.keys.count ( ); k++ ) {

		const motion_key& key = from.keys [ k ];
		bool bends = key.curve == CLIPS_BEZIER || key.curve == MOTIONS_SMOOTH;
		bool holds = key.curve == CLIPS_STEP && !steps;
		float span = k + 1 < from.keys.count ( ) ? from.keys [ k + 1 ].time - key.time : 0.0f;
		int32_t pieces = span <= 0.0f ? 1 : bends ? static_cast < int32_t > ( stock::ceil ( span * MOTIONS_SAMPLES ) ) : holds ? 2 : 1;

		for ( int32_t i = 0; i < pieces; i++ ) {

			float value [ 4 ] = { };
			float time = i == 0 ? key.time : holds ? key.time + span - MOTIONS_STEP_GAP : key.time + span * static_cast < float > ( i ) / static_cast < float > ( pieces );

			motions_between ( from, k, time, value );

			if ( from.channel == MODEL_TURN )
				motions_unit ( value, nullptr );

			out.times.push ( time );
			out.values.add ( value, parts );

		}

	}

}

void animation::motions_lay ( const motion_clip& from, const skeleton& bones, models::model_clip& into ) {

	into.name = from.name;
	into.length = from.length;

	for ( const motion_track& track : from.tracks ) {

		int32_t joint = skeletons_find ( bones, track.joint.get ( ) );
		models::model_channel made;
		models::model_channel* over = nullptr;

		if ( joint < 0 )
			continue;

		motions_channel ( track, joint, made );

		for ( models::model_channel& one : into.channels )
			if ( one.node == joint && one.path == track.channel )
				over = &one;

		if ( over )
			*over = stock::move ( made );
		else
			into.channels.push ( stock::move ( made ) );

	}

}

void animation::motions_cut ( const models::model_clip& from, float start, float length, models::model_clip& out ) {

	out.length = length;
	out.channels.clear ( );

	for ( const models::model_channel& one : from.channels ) {

		models::model_channel made;

		motions_cut_channel ( one, start, length, made );

		if ( !made.times.empty ( ) )
			out.channels.push ( stock::move ( made ) );

	}

}

void animation::motions_cut_channel ( const models::model_channel& from, float start, float length, models::model_channel& out ) {

	models::model_channel whole;
	int32_t parts = models::model_channel_parts ( from );
	float value [ MODEL_MORPHS_MOST ] = { };

	whole.node = from.node;
	whole.path = from.path;
	whole.parts = from.parts;
	whole.blend = from.blend == MODEL_CUBIC ? MODEL_LINEAR : from.blend;

	if ( parts <= 0 || parts > MODEL_MORPHS_MOST )
		return;

	if ( from.blend == MODEL_CUBIC ) {

		packing_dense ( from, MOTIONS_SAME, whole.times, whole.values );

	} else {

		whole.times = from.times;
		whole.values = from.values;

	}

	if ( whole.times.empty ( ) || whole.values.count ( ) < whole.times.count ( ) * parts )
		return;

	out.node = whole.node;
	out.path = whole.path;
	out.parts = whole.parts;
	out.blend = whole.blend;
	models::model_sample ( whole, start, value );
	out.times.push ( 0.0f );
	out.values.add ( value, parts );

	for ( int32_t k = 0; k < whole.times.count ( ); k++ ) {

		float time = whole.times [ k ] - start;

		if ( time < MOTIONS_SAME || time > length - MOTIONS_SAME )
			continue;

		out.times.push ( time );
		out.values.add ( whole.values.data ( ) + k * parts, parts );

	}

	models::model_sample ( whole, start + length, value );
	out.times.push ( length );
	out.values.add ( value, parts );

}

void animation::motions_apply ( const motion_set& from, const skeleton& bones, stock::list < models::model_clip >& into ) {

	stock::list < models::model_clip > cuts;

	for ( const motion_clip& clip : from.clips ) {

		models::model_clip& cut = cuts.emplace ( );

		for ( int32_t i = 0; !clip.of.empty ( ) && i < into.count ( ); i++ )
			if ( into [ i ].name == clip.of )
				motions_cut ( into [ i ], clip.start, clip.length, cut );

	}

	for ( int32_t c = 0; c < from.clips.count ( ); c++ ) {

		const motion_clip& clip = from.clips [ c ];
		int32_t found = -1;

		for ( int32_t i = 0; found < 0 && i < into.count ( ); i++ )
			if ( into [ i ].name == clip.name )
				found = i;

		if ( found < 0 ) {

			found = into.count ( );
			into.push ( models::model_clip ( ) );

		}

		if ( !clip.of.empty ( ) )
			into [ found ].channels = stock::move ( cuts [ c ].channels );

		motions_lay ( clip, bones, into [ found ] );

	}

}

const models::model_channel* animation::motions_channel_of ( const models::model_clip& in, int32_t joint, int32_t channel ) {

	for ( const models::model_channel& one : in.channels )
		if ( one.node == joint && one.path == channel )
			return &one;

	return nullptr;

}

void animation::motions_value ( const models::model_clip* in, const skeleton& bones, int32_t joint, int32_t channel, float time, float* out ) {

	const stock::transform& rest = bones.joints [ joint ].rest;
	const models::model_channel* source = in ? motions_channel_of ( *in, joint, channel ) : nullptr;
	stock::vector3 plain = channel == MODEL_MOVE ? rest.position : rest.scale;

	out [ 0 ] = channel == MODEL_TURN ? rest.rotation.x : plain.x;
	out [ 1 ] = channel == MODEL_TURN ? rest.rotation.y : plain.y;
	out [ 2 ] = channel == MODEL_TURN ? rest.rotation.z : plain.z;
	out [ 3 ] = channel == MODEL_TURN ? rest.rotation.w : 0.0f;

	if ( source )
		models::model_sample ( *source, time, out );

}

void animation::motions_track_copy ( const models::model_clip& from, int32_t joint, int32_t channel, const skeleton& bones, float tolerance, motion_track& out ) {

	const models::model_channel* source = motions_channel_of ( from, joint, channel );
	int32_t parts = motions_parts ( channel );
	stock::list < float > times;
	stock::list < float > values;
	motion_key made;

	out.joint = bones.joints [ joint ].name;
	out.channel = channel;
	out.keys.clear ( );

	if ( source && source->blend == MODEL_CUBIC ) {

		packing_dense ( *source, tolerance, times, values );

	} else if ( source ) {

		times = source->times;
		values = source->values;

	}

	made.curve = source && source->blend == MODEL_STEP ? CLIPS_STEP : CLIPS_LINEAR;

	for ( int32_t k = 0; k < times.count ( ) && ( k + 1 ) * parts <= values.count ( ); k++ ) {

		made.time = stock::clamp ( times [ k ], 0.0f, from.length );

		if ( !out.keys.empty ( ) && made.time - out.keys.back ( ).time < MOTIONS_SAME )
			continue;

		for ( int32_t p = 0; p < parts; p++ )
			made.value [ p ] = values [ k * parts + p ];

		if ( channel == MODEL_TURN )
			motions_unit ( made.value, nullptr );

		out.keys.push ( made );

	}

	if ( !out.keys.empty ( ) )
		return;

	made.time = 0.0f;
	motions_value ( nullptr, bones, joint, channel, 0.0f, made.value );
	out.keys.push ( made );

}

int32_t animation::motions_thin ( motion_track& on, float tolerance ) {

	stock::list < motion_key > kept;
	int32_t count = on.keys.count ( );

	for ( int32_t first = 0; first < count; ) {

		int32_t last = first;

		while ( last + 1 < count && on.keys [ last ].curve == CLIPS_LINEAR )
			last++;

		motions_thin_stretch ( on, first, last, tolerance, kept );
		first = stock::max ( last, first + 1 );

		if ( last == count - 1 )
			break;

	}

	int32_t dropped = count - kept.count ( );

	on.keys = stock::move ( kept );

	return dropped;

}

void animation::motions_thin_stretch ( const motion_track& on, int32_t first, int32_t last, float tolerance, stock::list < motion_key >& kept ) {

	int32_t parts = motions_parts ( on.channel );
	bool ends = last == on.keys.count ( ) - 1;
	models::model_channel line;
	stock::list < int32_t > places;

	line.path = on.channel;
	line.parts = parts;

	for ( int32_t k = first; k <= last; k++ ) {

		line.times.push ( on.keys [ k ].time );

		for ( int32_t p = 0; p < parts; p++ )
			line.values.push ( on.keys [ k ].value [ p ] );

	}

	packing_reduce ( line, MODEL_LINEAR, tolerance, line.times, line.values, places );

	if ( last > first && places.count ( ) == 1 && !( first == 0 && ends ) )
		places.push ( last - first );

	for ( int32_t place : places )
		if ( ends || first + place < last || last == first )
			kept.push ( on.keys [ first + place ] );

}