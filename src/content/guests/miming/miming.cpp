#include "content/guests/miming/miming.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/paths/paths.h"

void content::miming_clip ( const sheet& from, int32_t node, guest_tally& tally, guest_clip& out ) {

	int32_t settings = sheets_child ( from, node, "m_AnimationClipSettings" );
	int32_t events = sheets_child ( from, node, "m_Events" );
	float start = static_cast < float > ( sheets_real ( from, sheets_child ( from, settings, "m_StartTime" ), 0.0 ) );
	float stop = static_cast < float > ( sheets_real ( from, sheets_child ( from, settings, "m_StopTime" ), 0.0 ) );
	stock::list < mime_curve > curves;

	out.plain = sheets_text ( from, sheets_child ( from, node, "m_Name" ) );
	out.loop = sheets_whole ( from, sheets_child ( from, settings, "m_LoopTime" ), 0 ) != 0;
	miming_list ( from, sheets_child ( from, node, "m_RotationCurves" ), mime_kind::TURN, tally, curves );
	miming_list ( from, sheets_child ( from, node, "m_EulerCurves" ), mime_kind::ANGLES, tally, curves );
	miming_list ( from, sheets_child ( from, node, "m_PositionCurves" ), mime_kind::MOVE, tally, curves );
	miming_list ( from, sheets_child ( from, node, "m_ScaleCurves" ), mime_kind::SIZE, tally, curves );
	miming_floats ( from, sheets_child ( from, node, "m_FloatCurves" ), tally );

	if ( sheets_count ( from, sheets_child ( from, node, "m_CompressedRotationCurves" ) ) > 0 )
		turning_left ( tally, stock::text ( "packed turns in clips" ) );

	if ( !( stop > start ) )
		for ( const mime_curve& one : curves )
			stop = stock::max ( stop, one.keys.back ( ).time );

	start = stock::clamp ( start, 0.0f, MIMING_LONGEST );
	out.length = stock::clamp ( stop - start, MIMING_SHORTEST, MIMING_LONGEST );

	for ( const mime_curve& one : curves ) {

		animation::motion_track made;

		miming_track ( one, start, out.length, made );

		if ( !made.keys.empty ( ) )
			out.tracks.push ( stock::move ( made ) );

	}

	for ( int32_t at = events < 0 ? SHEETS_NONE : from.nodes [ events ].first; at >= 0 && out.cues.count ( ) < ACTING_CUES_MOST; at = from.nodes [ at ].next ) {

		guest_cue& cue = out.cues.emplace ( );

		cue.time = stock::clamp ( static_cast < float > ( sheets_real ( from, sheets_child ( from, at, "time" ), 0.0 ) ) - start, 0.0f, out.length );
		cue.name = sheets_text ( from, sheets_child ( from, at, "functionName" ) );

	}

}

void content::miming_list ( const sheet& from, int32_t list, mime_kind kind, guest_tally& tally, stock::list < mime_curve >& out ) {

	for ( int32_t at = list < 0 ? SHEETS_NONE : from.nodes [ list ].first; at >= 0; at = from.nodes [ at ].next ) {

		mime_curve made;
		stock::text path = sheets_text ( from, sheets_child ( from, at, "path" ) );

		if ( path.empty ( ) || out.count ( ) >= MIMING_CURVES_MOST ) {

			turning_left ( tally, stock::text ( path.empty ( ) ? "moves of the whole object in clips" : "joints past the most a clip takes" ) );
			continue;

		}

		made.kind = kind;
		made.joint = stock::path_name ( path );

		if ( miming_curve ( from, sheets_under ( from, at, "curve", "m_Curve" ), made ) )
			out.push ( stock::move ( made ) );

	}

}

bool content::miming_curve ( const sheet& from, int32_t node, mime_curve& out ) {

	const char* parts [ 4 ] = { "x", "y", "z", "w" };

	for ( int32_t at = node < 0 ? SHEETS_NONE : from.nodes [ node ].first; at >= 0 && out.keys.count ( ) < MIMING_KEYS_MOST; at = from.nodes [ at ].next ) {

		mime_key made;
		int32_t value = sheets_child ( from, at, "value" );

		made.time = static_cast < float > ( sheets_real ( from, sheets_child ( from, at, "time" ), 0.0 ) );

		for ( int32_t p = 0; p < 4; p++ ) {

			made.value [ p ] = static_cast < float > ( sheets_real ( from, sheets_child ( from, value, parts [ p ] ), p == 3 ? 1.0 : 0.0 ) );
			made.in [ p ] = miming_slope ( from, at, "inSlope", parts [ p ], made.held [ p ] );
			made.out [ p ] = miming_slope ( from, at, "outSlope", parts [ p ], made.held [ p ] );

		}

		if ( !out.keys.empty ( ) && !( made.time > out.keys.back ( ).time ) )
			continue;

		out.keys.push ( made );

	}

	return !out.keys.empty ( );

}

float content::miming_slope ( const sheet& from, int32_t node, const char* name, const char* part, bool& held ) {

	int32_t at = sheets_under ( from, node, name, part );

	held = held || ( name [ 0 ] == 'o' && sheets_text ( from, at ).find ( "nf" ) >= 0 );

	return static_cast < float > ( sheets_real ( from, at, 0.0 ) );

}

void content::miming_floats ( const sheet& from, int32_t list, guest_tally& tally ) {

	bool muscles = false;

	for ( int32_t at = list < 0 ? SHEETS_NONE : from.nodes [ list ].first; at >= 0; at = from.nodes [ at ].next ) {

		bool body = sheets_whole ( from, sheets_child ( from, at, "classID" ), 0 ) == MIMING_BODY;

		if ( !body )
			turning_left ( tally, stock::text ( sheets_text ( from, sheets_child ( from, at, "attribute" ) ).starts ( "blendShape." ) ? "face and shape curves in clips" : "curves of other values in clips" ) );

		muscles = muscles || body;

	}

	if ( muscles )
		turning_left ( tally, stock::text ( "clips made of Unity's muscles" ) );

}

void content::miming_track ( const mime_curve& from, float start, float length, animation::motion_track& out ) {

	float step = stock::max ( 1.0f / MOTIONS_SAMPLES, length / static_cast < float > ( MIMING_SAMPLES ) );
	int32_t steps = static_cast < int32_t > ( stock::ceil ( length / step ) );
	int32_t next = 0;

	out.joint = from.joint;
	out.channel = from.kind == mime_kind::MOVE ? MODEL_MOVE : from.kind == mime_kind::SIZE ? MODEL_SIZE : MODEL_TURN;

	while ( next < from.keys.count ( ) && from.keys [ next ].time - start < MOTIONS_SAME )
		next++;

	for ( int32_t i = 0; i <= steps; i++ ) {

		float until = stock::min ( static_cast < float > ( i ) * step, length );

		for ( bool more = true; more; ) {

			bool keyed = next < from.keys.count ( ) && from.keys [ next ].time - start <= until;
			float time = keyed ? from.keys [ next ].time - start : until;
			float drawn [ 4 ] = { };
			animation::motion_key made;

			more = keyed;
			next += keyed ? 1 : 0;

			if ( !out.keys.empty ( ) && time - out.keys.back ( ).time < MOTIONS_SAME )
				continue;

			int32_t before = miming_before ( from, start + time );
			const mime_key& near = from.keys [ before ];

			miming_sample ( from, start + time, drawn );
			miming_mirror ( from.kind, drawn, made.value );
			made.time = time;
			made.curve = near.held [ 0 ] || near.held [ 1 ] || near.held [ 2 ] || near.held [ 3 ] ? CLIPS_STEP : CLIPS_LINEAR;

			if ( out.channel == MODEL_TURN )
				animation::motions_unit ( made.value, out.keys.empty ( ) ? nullptr : out.keys.back ( ).value );

			if ( out.keys.count ( ) < MOTIONS_KEYS_MOST )
				out.keys.push ( made );

		}

	}

	animation::motions_thin ( out, MIMING_WITHIN );

}

int32_t content::miming_before ( const mime_curve& from, float time ) {

	int32_t low = 0;
	int32_t high = from.keys.count ( ) - 1;

	while ( low < high ) {

		int32_t middle = ( low + high + 1 ) / 2;

		if ( from.keys [ middle ].time <= time + MIMING_WITHIN )
			low = middle;
		else
			high = middle - 1;

	}

	return low;

}

void content::miming_sample ( const mime_curve& from, float time, float* out ) {

	int32_t at = miming_before ( from, time );
	const mime_key& a = from.keys [ at ];
	const mime_key& b = from.keys [ stock::min ( at + 1, from.keys.count ( ) - 1 ) ];
	float span = b.time - a.time;
	float t = span > 0.0f ? stock::clamp ( ( time - a.time ) / span, 0.0f, 1.0f ) : 0.0f;
	float t2 = t * t;
	float t3 = t2 * t;

	for ( int32_t p = 0; p < 4; p++ ) {

		float smooth = ( 2.0f * t3 - 3.0f * t2 + 1.0f ) * a.value [ p ] + ( t3 - 2.0f * t2 + t ) * span * a.out [ p ] + ( 3.0f * t2 - 2.0f * t3 ) * b.value [ p ] + ( t3 - t2 ) * span * b.in [ p ];

		out [ p ] = a.held [ p ] || !stock::is_finite ( smooth ) ? a.value [ p ] : smooth;

	}

}

void content::miming_mirror ( mime_kind kind, const float* in, float* out ) {

	stock::quaternion turn = { in [ 0 ], in [ 1 ], in [ 2 ], in [ 3 ] };

	if ( kind == mime_kind::MOVE || kind == mime_kind::SIZE ) {

		out [ 0 ] = kind == mime_kind::MOVE ? -in [ 0 ] : in [ 0 ];
		out [ 1 ] = in [ 1 ];
		out [ 2 ] = in [ 2 ];
		return;

	}

	if ( kind == mime_kind::ANGLES ) {

		stock::quaternion x = stock::axis_angle ( stock::vector3 { 1.0f, 0.0f, 0.0f }, stock::radians ( in [ 0 ] ) );
		stock::quaternion y = stock::axis_angle ( stock::vector3 { 0.0f, 1.0f, 0.0f }, stock::radians ( in [ 1 ] ) );
		stock::quaternion z = stock::axis_angle ( stock::vector3 { 0.0f, 0.0f, 1.0f }, stock::radians ( in [ 2 ] ) );

		turn = y * x * z;

	}

	if ( !( turn.x * turn.x + turn.y * turn.y + turn.z * turn.z + turn.w * turn.w > 0.000001f ) )
		turn = stock::quaternion ( );

	out [ 0 ] = turn.x;
	out [ 1 ] = -turn.y;
	out [ 2 ] = -turn.z;
	out [ 3 ] = turn.w;

}