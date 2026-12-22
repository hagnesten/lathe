#include "tests/motion_tests/motion_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "animation/skeletal/sampling/sampling.h"
#include "animation/skeletal/packing/packing.h"
#include "models/gltf/gltf.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/strings/writer/writer.h"
#include "os/process/console/console.h"

models::model_channel tests::motion_channel ( int32_t node, int32_t path, int32_t blend, int32_t parts ) {

	models::model_channel made;

	made.node = node;
	made.path = path;
	made.blend = blend;
	made.parts = path == MODEL_WEIGHTS ? parts : 0;

	return made;

}

void tests::motion_key ( models::model_channel& into, float time, const float* value ) {

	int32_t parts = models::model_channel_parts ( into );

	into.times.push ( time );
	into.values.add ( value, into.blend == MODEL_CUBIC ? parts * 3 : parts );

}

void tests::motion_chain ( int32_t joints, models::model& out ) {

	out = models::model ( );

	for ( int32_t j = 0; j < joints; j++ ) {

		models::model_node node;

		node.name = stock::text ( stock::writer ( ).add ( "joint " ).number ( j ).get ( ) );
		node.parent = j == 0 ? -1 : ( j % 10 == 0 ? 0 : j - 1 );
		node.rest.position = { 0.0f, j == 0 ? 0.0f : 0.1f, 0.0f };
		out.nodes.push ( node );

	}

}

void tests::motion_busy_clip ( int32_t joints, float length, models::model_clip& out ) {

	int32_t keys = static_cast < int32_t > ( length * MOTION_TEST_RATE ) + 1;

	out = models::model_clip ( );
	out.name = stock::text ( "Busy" );
	out.length = length;

	for ( int32_t j = 0; j < joints; j++ ) {

		models::model_channel moves = motion_channel ( j, MODEL_MOVE, MODEL_LINEAR, 3 );
		models::model_channel turns = motion_channel ( j, MODEL_TURN, j % 2 == 0 ? MODEL_CUBIC : MODEL_LINEAR, 4 );
		models::model_channel sizes = motion_channel ( j, MODEL_SIZE, j % 5 == 0 ? MODEL_STEP : MODEL_LINEAR, 3 );
		float phase = static_cast < float > ( j ) * 0.37f;
		stock::vector3 axis = stock::normalize ( stock::vector3 { stock::sin ( phase ), 1.0f, stock::cos ( phase ) } );

		for ( int32_t k = 0; k < keys; k++ ) {

			float time = static_cast < float > ( k ) / static_cast < float > ( MOTION_TEST_RATE );
			float wave = stock::sin ( stock::pi_float * 2.0f * time / length + phase );
			float place [ 3 ] = { 0.05f * wave, 0.1f + 0.02f * stock::cos ( stock::pi_float * 4.0f * time / length + phase ), 0.03f * wave * wave };
			float size [ 3 ] = { 1.0f, 1.0f, 1.0f };
			stock::quaternion turn = stock::axis_angle ( axis, 0.8f * wave );

			if ( j % 5 == 0 && k % 10 >= 5 ) {

				size [ 0 ] = 1.25f;
				size [ 1 ] = 1.25f;
				size [ 2 ] = 1.25f;

			}

			motion_key ( moves, time, place );
			motion_key ( sizes, time, size );

			if ( turns.blend != MODEL_CUBIC ) {

				float value [ 4 ] = { turn.x, turn.y, turn.z, turn.w };

				motion_key ( turns, time, value );

				continue;

			}

			float before = 0.8f * stock::sin ( stock::pi_float * 2.0f * ( time - 0.01f ) / length + phase );
			float after = 0.8f * stock::sin ( stock::pi_float * 2.0f * ( time + 0.01f ) / length + phase );
			stock::quaternion early = stock::axis_angle ( axis, before );
			stock::quaternion late = stock::axis_angle ( axis, after );
			float value [ 12 ] = { ( late.x - early.x ) / 0.02f, ( late.y - early.y ) / 0.02f, ( late.z - early.z ) / 0.02f, ( late.w - early.w ) / 0.02f, turn.x, turn.y, turn.z, turn.w, ( late.x - early.x ) / 0.02f, ( late.y - early.y ) / 0.02f, ( late.z - early.z ) / 0.02f, ( late.w - early.w ) / 0.02f };

			motion_key ( turns, time, value );

		}

		out.channels.push ( stock::move ( moves ) );
		out.channels.push ( stock::move ( turns ) );
		out.channels.push ( stock::move ( sizes ) );

	}

}

void tests::motion_samples_moves_turns_and_sizes_by_hand ( check& report ) {

	models::model chain;
	models::model_clip clip;
	animation::skeleton bones;
	animation::pose posed;
	stock::text why;

	motion_chain ( 2, chain );

	models::model_channel moves = motion_channel ( 1, MODEL_MOVE, MODEL_LINEAR, 3 );
	models::model_channel turns = motion_channel ( 1, MODEL_TURN, MODEL_LINEAR, 4 );
	models::model_channel sizes = motion_channel ( 1, MODEL_SIZE, MODEL_STEP, 3 );
	const float move_from [ 3 ] = { 0.0f, 0.0f, 0.0f };
	const float move_to [ 3 ] = { 2.0f, 4.0f, 6.0f };
	const float turn_from [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	const float turn_to [ 4 ] = { 0.0f, 0.70710678f, 0.0f, 0.70710678f };
	const float size_from [ 3 ] = { 1.0f, 1.0f, 1.0f };
	const float size_to [ 3 ] = { 2.0f, 2.0f, 2.0f };

	motion_key ( moves, 0.0f, move_from );
	motion_key ( moves, 1.0f, move_to );
	motion_key ( turns, 0.0f, turn_from );
	motion_key ( turns, 1.0f, turn_to );
	motion_key ( sizes, 0.0f, size_from );
	motion_key ( sizes, 0.5f, size_to );
	clip.length = 1.0f;
	clip.channels.push ( moves );
	clip.channels.push ( turns );
	clip.channels.push ( sizes );

	if ( !report.expect ( animation::skeletons_make ( chain, bones, why ), why.empty ( ) ? "a skeleton is made from the nodes" : why.get ( ) ) )
		return;

	animation::skeletons_rest ( bones, posed );
	animation::sampling_clip ( bones, clip, 0.25f, posed );

	const stock::transform& one = posed.locals [ 1 ];

	report.expect ( stock::near ( one.position, { 0.5f, 1.0f, 1.5f }, 0.000001f ), "a quarter of the way along a straight move the joint is a quarter of the way there" );
	report.expect ( stock::abs ( one.rotation.y - 0.19509032f ) < 0.000001f && stock::abs ( one.rotation.w - 0.98078528f ) < 0.000001f && one.rotation.x == 0.0f && one.rotation.z == 0.0f, "a quarter of the way through a quarter turn about Y it has turned 22.5 degrees: ( 0, sin 11.25, 0, cos 11.25 )" );
	report.expect ( one.scale.x == 1.0f && posed.locals [ 0 ].position.y == 0.0f, "a stepped size holds its first key until the second, and joints no channel names keep their rest" );
	animation::sampling_clip ( bones, clip, 0.75f, posed );
	report.expect ( posed.locals [ 1 ].scale.x == 2.0f && stock::abs ( posed.locals [ 1 ].rotation.y - 0.55557023f ) < 0.000001f, "three quarters in the size has stepped to 2 and the turn is 67.5 degrees" );
	animation::sampling_clip ( bones, clip, 5.0f, posed );
	report.expect ( stock::near ( posed.locals [ 1 ].position, { 2.0f, 4.0f, 6.0f }, 0.0f ), "past the end the last key holds" );
	report.expect ( animation::sampling_time ( 2.25f, 1.0f, true ) == 0.25f && animation::sampling_time ( 2.25f, 1.0f, false ) == 1.0f && animation::sampling_time ( -0.25f, 1.0f, true ) == 0.75f, "time wraps on looping clips and holds at the ends on others" );

}

void tests::motion_slerp_takes_the_short_way ( check& report ) {

	models::model_channel turns = motion_channel ( 0, MODEL_TURN, MODEL_LINEAR, 4 );
	const float from [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	const float flipped [ 4 ] = { 0.0f, -0.70710678f, 0.0f, -0.70710678f };
	float value [ 4 ] = { };

	motion_key ( turns, 0.0f, from );
	motion_key ( turns, 1.0f, flipped );
	models::model_sample ( turns, 0.5f, value );

	stock::quaternion half = { value [ 0 ], value [ 1 ], value [ 2 ], value [ 3 ] };
	float angle = stock::angle_between ( half, stock::quaternion ( ) );
	stock::writer said;

	said.add ( "a quarter turn written as the negated quaternion still turns the short way: half way it has turned " ).fixed ( stock::degrees ( angle ), 3 ).add ( " degrees" );
	report.expect ( stock::abs ( angle - stock::pi_float * 0.25f ) < 0.00001f, said.get ( ) );
	report.expect ( stock::abs ( stock::length ( half ) - 1.0f ) < 0.000001f, "and the turn stays a unit quaternion" );

}

void tests::motion_cubic_keys_follow_hermite ( check& report ) {

	models::model_channel moves = motion_channel ( 0, MODEL_MOVE, MODEL_CUBIC, 3 );
	const float first [ 9 ] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 2.0f, 0.0f, 0.0f };
	const float second [ 9 ] = { 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
	float value [ 3 ] = { };

	motion_key ( moves, 0.0f, first );
	motion_key ( moves, 2.0f, second );
	models::model_sample ( moves, 1.0f, value );

	report.expect ( stock::abs ( value [ 0 ] - 1.0f ) < 0.000001f, "half way along a cubic spline from 0 leaving at a slope of 2 to 1 arriving flat, over two seconds, x is h00 0 + h10 2 2 + h01 1 + h11 0 = 0.5 + 0.5 = 1" );
	models::model_sample ( moves, 0.5f, value );
	report.expect ( stock::abs ( value [ 0 ] - 0.71875f ) < 0.000001f, "a quarter of the way it is h10 2 2 + h01 1 = 0.140625 4 + 0.15625 = 0.71875" );
	models::model_sample ( moves, 2.0f, value );
	report.expect ( value [ 0 ] == 1.0f, "and on its last key it is exactly that key" );

}

void tests::motion_skeletons_order_and_place_joints ( check& report ) {

	models::model made;
	animation::skeleton bones;
	animation::pose posed;
	stock::text why;
	const int32_t parents [ 4 ] = { 2, 0, -1, 1 };

	for ( int32_t j = 0; j < 4; j++ ) {

		models::model_node node;

		node.name = stock::text ( stock::writer ( ).add ( "n" ).number ( j ).get ( ) );
		node.parent = parents [ j ];
		node.rest.position = { 1.0f, 0.0f, 0.0f };
		made.nodes.push ( node );

	}

	made.nodes [ 0 ].rest.rotation = stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, stock::half_pi_float );

	if ( !report.expect ( animation::skeletons_make ( made, bones, why ), why.empty ( ) ? "a skeleton is made from nodes listed children first" : why.get ( ) ) )
		return;

	report.expect ( bones.order.count ( ) == 4 && bones.order [ 0 ] == 2 && bones.order [ 1 ] == 0 && bones.order [ 2 ] == 1 && bones.order [ 3 ] == 3, "the joints are placed parents first" );
	report.expect ( animation::skeletons_find ( bones, "n3" ) == 3 && animation::skeletons_find ( bones, "nope" ) == -1 && animation::skeletons_above ( bones, 2, 3 ) && !animation::skeletons_above ( bones, 3, 2 ) && animation::skeletons_depth ( bones, 3 ) == 4, "joints are found by name and know who is above them" );

	stock::list < stock::matrix4 > worlds;
	stock::list < stock::transform > places;

	animation::skeletons_rest ( bones, posed );
	animation::skeletons_worlds ( bones, posed, worlds );
	animation::skeletons_places ( bones, posed, places );

	stock::vector3 tip = stock::transform_point ( worlds [ 3 ], { 0.0f, 0.0f, 0.0f } );

	report.expect ( stock::near ( tip, { 2.0f, 2.0f, 0.0f }, 0.00001f ) && stock::near ( places [ 3 ].position, tip, 0.00001f ), "the last joint sits one along, one along again, then turned a quarter by the second joint, two up: ( 2, 2, 0 )" );

	made.nodes [ 2 ].parent = 3;
	report.expect ( !animation::skeletons_make ( made, bones, why ) && why.find ( "loop" ) >= 0, "joints that loop are refused" );

}

void tests::motion_poses_round_trip_through_bytes ( check& report ) {

	models::model chain;
	animation::skeleton bones;
	animation::pose posed;
	animation::pose back;
	stock::list < uint8_t > bytes;
	stock::text why;

	motion_chain ( 5, chain );
	chain.nodes [ 2 ].weights.fill ( 3, 0.0f );
	animation::skeletons_make ( chain, bones, why );
	animation::skeletons_rest ( bones, posed );
	posed.locals [ 4 ].rotation = stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, 0.3f );
	posed.weights [ 1 ] = 0.5f;
	animation::skeletons_pose_write ( posed, bytes );

	report.expect ( bytes.count ( ) == 5 * SKELETONS_TRANSFORM_BYTES + 3 * 4 && bones.weight_count == 3 && bones.joints [ 2 ].weight_first == 0, "a pose is 40 bytes a joint and 4 a morph weight" );
	report.expect ( animation::skeletons_pose_read ( bytes.data ( ), bytes.count ( ), 5, 3, back ) && animation::skeletons_pose_hash ( back ) == animation::skeletons_pose_hash ( posed ) && back.weights [ 1 ] == 0.5f, "and reads back bit for bit" );
	report.expect ( !animation::skeletons_pose_read ( bytes.data ( ), bytes.count ( ) - 1, 5, 3, back ), "bytes of the wrong size are refused" );

}

void tests::motion_packing_drops_keys_a_line_rebuilds ( check& report ) {

	models::model_clip clip;
	models::model_channel line = motion_channel ( 0, MODEL_MOVE, MODEL_LINEAR, 3 );
	models::model_channel still = motion_channel ( 0, MODEL_SIZE, MODEL_LINEAR, 3 );
	models::model_channel steps = motion_channel ( 0, MODEL_TURN, MODEL_STEP, 4 );
	animation::packing_limits limits;
	animation::packed_clip packed;

	for ( int32_t k = 0; k <= 30; k++ ) {

		float time = static_cast < float > ( k ) / 30.0f;
		float place [ 3 ] = { time * 3.0f, -time, 0.5f };
		float size [ 3 ] = { 1.0f, 1.0f, 1.0f };
		stock::quaternion turn = stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, k < 20 ? 0.0f : 1.0f );
		float value [ 4 ] = { turn.x, turn.y, turn.z, turn.w };

		motion_key ( line, time, place );
		motion_key ( still, time, size );
		motion_key ( steps, time, value );

	}

	clip.length = 1.0f;
	clip.channels.push ( line );
	clip.channels.push ( still );
	clip.channels.push ( steps );
	animation::packing_pack ( clip, limits, packed );

	report.expect ( packed.tracks.count ( ) == 3 && packed.tracks [ 0 ].keys == 2, "31 keys on one straight line pack into its two ends" );
	report.expect ( packed.tracks [ 1 ].keys == 1, "31 keys of one value pack into one" );
	report.expect ( packed.tracks [ 2 ].keys == 2 && packed.tracks [ 2 ].blend == MODEL_STEP, "a stepped turn that changes once keeps the key it starts on and the key it changes on" );

	float found [ 4 ] = { };

	animation::packing_track_sample ( packed, packed.tracks [ 2 ], 0.66f, found );
	report.expect ( stock::abs ( found [ 3 ] - 1.0f ) < 0.0001f, "and still holds the first turn just before the change" );
	animation::packing_track_sample ( packed, packed.tracks [ 0 ], 0.5f, found );
	report.expect ( stock::abs ( found [ 0 ] - 1.5f ) < limits.move && stock::abs ( found [ 1 ] + 0.5f ) < limits.move, "the line between its two kept ends gives the dropped keys back within the error" );

}

void tests::motion_packing_keeps_within_its_stated_error ( check& report ) {

	models::model_clip clip;
	animation::packing_limits limits;
	animation::packing_limits fine;
	animation::packed_clip packed;
	animation::packed_clip finer;

	motion_busy_clip ( MOTION_TEST_JOINTS, 2.0f, clip );
	animation::packing_pack ( clip, limits, packed );
	fine.move = limits.move * 0.1f;
	fine.turn = limits.turn * 0.1f;
	fine.size = limits.size * 0.1f;
	fine.weight = limits.weight * 0.1f;
	animation::packing_pack ( clip, fine, finer );

	float moved = animation::packing_error ( clip, packed, MODEL_MOVE, MOTION_TEST_SAMPLES );
	float turned = animation::packing_error ( clip, packed, MODEL_TURN, MOTION_TEST_SAMPLES );
	float sized = animation::packing_error ( clip, packed, MODEL_SIZE, MOTION_TEST_SAMPLES );
	float moved_fine = animation::packing_error ( clip, finer, MODEL_MOVE, MOTION_TEST_SAMPLES );
	float turned_fine = animation::packing_error ( clip, finer, MODEL_TURN, MOTION_TEST_SAMPLES );
	int64_t source = animation::packing_source_bytes ( clip );
	int64_t small = animation::packing_bytes ( packed );
	int64_t larger = animation::packing_bytes ( finer );
	stock::writer said;

	said.add ( "a two second clip of 60 joints, 180 channels of linear, cubic and stepped keys at 30 a second, packs from " ).number ( source ).add ( " bytes to " ).number ( small );
	said.add ( " within 0.5 mm, 0.001 radians and 0.0005 of size, sampled 4000 times and at every key: worst " ).fixed ( moved * 1000.0f, 4 ).add ( " mm, " ).fixed ( turned, 6 ).add ( " radians, " ).fixed ( sized, 6 );

	stock::writer note;

	note.add ( "  " ).add ( said.get ( ) ).letter ( '\n' );
	os::console_write ( note.get ( ), note.size ( ) );
	report.expect ( moved <= limits.move && turned <= limits.turn && sized <= limits.size, said.get ( ) );
	said.clear ( );
	said.add ( "a tenth of those errors costs more bytes and keeps to them: " ).number ( larger ).add ( " bytes, worst " ).fixed ( moved_fine * 1000.0f, 4 ).add ( " mm and " ).fixed ( turned_fine, 6 ).add ( " radians" );
	report.expect ( moved_fine <= fine.move && turned_fine <= fine.turn && larger > small, said.get ( ) );
	said.clear ( );
	said.add ( "the packed clip is under half its source: " ).number ( small ).add ( " of " ).number ( source ).add ( " bytes, " ).number ( packed.times.count ( ) ).add ( " keys" );
	report.expect ( small * 2 < source, said.get ( ) );

}

void tests::motion_packed_clips_pose_like_their_source ( check& report ) {

	stock::list < uint8_t > file;
	models::model arm;
	animation::skeleton bones;
	animation::pose source;
	animation::pose packed_pose;
	animation::packed_clip packed;
	animation::packing_limits limits;
	stock::text why;

	figure_arm ( FIGURE_GLOWING, file );

	if ( !report.expect ( models::gltf_read ( file.data ( ), file.count ( ), stock::text ( ), arm, why ) && animation::skeletons_make ( arm, bones, why ), why.empty ( ) ? "the arm and its skeleton are made" : why.get ( ) ) )
		return;

	int32_t bend = models::model_clip_find ( arm, stock::text ( "Bend" ) );
	int32_t flex = models::model_clip_find ( arm, stock::text ( "Flex" ) );
	float worst_turn = 0.0f;
	float worst_weight = 0.0f;

	report.expect ( bones.root == 1 && bones.skinned.count ( ) == 3 && bones.weight_count == 1, "the arm's skeleton roots at the shoulder, has three skinned joints and one morph weight" );

	for ( int32_t c = 0; c < 2; c++ ) {

		const models::model_clip& clip = arm.clips [ c == 0 ? bend : flex ];

		animation::packing_pack ( clip, limits, packed );

		for ( int32_t i = 0; i <= 20; i++ ) {

			float time = static_cast < float > ( i ) * 0.05f;

			animation::skeletons_rest ( bones, source );
			animation::skeletons_rest ( bones, packed_pose );
			animation::sampling_clip ( bones, clip, time, source );
			animation::packing_sample ( bones, packed, time, packed_pose );
			const stock::quaternion& a = source.locals [ 2 ].rotation;
			const stock::quaternion& b = packed_pose.locals [ 2 ].rotation;
			const float one [ 4 ] = { a.x, a.y, a.z, a.w };
			const float other [ 4 ] = { b.x, b.y, b.z, b.w };

			worst_turn = stock::max ( worst_turn, animation::packing_gap ( MODEL_TURN, one, other, 4 ) );
			worst_weight = stock::max ( worst_weight, stock::abs ( source.weights [ 0 ] - packed_pose.weights [ 0 ] ) );

		}

	}

	stock::writer said;

	said.add ( "the packed Bend and Flex clips pose the elbow and the morph weight within the error of their sources all the way through: worst " ).fixed ( worst_turn, 6 ).add ( " radians and " ).fixed ( worst_weight, 6 );
	report.expect ( worst_turn <= limits.turn && worst_weight <= limits.weight, said.get ( ) );

}

void tests::motion_still_tracks_are_worked_out_once ( check& report ) {

	models::model made;
	models::model_clip clip;
	models::model_channel still = motion_channel ( 0, MODEL_MOVE, MODEL_LINEAR, 3 );
	models::model_channel moving = motion_channel ( 1, MODEL_MOVE, MODEL_LINEAR, 3 );
	animation::skeleton bones;
	animation::pose posed;
	animation::packing_limits limits;
	animation::packed_clip packed;
	stock::text why;
	const float held [ 3 ] = { 4.0f, 5.0f, 6.0f };
	const float near [ 3 ] = { 0.0f, 0.0f, 0.0f };
	const float far [ 3 ] = { 2.0f, 0.0f, 0.0f };

	motion_chain ( 2, made );
	animation::skeletons_make ( made, bones, why );
	motion_key ( still, 0.0f, held );
	motion_key ( still, 1.0f, held );
	motion_key ( moving, 0.0f, near );
	motion_key ( moving, 1.0f, far );
	clip.length = 1.0f;
	clip.channels.push ( still );
	clip.channels.push ( moving );
	animation::packing_pack ( clip, limits, packed );
	animation::skeletons_rest ( bones, posed );
	animation::packing_hold ( bones, packed, posed );
	report.expect ( stock::near ( posed.locals [ 0 ].position, { 4.0f, 5.0f, 6.0f }, 0.001f ) && stock::near ( posed.locals [ 1 ].position, bones.joints [ 1 ].rest.position, 0.0f ), "the held pose has the still joint in place and the moving one at rest" );
	posed.locals [ 0 ].position = { 9.0f, 9.0f, 9.0f };
	animation::packing_move ( bones, packed, 0.25f, posed );
	report.expect ( posed.locals [ 0 ].position.x == 9.0f && stock::near ( posed.locals [ 1 ].position, { 0.5f, 0.0f, 0.0f }, 0.001f ), "sampling writes the joint that moves and does not touch the still one" );

}

void tests::motion_keys_are_found_however_they_are_spaced ( check& report ) {

	const float even [ 5 ] = { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f };
	const float bunched [ 7 ] = { 0.0f, 0.01f, 0.02f, 0.03f, 0.5f, 0.9f, 1.0f };
	const float* lists [ 2 ] = { even, bunched };
	const int32_t counts [ 2 ] = { 5, 7 };
	bool right = true;

	for ( int32_t l = 0; l < 2; l++ ) {

		for ( int32_t i = 0; i < 1000; i++ ) {

			float time = static_cast < float > ( i ) / 1000.0f;
			int32_t low = animation::packing_low ( lists [ l ], counts [ l ], time );

			right = right && low >= 0 && low < counts [ l ] - 1 && lists [ l ] [ low ] <= time && time < lists [ l ] [ low + 1 ];

		}

	}

	report.expect ( right, "at a thousand times the key before is found, with keys evenly spread and bunched at the start" );

}

void tests::motion_tests ( suite& into ) {

	into.add ( "motion_samples_moves_turns_and_sizes_by_hand", motion_samples_moves_turns_and_sizes_by_hand );
	into.add ( "motion_slerp_takes_the_short_way", motion_slerp_takes_the_short_way );
	into.add ( "motion_cubic_keys_follow_hermite", motion_cubic_keys_follow_hermite );
	into.add ( "motion_skeletons_order_and_place_joints", motion_skeletons_order_and_place_joints );
	into.add ( "motion_poses_round_trip_through_bytes", motion_poses_round_trip_through_bytes );
	into.add ( "motion_packing_drops_keys_a_line_rebuilds", motion_packing_drops_keys_a_line_rebuilds );
	into.add ( "motion_packing_keeps_within_its_stated_error", motion_packing_keeps_within_its_stated_error );
	into.add ( "motion_packed_clips_pose_like_their_source", motion_packed_clips_pose_like_their_source );
	into.add ( "motion_still_tracks_are_worked_out_once", motion_still_tracks_are_worked_out_once );
	into.add ( "motion_keys_are_found_however_they_are_spaced", motion_keys_are_found_however_they_are_spaced );

}