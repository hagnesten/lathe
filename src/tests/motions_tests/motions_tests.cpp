#include "tests/motions_tests/motions_tests.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/writer/writer.h"

void tests::motions_turn ( float degrees, float time, uint32_t curve, animation::motion_key& out ) {

	stock::quaternion turned = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, stock::radians ( degrees ) );

	out.time = time;
	out.curve = curve;
	out.value [ 0 ] = turned.x;
	out.value [ 1 ] = turned.y;
	out.value [ 2 ] = turned.z;
	out.value [ 3 ] = turned.w;

}

float tests::motions_angle ( const models::model_channel& channel, float time ) {

	float value [ 4 ] = { };

	models::model_sample ( channel, time, value );

	return 2.0f * stock::atan2 ( value [ 1 ], value [ 3 ] ) * stock::degrees_per_radian_float;

}

void tests::motion_files_read_write_and_refuse ( check& report ) {

	const char* fine = "{ \"clips\": [ { \"name\": \"Wave\", \"length\": 2, \"tracks\": [ { \"joint\": \"Hand\", \"channel\": \"turn\", \"keys\": [ { \"time\": 0, \"value\": [ 0, 0, 0, 1 ], \"curve\": \"bezier\", \"handles\": [ 0.2, 0, 0.5, 1.25 ] }, { \"time\": 1.5, \"value\": [ 0, 1, 0, 0 ] } ] }, { \"joint\": \"Hips\", \"channel\": \"move\", \"keys\": [ { \"time\": 0.5, \"value\": [ 0, 0.9, 0.25 ], \"curve\": \"smooth\" } ] } ] } ] }";
	animation::motion_set made;
	animation::motion_set again;
	stock::text words;
	stock::text twice;
	stock::text why;

	if ( !report.expect ( animation::motions_read ( fine, stock::length ( fine ), made, why ), why.empty ( ) ? "a clip file is read" : why.get ( ) ) )
		return;

	const animation::motion_clip& clip = made.clips [ 0 ];

	report.expect ( clip.length == 2.0f && clip.tracks.count ( ) == 2 && clip.tracks [ 0 ].keys [ 0 ].handles [ 3 ] == 1.25f && clip.tracks [ 0 ].keys [ 1 ].curve == CLIPS_LINEAR && clip.tracks [ 1 ].keys [ 0 ].value [ 2 ] == 0.25f && clip.tracks [ 1 ].keys [ 0 ].curve == MOTIONS_SMOOTH, "with its tracks, keys, curves and handles" );
	animation::motions_write ( made, words );
	report.expect ( animation::motions_read ( words.get ( ), words.size ( ), again, why ), why.get ( ) );
	animation::motions_write ( again, twice );
	report.expect ( words == twice, "written and read again it is the same file" );

	const char* wrong [ 9 ] = {
		"[ ]",
		"{ \"clips\": [ { \"length\": 1 } ] }",
		"{ \"clips\": [ { \"name\": \"A\" }, { \"name\": \"A\" } ] }",
		"{ \"clips\": [ { \"name\": \"A\", \"length\": 0 } ] }",
		"{ \"clips\": [ { \"name\": \"A\", \"tracks\": [ { \"joint\": \"B\", \"channel\": \"spin\", \"keys\": [ ] } ] } ] }",
		"{ \"clips\": [ { \"name\": \"A\", \"tracks\": [ { \"joint\": \"B\", \"channel\": \"move\", \"keys\": [ ] } ] } ] }",
		"{ \"clips\": [ { \"name\": \"A\", \"tracks\": [ { \"joint\": \"B\", \"channel\": \"turn\", \"keys\": [ { \"time\": 0, \"value\": [ 0, 0, 1 ] } ] } ] } ] }",
		"{ \"clips\": [ { \"name\": \"A\", \"tracks\": [ { \"joint\": \"B\", \"channel\": \"move\", \"keys\": [ { \"time\": 0.5, \"value\": [ 0, 0, 1 ] }, { \"time\": 0.2, \"value\": [ 0, 0, 1 ] } ] } ] } ] }",
		"{ \"clips\": [ { \"name\": \"A\", \"tracks\": [ { \"joint\": \"B\", \"channel\": \"move\", \"keys\": [ { \"time\": 3, \"value\": [ 0, 0, 1 ] } ] } ] } ] }"
	};

	for ( const char* one : wrong ) {

		why = stock::text ( );
		report.expect ( !animation::motions_read ( one, stock::length ( one ), again, why ) && !why.empty ( ), stock::writer ( ).add ( "refused: " ).add ( why ).get ( ) );

	}

}

void tests::motion_curves_step_ease_and_run_smoothly ( check& report ) {

	animation::motion_track track;
	animation::motion_key key;
	models::model_channel made;

	motions_turn ( 0.0f, 0.0f, CLIPS_LINEAR, key );
	track.keys.push ( key );
	motions_turn ( 90.0f, 1.0f, CLIPS_LINEAR, key );
	track.keys.push ( key );
	animation::motions_channel ( track, 3, made );
	report.expect ( made.node == 3 && made.times.count ( ) == 2 && stock::abs ( motions_angle ( made, 0.5f ) - 45.0f ) < 0.01f, "in a line a turn is half way at half the time, in two keys" );
	track.keys [ 0 ].curve = CLIPS_STEP;
	track.keys [ 1 ].curve = CLIPS_STEP;
	animation::motions_channel ( track, 3, made );
	report.expect ( made.blend == MODEL_STEP && made.times.count ( ) == 2 && motions_angle ( made, 0.99f ) < 0.01f && motions_angle ( made, 1.0f ) > 89.9f, "a track of steps holds until the next key" );
	track.keys [ 1 ].curve = CLIPS_LINEAR;
	motions_turn ( 0.0f, 2.0f, CLIPS_LINEAR, key );
	track.keys.push ( key );
	animation::motions_channel ( track, 3, made );
	report.expect ( made.blend == MODEL_LINEAR && motions_angle ( made, 0.99f ) < 0.01f && stock::abs ( motions_angle ( made, 1.5f ) - 45.0f ) < 0.01f, "one step among lines holds too, and the line after it runs" );
	track.keys [ 0 ].curve = CLIPS_BEZIER;
	track.keys [ 0 ].handles [ 0 ] = 0.5f;
	track.keys [ 0 ].handles [ 2 ] = 0.5f;
	animation::motions_channel ( track, 3, made );
	report.expect ( stock::abs ( motions_angle ( made, 0.5f ) - 45.0f ) < 0.1f && motions_angle ( made, 0.2f ) < 12.0f && motions_angle ( made, 0.8f ) > 78.0f, "a bezier curve starts and ends gently" );

	animation::motion_track rise;
	const float heights [ 4 ] = { 0.0f, 1.0f, 1.5f, 1.0f };
	float most = 0.0f;
	float jump = 0.0f;
	float before = 0.0f;
	float pace = 0.0f;

	rise.channel = MODEL_MOVE;

	for ( int32_t k = 0; k < 4; k++ ) {

		animation::motion_key one;

		one.time = static_cast < float > ( k );
		one.value [ 1 ] = heights [ k ];
		one.curve = MOTIONS_SMOOTH;
		rise.keys.push ( one );

	}

	for ( int32_t i = 0; i <= 300; i++ ) {

		float value [ 4 ] = { };

		animation::motions_sample ( rise, static_cast < float > ( i ) * 0.01f, value );
		most = stock::max ( most, value [ 1 ] );

		if ( i > 1 )
			jump = stock::max ( jump, stock::abs ( value [ 1 ] - before - pace ) );

		pace = i > 0 ? value [ 1 ] - before : 0.0f;
		before = value [ 1 ];

		if ( i % 100 == 0 )
			report.expect ( stock::abs ( value [ 1 ] - heights [ i / 100 ] ) < 0.0001f, "a smooth curve goes through its keys" );

	}

	report.expect ( most <= 1.5001f && jump < 0.0008f, stock::writer ( ).add ( "without passing the highest or changing pace in a jerk: by at most " ).fixed ( jump, 5 ).add ( " in a hundredth" ).get ( ) );

}

void tests::motion_tracks_lay_over_the_models_clip ( check& report ) {

	animation::skeleton bones;
	stock::list < models::model_clip > clips;
	animation::motion_set set;
	animation::motion_clip clip;
	animation::motion_track track;
	animation::motion_key key;

	for ( int32_t j = 0; j < 2; j++ ) {

		animation::skeleton_joint one;
		models::model_channel channel;

		one.name = stock::text ( j == 0 ? "Hips" : "Hand" );
		bones.joints.push ( one );
		channel.node = j;
		channel.path = MODEL_TURN;
		channel.times.push ( 0.0f );
		channel.values.push ( 0.0f );
		channel.values.push ( 0.0f );
		channel.values.push ( 0.0f );
		channel.values.push ( 1.0f );

		if ( j == 0 )
			clips.push ( models::model_clip ( ) );

		clips [ 0 ].name = stock::text ( "Wave" );
		clips [ 0 ].length = 1.0f;
		clips [ 0 ].channels.push ( channel );

	}

	motions_turn ( 30.0f, 0.0f, CLIPS_LINEAR, key );
	track.joint = stock::text ( "Hand" );
	track.keys.push ( key );
	clip.name = stock::text ( "Wave" );
	clip.length = 2.0f;
	clip.tracks.push ( track );
	track.joint = stock::text ( "Nobody" );
	clip.tracks.push ( track );
	set.clips.push ( clip );
	clip.name = stock::text ( "Fresh" );
	set.clips.push ( clip );
	animation::motions_apply ( set, bones, clips );
	report.expect ( clips.count ( ) == 2 && clips [ 0 ].length == 2.0f && clips [ 0 ].channels.count ( ) == 2, "the clip keeps its two tracks and takes the new length; a joint the model lacks adds none" );
	report.expect ( motions_angle ( clips [ 0 ].channels [ 0 ], 0.0f ) == 0.0f && stock::abs ( motions_angle ( clips [ 0 ].channels [ 1 ], 0.0f ) - 30.0f ) < 0.01f, "only the keyed joint moves otherwise" );
	report.expect ( clips [ 1 ].name == "Fresh" && clips [ 1 ].channels.count ( ) == 1, "a clip the model lacks is added with what is keyed" );

}

void tests::motion_tracks_copy_the_models_keys ( check& report ) {

	animation::skeleton bones;
	animation::skeleton_joint hips;
	models::model_clip clip;
	models::model_channel channel;
	animation::motion_track copied;
	models::model_channel made;

	hips.name = stock::text ( "Hips" );
	hips.rest.position = { 0.0f, 0.95f, 0.0f };
	bones.joints.push ( hips );
	clip.length = 1.0f;
	channel.node = 0;
	channel.path = MODEL_TURN;

	for ( int32_t k = 0; k <= 10; k++ ) {

		animation::motion_key key;

		motions_turn ( static_cast < float > ( k * k ), 0.0f, CLIPS_LINEAR, key );
		channel.times.push ( static_cast < float > ( k ) * 0.1f );
		channel.values.add ( key.value, 4 );

	}

	clip.channels.push ( channel );
	animation::motions_track_copy ( clip, 0, MODEL_TURN, bones, MOTIONS_SAME, copied );
	report.expect ( copied.joint == "Hips" && copied.keys.count ( ) == 11 && copied.keys [ 3 ].time == channel.times [ 3 ], "a copied track has the model's keys, no more and no fewer" );
	animation::motions_channel ( copied, 0, made );

	float gap = 0.0f;

	for ( int32_t i = 0; i <= 100; i++ )
		gap = stock::max ( gap, stock::abs ( motions_angle ( channel, static_cast < float > ( i ) * 0.01f ) - motions_angle ( made, static_cast < float > ( i ) * 0.01f ) ) );

	report.expect ( gap < 0.01f, stock::writer ( ).add ( "and plays the same: off by at most " ).fixed ( gap, 5 ).add ( " degrees" ).get ( ) );
	animation::motions_track_copy ( clip, 0, MODEL_MOVE, bones, MOTIONS_SAME, copied );
	report.expect ( copied.keys.count ( ) == 1 && copied.keys [ 0 ].value [ 1 ] == 0.95f, "a channel the model never keyed starts from the rest pose" );

}

void tests::motion_tracks_thin_within_an_error ( check& report ) {

	animation::motion_track track;
	animation::motion_key key;

	track.channel = MODEL_TURN;

	for ( int32_t k = 0; k <= 120; k++ ) {

		float time = static_cast < float > ( k ) / 60.0f;

		motions_turn ( 40.0f * stock::sin ( time * stock::pi_float ), time, CLIPS_LINEAR, key );
		track.keys.push ( key );

	}

	animation::motion_track thin = track;
	int32_t dropped = animation::motions_thin ( thin, stock::radians ( 0.5f ) );
	float worst = 0.0f;

	for ( int32_t i = 0; i <= 500; i++ ) {

		float before [ 4 ] = { };
		float after [ 4 ] = { };
		float time = static_cast < float > ( i ) / 250.0f;

		animation::motions_sample ( track, time, before );
		animation::motions_sample ( thin, time, after );
		worst = stock::max ( worst, animation::packing_gap ( MODEL_TURN, before, after, 4 ) );

	}

	report.expect ( thin.keys.count ( ) < 24 && dropped == 121 - thin.keys.count ( ), "121 baked keys of a swing come down to a few" );
	report.expect ( worst <= stock::radians ( 0.51f ), "and the swing stays within half a degree" );
	report.expect ( thin.keys [ 0 ].time == 0.0f && thin.keys.back ( ).time == 2.0f && animation::motions_thin ( thin, stock::radians ( 0.01f ) ) == 0, "its ends are kept, and nothing more goes within a smaller error" );
	thin = track;
	thin.keys [ 30 ].curve = MOTIONS_SMOOTH;
	thin.keys [ 31 ].curve = CLIPS_STEP;
	animation::motions_thin ( thin, stock::radians ( 0.5f ) );
	report.expect ( animation::motions_key_find ( thin, 0.5f ) >= 0 && animation::motions_key_find ( thin, 31.0f / 60.0f ) >= 0 && animation::motions_key_find ( thin, 32.0f / 60.0f ) >= 0, "keys that ease or hold stay, with the ones they lead to" );
	thin = track;

	for ( animation::motion_key& one : thin.keys )
		motions_turn ( 10.0f, one.time, CLIPS_LINEAR, one );

	report.expect ( animation::motions_thin ( thin, stock::radians ( 0.5f ) ) == 120 && thin.keys.count ( ) == 1, "a joint that never moves keeps one key" );

}

void tests::motions_tests ( suite& into ) {

	into.add ( "motion_tracks_thin_within_an_error", motion_tracks_thin_within_an_error );
	into.add ( "motion_files_read_write_and_refuse", motion_files_read_write_and_refuse );
	into.add ( "motion_curves_step_ease_and_run_smoothly", motion_curves_step_ease_and_run_smoothly );
	into.add ( "motion_tracks_lay_over_the_models_clip", motion_tracks_lay_over_the_models_clip );
	into.add ( "motion_tracks_copy_the_models_keys", motion_tracks_copy_the_models_keys );

}