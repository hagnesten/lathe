#include "tests/clips_tests/clips_tests.h"
#include "tests/skeleton_tests/skeleton_tests.h"
#include "tests/reaching_tests/reaching_tests.h"
#include "tests/generator_tests/generator_tests.h"
#include "animation/bones/bones.h"
#include "animation/channels/channels.h"
#include "animation/posing/posing.h"
#include "play/animating/animating.h"
#include "code/reflect/model/model.h"
#include "sdk/lathe/lathe.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/resources/resources.h"
#include "world/events/events.h"
#include "world/lines/lines.h"
#include "world/store/store.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

animation::clip_key tests::clips_key ( float time, float value, uint32_t curve ) {

	animation::clip_key made;

	made.time = time;
	made.value = value;
	made.curve = curve;

	return made;

}

world::entity tests::clips_named ( world::world& game, world::entity parent, const char* name ) {

	world::entity one = world::world_create ( game );
	world::store_handle handle;

	world::store_text_set ( game.data, handle, name );
	stock::bytes_copy ( world::world_add ( game, one, game.types.name ), &handle, 8 );

	if ( parent.valid ( ) ) {

		const world::entity* children = nullptr;

		world::hierarchy_set_parent ( game, one, parent, world::hierarchy_children ( game, parent, children ) );

	}

	return one;

}

world::entity tests::clips_make ( world::world& game, world::entity animator, const animation::clip_data& data ) {

	world::entity one = clips_named ( game, animator, "Clip" );

	animation::clips_write ( game, one, data );

	return one;

}

void tests::clips_sample_linear_step_and_bezier_exactly ( check& report ) {

	animation::clip_track track;
	animation::clip_key eased = clips_key ( 2.0f, 20.0f, CLIPS_BEZIER );

	eased.handles [ 0 ] = 0.42f;
	eased.handles [ 1 ] = 0.0f;
	eased.handles [ 2 ] = 0.58f;
	eased.handles [ 3 ] = 1.0f;
	track.channel = CHANNELS_ANGLE;
	track.keys.push ( clips_key ( 0.0f, 0.0f, CLIPS_LINEAR ) );
	track.keys.push ( clips_key ( 1.0f, 10.0f, CLIPS_STEP ) );
	track.keys.push ( eased );
	track.keys.push ( clips_key ( 3.0f, 0.0f, CLIPS_LINEAR ) );

	report.expect ( animation::clips_sample ( track, 0.5f ) == 5.0f && animation::clips_sample ( track, 0.25f ) == 2.5f, "a linear key goes in a straight line to the next" );
	report.expect ( animation::clips_sample ( track, 1.0f ) == 10.0f && animation::clips_sample ( track, 1.99f ) == 10.0f && animation::clips_sample ( track, 2.0f ) == 20.0f, "a step key holds until the next key" );
	report.expect ( stock::abs ( animation::clips_sample ( track, 2.5f ) - 10.0f ) < 1.0e-4f && animation::clips_sample ( track, 2.1f ) > 19.0f && animation::clips_sample ( track, 2.9f ) < 1.0f, "a symmetric bezier eases out of one key and into the next, half way at the middle" );
	report.expect ( animation::clips_sample ( track, -1.0f ) == 0.0f && animation::clips_sample ( track, 9.0f ) == 0.0f, "before the first key and after the last the values hold" );
	report.expect ( animation::clips_key_at ( track, 1.5f ) == 1 && animation::clips_key_at ( track, -0.5f ) == -1 && animation::clips_key_at ( track, 3.0f ) == 3, "the key before a time is found by halving" );
	report.expect ( animation::clips_wrap ( 2.5f, 2.0f, true ) == 0.5f && animation::clips_wrap ( -0.5f, 2.0f, true ) == 1.5f && animation::clips_wrap ( 2.5f, 2.0f, false ) == 2.0f && animation::clips_wrap ( 2.0f, 2.0f, true ) == 0.0f, "looping wraps time into the clip, and a clip that does not loop holds its ends" );
	report.expect ( animation::clips_snap ( 0.51f, 30.0f ) == 0.5f && animation::clips_snap ( 0.52f, 30.0f ) == 0.53333336f, "times snap to frames" );

	animation::clip_track picture;

	picture.channel = CHANNELS_PICTURE;
	picture.keys.push ( clips_key ( 0.0f, 0.0f, CLIPS_LINEAR ) );
	picture.keys.push ( clips_key ( 1.0f, 1.0f, CLIPS_LINEAR ) );
	report.expect ( animation::clips_sample ( picture, 0.9f ) == 0.0f, "pictures, frames and events always step, whatever their keys say" );

	animation::clip_track edited;

	animation::clips_key_set ( edited, clips_key ( 1.0f, 1.0f, CLIPS_LINEAR ) );
	animation::clips_key_set ( edited, clips_key ( 0.0f, 2.0f, CLIPS_LINEAR ) );
	animation::clips_key_set ( edited, clips_key ( 1.0f, 3.0f, CLIPS_LINEAR ) );
	report.expect ( edited.keys.count ( ) == 2 && edited.keys [ 0 ].time == 0.0f && edited.keys [ 1 ].value == 3.0f && animation::clips_key_remove ( edited, 0.0f ) && !animation::clips_key_remove ( edited, 0.5f ) && edited.keys.count ( ) == 1, "keys go in time order, one a time, and come out by time" );

}

void tests::clips_round_trip_bytes_and_scenes ( check& report ) {

	animation::clip_data data;
	animation::clip_track arm;
	animation::clip_track events;
	stock::list < uint8_t > bytes;
	stock::list < animation::clip_track > back;
	stock::text why;

	data.names.push ( stock::text ( "Body/Arm" ) );
	data.names.push ( stock::text ( "step" ) );
	data.length = 2.0f;
	data.rate = 24.0f;
	data.loop = false;
	arm.target = 0;
	arm.channel = CHANNELS_ANGLE;
	arm.keys.push ( clips_key ( 0.0f, 0.25f, CLIPS_BEZIER ) );
	arm.keys.push ( clips_key ( 1.5f, -1.0f, CLIPS_LINEAR ) );
	events.channel = CHANNELS_EVENT;
	events.keys.push ( clips_key ( 0.5f, 1.0f, CLIPS_STEP ) );
	data.tracks.push ( arm );
	data.tracks.push ( events );
	animation::clips_encode ( data.tracks, bytes );
	report.expect ( bytes.count ( ) == 4 + 2 * CLIPS_TRACK_BYTES + 3 * CLIPS_KEY_BYTES, "two tracks of three keys take 4 bytes, 12 for each track and 28 for each key" );
	report.expect ( animation::clips_decode ( bytes.data ( ), bytes.count ( ), 2, back, why ) && back.count ( ) == 2 && back [ 0 ].keys [ 0 ].handles [ 0 ] == 0.33333334f && back [ 1 ].keys [ 0 ].time == 0.5f && back [ 1 ].target == CLIPS_SELF, why.get ( ) );

	journal_bench bench;
	journal_bench copy;

	journal_bench_start ( bench );
	journal_bench_start ( copy );

	uint64_t id = workshop::journal_create ( bench.doc );
	world::entity one = world::scenes_find ( bench.game, id );

	report.expect ( animation::clips_write ( bench.game, one, data ), "a clip is written to a clip_2d" );

	stock::text saved = journal_text ( bench );
	uint32_t loaded = world::scenes_load ( copy.game, copy.set, "level", saved.get ( ), saved.size ( ), why );
	animation::clip_data again;

	report.expect ( loaded != SCENE_NONE && animation::clips_read ( copy.game, world::scenes_find ( copy.game, id ), again, why ), why.empty ( ) ? "the scene holding it loads again" : why.get ( ) );
	report.expect ( again.names.count ( ) == 2 && again.names [ 0 ] == "Body/Arm" && again.length == 2.0f && again.rate == 24.0f && !again.loop && again.tracks.count ( ) == 2 && again.tracks [ 0 ].keys [ 1 ].value == -1.0f && again.tracks [ 0 ].keys [ 0 ].curve == CLIPS_BEZIER, "and the clip comes back key for key" );

	stock::lines_writer out;

	world::scenes_save ( copy.game, loaded, out );
	report.expect ( stock::text ( out.out.get ( ), out.out.size ( ) ) == saved, "saving it again writes the same text" );

}

void tests::clips_refuse_damage_with_reasons ( check& report ) {

	animation::clip_track track;
	stock::list < uint8_t > good;
	stock::list < animation::clip_track > back;
	stock::text why;

	track.target = 0;
	track.channel = CHANNELS_X;
	track.keys.push ( clips_key ( 0.0f, 1.0f, CLIPS_LINEAR ) );
	track.keys.push ( clips_key ( 1.0f, 2.0f, CLIPS_LINEAR ) );
	back.push ( track );
	animation::clips_encode ( back, good );

	auto refused = [ & ] ( const stock::list < uint8_t >& bytes, int32_t names, const char* wanted ) {

		why = stock::text ( );

		bool fine = !animation::clips_decode ( bytes.data ( ), bytes.count ( ), names, back, why ) && why.find ( wanted ) >= 0;

		report.expect ( fine, stock::writer ( ).add ( "refused with a reason: " ).add ( why ).get ( ) );

	};

	auto changed = [ & ] ( int32_t offset, const void* value, int32_t size ) {

		stock::list < uint8_t > made = good;

		stock::bytes_copy ( made.data ( ) + offset, value, size );

		return made;

	};

	uint32_t many = 5000;
	uint32_t far = 7;
	uint32_t odd = 12;
	uint32_t keys = 40;
	uint32_t curve = 9;
	float back_time = 0.0f;
	float nan = stock::float_nan;
	float outside = 1.5f;
	stock::list < uint8_t > short_bytes;
	stock::list < uint8_t > long_bytes = good;

	short_bytes.push ( 1 );
	short_bytes.push ( 0 );
	long_bytes.push ( 9 );
	refused ( short_bytes, 1, "the tracks hold 2 bytes, too few for their count" );
	refused ( changed ( 0, &many, 4 ), 1, "the clip claims 5000 tracks, at most 1024" );
	refused ( changed ( 4, &far, 4 ), 1, "track 0 names line 7 of the clip's names, which has 1" );
	refused ( changed ( 8, &odd, 4 ), 1, "track 0 moves channel 12, which is not one" );
	refused ( changed ( 12, &keys, 4 ), 1, "track 0 claims 40 keys but the bytes end after 2 of them" );
	refused ( changed ( 16 + 28, &back_time, 4 ), 1, ", not after the key before it" );
	refused ( changed ( 16 + 8, &curve, 4 ), 1, "key 0 of track 0 has curve 9; curves are 0 linear, 1 step and 2 bezier" );
	refused ( changed ( 16 + 4, &nan, 4 ), 1, "key 0 of track 0 is not a number" );
	refused ( changed ( 16 + 12, &outside, 4 ), 1, "the bezier handles of key 0 of track 0 lean outside its span" );
	refused ( long_bytes, 1, "the tracks hold 1 bytes past their last key" );

	world::world game;

	world::world_start ( game );

	world::entity one = world::world_create ( game );
	animation::clip_data data;
	float zero = 0.0f;
	float fast = 500.0f;

	data.names.push ( stock::text ( "Arm" ) );
	data.tracks.push ( track );
	animation::clips_write ( game, one, data );
	report.expect ( animation::clips_read ( game, one, data, why ), "a sound clip reads" );
	stock::bytes_copy ( world::world_write ( game, one, game.types.clip_2d ) + 16, &zero, 4 );
	report.expect ( !animation::clips_read ( game, one, data, why ) && why.find ( "longer than 0 and at most 3600 seconds, this one is 0" ) >= 0, why.get ( ) );
	stock::bytes_copy ( world::world_write ( game, one, game.types.clip_2d ) + 16, &outside, 4 );
	stock::bytes_copy ( world::world_write ( game, one, game.types.clip_2d ) + 20, &fast, 4 );
	report.expect ( !animation::clips_read ( game, one, data, why ) && why.find ( "1 to 240 frames a second, this one's is 500" ) >= 0, why.get ( ) );

}

void tests::clips_animator_plays_blends_and_swaps ( check& report ) {

	world::world game;
	world::schedule plan;
	const double step [ 2 ] = { 0.1, 0.0 };

	world::world_start ( game );
	play::animating_add ( plan );
	world::schedule_build ( plan );
	stock::bytes_copy ( world::resource_add ( game, game.types.tick ), step, 16 );

	world::entity root = clips_named ( game, world::entity ( ), "Hero" );
	world::entity body = clips_named ( game, root, "Body" );
	world::entity arm = skeleton_bone ( game, body, 0.0, 0.0, 0.0f, 1.0f );
	world::entity face = skeleton_sprite ( game, 0.0, 0.0, 1.0f, 1.0f );
	world::store_handle handle;

	world::store_text_set ( game.data, handle, "Arm" );
	stock::bytes_copy ( world::world_add ( game, arm, game.types.name ), &handle, 8 );
	world::hierarchy_set_parent ( game, face, root, 5 );
	world::store_handle face_name;

	world::store_text_set ( game.data, face_name, "Face" );
	stock::bytes_copy ( world::world_add ( game, face, game.types.name ), &face_name, 8 );

	animation::clip_data wave;
	animation::clip_data rest;
	animation::clip_track turning;
	animation::clip_track swapping;
	animation::clip_track fading;

	wave.names.push ( stock::text ( "Body/Arm" ) );
	wave.names.push ( stock::text ( "Face" ) );
	wave.names.push ( stock::text ( "smile.png" ) );
	wave.names.push ( stock::text ( "frown.png" ) );
	wave.length = 1.0f;
	turning.target = 0;
	turning.channel = CHANNELS_ANGLE;
	turning.keys.push ( clips_key ( 0.0f, 0.0f, CLIPS_LINEAR ) );
	turning.keys.push ( clips_key ( 1.0f, 2.0f, CLIPS_LINEAR ) );
	swapping.target = 1;
	swapping.channel = CHANNELS_PICTURE;
	swapping.keys.push ( clips_key ( 0.0f, 2.0f, CLIPS_STEP ) );
	swapping.keys.push ( clips_key ( 0.5f, 3.0f, CLIPS_STEP ) );
	fading.target = 1;
	fading.channel = CHANNELS_ALPHA;
	fading.keys.push ( clips_key ( 0.0f, 1.0f, CLIPS_LINEAR ) );
	fading.keys.push ( clips_key ( 1.0f, 0.0f, CLIPS_LINEAR ) );
	wave.tracks.push ( turning );
	wave.tracks.push ( swapping );
	wave.tracks.push ( fading );
	rest.names.push ( stock::text ( "Body/Arm" ) );
	rest.length = 1.0f;
	turning.keys [ 0 ].value = -1.0f;
	turning.keys [ 1 ].value = -1.0f;
	rest.tracks.push ( turning );

	world::entity waving = clips_make ( game, root, wave );
	world::entity resting = clips_make ( game, root, rest );
	animation::animator_state state;

	state.clip = waving;
	world::world_add ( game, root, game.types.animator_2d );
	animation::posing_write ( game, root, state );

	for ( int32_t t = 0; t < 3; t++ )
		world::schedule_run_phase ( plan, game, world::phase::TICK, nullptr );

	float angle = 0.0f;
	float alpha = 0.0f;

	animation::channels_get ( game, arm, CHANNELS_ANGLE, angle );
	animation::channels_get ( game, face, CHANNELS_ALPHA, alpha );
	animation::posing_read ( game, root, state );
	report.expect ( stock::abs ( state.time - 0.3f ) < 1.0e-6f && stock::abs ( angle - 0.6f ) < 1.0e-5f && stock::abs ( alpha - 0.7f ) < 1.0e-5f, "three ticks of a tenth of a second play the clip three tenths in, turning the arm found by its path and fading the face" );
	report.expect ( stock::equal ( animation::channels_picture ( game, face ), "smile.png" ), "and the face shows the picture keyed at the start" );

	for ( int32_t t = 0; t < 3; t++ )
		world::schedule_run_phase ( plan, game, world::phase::TICK, nullptr );

	report.expect ( stock::equal ( animation::channels_picture ( game, face ), "frown.png" ), "past half a second the picture swaps to the next key's" );

	for ( int32_t t = 0; t < 5; t++ )
		world::schedule_run_phase ( plan, game, world::phase::TICK, nullptr );

	animation::posing_read ( game, root, state );
	report.expect ( stock::abs ( state.time - 0.1f ) < 1.0e-5f, "a looping clip wraps past its end" );

	state.next = resting;
	state.fade = 0.4f;
	state.faded = 0.0f;
	state.next_time = 0.0f;
	animation::posing_write ( game, root, state );

	for ( int32_t t = 0; t < 2; t++ )
		world::schedule_run_phase ( plan, game, world::phase::TICK, nullptr );

	animation::channels_get ( game, arm, CHANNELS_ANGLE, angle );
	report.expect ( stock::abs ( angle - ( 0.6f + ( -1.0f - 0.6f ) * 0.5f ) ) < 1.0e-4f, "half way through a cross fade each channel is half way between the two clips" );

	for ( int32_t t = 0; t < 2; t++ )
		world::schedule_run_phase ( plan, game, world::phase::TICK, nullptr );

	animation::channels_get ( game, arm, CHANNELS_ANGLE, angle );
	animation::posing_read ( game, root, state );
	report.expect ( state.clip == resting && !state.next.valid ( ) && angle == -1.0f, "when the fade is done the next clip is the clip" );

	state.playing = false;
	animation::posing_write ( game, root, state );
	world::schedule_run_phase ( plan, game, world::phase::TICK, nullptr );

	float held = state.time;

	animation::posing_read ( game, root, state );
	report.expect ( state.time == held, "a paused animator keeps its time" );

}

void tests::clips_animator_sends_events_on_frames ( check& report ) {

	world::world game;
	world::schedule plan;
	const double step [ 2 ] = { 0.25, 0.0 };

	world::world_start ( game );
	play::animating_add ( plan );
	world::schedule_build ( plan );
	stock::bytes_copy ( world::resource_add ( game, game.types.tick ), step, 16 );

	world::entity root = clips_named ( game, world::entity ( ), "Hero" );
	animation::clip_data data;
	animation::clip_track events;

	data.names.push ( stock::text ( "step" ) );
	data.names.push ( stock::text ( "land" ) );
	data.length = 1.0f;
	events.channel = CHANNELS_EVENT;
	events.keys.push ( clips_key ( 0.0f, 0.0f, CLIPS_STEP ) );
	events.keys.push ( clips_key ( 0.5f, 1.0f, CLIPS_STEP ) );
	data.tracks.push ( events );

	world::entity clip = clips_make ( game, root, data );
	animation::animator_state state;
	stock::list < uint32_t > heard;
	stock::list < float > times;

	state.clip = clip;
	world::world_add ( game, root, game.types.animator_2d );
	animation::posing_write ( game, root, state );

	for ( int32_t t = 0; t < 8; t++ ) {

		int32_t count = 0;

		world::schedule_run_phase ( plan, game, world::phase::TICK, nullptr );
		world::events_advance ( game );

		const uint8_t* got = world::events_read ( game, game.types.animation_event_2d, count );

		for ( int32_t e = 0; e < count; e++ ) {

			uint32_t key = 0;
			float time = 0.0f;
			world::entity who;

			stock::bytes_copy ( &who, got + e * TYPES_ANIMATION_EVENT_2D_SIZE, 8 );
			stock::bytes_copy ( &key, got + e * TYPES_ANIMATION_EVENT_2D_SIZE + 16, 4 );
			stock::bytes_copy ( &time, got + e * TYPES_ANIMATION_EVENT_2D_SIZE + 20, 4 );

			if ( who == root )
				heard.push ( key );

			times.push ( time );

		}

	}

	report.expect ( heard.count ( ) == 4 && heard [ 0 ] == animation::posing_key ( "step" ) && heard [ 1 ] == animation::posing_key ( "land" ) && heard [ 2 ] == animation::posing_key ( "step" ) && times [ 3 ] == 0.5f, "two seconds of a looping clip send each of its two events twice, in order, each with its key and time" );
	report.expect ( animation::posing_key ( "" ) == 0x811C9DC5u && animation::posing_key ( "a" ) == 0xE40C292Cu && animation::posing_key ( "foobar" ) == 0xBF9CF968u, "an event's key is the 32-bit FNV-1a hash of its name" );

	data.loop = false;
	animation::clips_write ( game, clip, data );
	state.time = 0.0f;
	state.clip = clip;
	animation::posing_write ( game, root, state );
	heard.clear ( );

	for ( int32_t t = 0; t < 8; t++ ) {

		int32_t count = 0;

		world::schedule_run_phase ( plan, game, world::phase::TICK, nullptr );
		world::events_advance ( game );
		world::events_read ( game, game.types.animation_event_2d, count );

		for ( int32_t e = 0; e < count; e++ )
			heard.push ( 1 );

	}

	report.expect ( heard.count ( ) == 2, "a clip that does not loop sends its events once and then holds" );

}

void tests::clips_animation_is_the_same_everywhere ( check& report ) {

	world::world game;
	world::schedule plan;
	const double step [ 2 ] = { 1.0 / 60.0, 0.0 };

	world::world_start ( game );
	play::animating_add ( plan );
	world::schedule_build ( plan );
	stock::bytes_copy ( world::resource_add ( game, game.types.tick ), step, 16 );

	world::entity root = clips_named ( game, world::entity ( ), "Hero" );
	world::entity upper = skeleton_bone ( game, root, 0.0, 0.0, 0.0f, 1.0f );
	world::entity lower = skeleton_bone ( game, upper, 1.0, 0.0, 0.0f, 1.0f );
	world::entity hand = skeleton_bone ( game, lower, 1.0, 0.0, 0.0f, 0.4f );
	world::entity target = reaching_target ( game, 1.2, 1.0 );
	world::store_handle handle;

	world::store_text_set ( game.data, handle, "Upper" );
	stock::bytes_copy ( world::world_add ( game, upper, game.types.name ), &handle, 8 );

	animation::clip_data swing;
	animation::clip_data sway;
	animation::clip_track one;
	animation::clip_key soft = clips_key ( 0.5f, 1.0f, CLIPS_BEZIER );

	swing.names.push ( stock::text ( "Upper" ) );
	swing.length = 1.0f;
	one.target = 0;
	one.channel = CHANNELS_SCALE_X;
	one.keys.push ( clips_key ( 0.0f, 1.0f, CLIPS_LINEAR ) );
	one.keys.push ( soft );
	one.keys.push ( clips_key ( 1.0f, 1.3f, CLIPS_LINEAR ) );
	swing.tracks.push ( one );
	sway = swing;
	sway.tracks [ 0 ].channel = CHANNELS_X;
	sway.length = 0.7f;

	world::entity first = clips_make ( game, root, swing );
	world::entity second = clips_make ( game, root, sway );
	animation::animator_state state;

	reaching_aim ( game, lower, target, TYPES_IK_TWO_BONE, 2, 1.0f, false );
	state.clip = first;
	world::world_add ( game, root, game.types.animator_2d );
	animation::posing_write ( game, root, state );

	uint64_t hash = 0;

	for ( int32_t tick = 0; tick < CLIPS_TESTS_TICKS; tick++ ) {

		double tips [ 4 ] = { };

		if ( tick == 40 ) {

			animation::posing_read ( game, root, state );
			state.next = second;
			state.fade = 0.3f;
			animation::posing_write ( game, root, state );

		}

		world::schedule_run_phase ( plan, game, world::phase::TICK, nullptr );
		animation::bones_tip ( game, lower, tips [ 0 ], tips [ 1 ] );
		animation::bones_tip ( game, hand, tips [ 2 ], tips [ 3 ] );
		hash = stock::hash_bytes ( tips, 32, hash );

	}

	stock::writer said;

	said.add ( "120 ticks of clips blending into each other under a reaching limb give the same bits on every system and build: " ).hex ( hash, 16 );
	report.expect ( hash == CLIPS_TESTS_HASH, said.get ( ) );

}

void tests::clips_types_match_the_sdk ( check& report ) {

	world::world game;
	code::model mirror;
	lathe::object_2d object;
	lathe::bone_2d bone;
	lathe::skin_2d skin;
	lathe::ik_2d reach;
	lathe::clip_2d clip;
	lathe::animator_2d animator;
	lathe::animation_event_2d heard;

	world::world_start ( game );
	code::model_builtins ( mirror );

	const int32_t types [ 7 ] = { game.types.object_2d, game.types.bone_2d, game.types.skin_2d, game.types.ik_2d, game.types.clip_2d, game.types.animator_2d, game.types.animation_event_2d };
	const void* looks [ 7 ] = { &object, &bone, &skin, &reach, &clip, &animator, &heard };
	const int32_t sizes [ 7 ] = { static_cast < int32_t > ( sizeof ( object ) ), static_cast < int32_t > ( sizeof ( bone ) ), static_cast < int32_t > ( sizeof ( skin ) ), static_cast < int32_t > ( sizeof ( reach ) ), static_cast < int32_t > ( sizeof ( clip ) ), static_cast < int32_t > ( sizeof ( animator ) ), static_cast < int32_t > ( sizeof ( heard ) ) };

	for ( int32_t t = 0; t < 7; t++ ) {

		const world::type_record* record = world::types_at ( game.types, types [ t ] );
		bool same = record && record->size == sizes [ t ];
		int32_t found = record ? code::model_find_type ( mirror, stock::text ( stock::writer ( ).add ( "lathe::" ).add ( record->name ).get ( ) ), stock::text ( ) ) : MODEL_NONE;
		bool mirrored = found >= 0 && mirror.types [ found ].builtin && mirror.types [ found ].fields.count ( ) == record->fields.count ( );

		for ( int32_t f = 0; same && f < record->fields.count ( ); f++ ) {

			const world::field_record& field = record->fields [ f ];
			int32_t bytes = world::field_bytes ( game.types, field );

			same = field.kind == world::field_kind::ENTITY || field.kind == world::field_kind::TEXT || field.kind == world::field_kind::BUFFER || stock::bytes_equal ( record->defaults.data ( ) + field.offset, static_cast < const uint8_t* > ( looks [ t ] ) + field.offset, bytes );
			mirrored = mirrored && mirror.types [ found ].fields [ f ].name == field.name && mirror.types [ found ].fields [ f ].count == field.count;

		}

		report.expect ( same, stock::writer ( ).add ( record ? record->name.get ( ) : "a type" ).add ( " has the SDK's size and defaults" ).get ( ) );
		report.expect ( mirrored, stock::writer ( ).add ( record ? record->name.get ( ) : "a type" ).add ( " is in the reflection mirror with its fields" ).get ( ) );

	}

	report.expect ( __builtin_offsetof ( lathe::skin_2d, columns ) == 80 && __builtin_offsetof ( lathe::ik_2d, flip ) == 28 && __builtin_offsetof ( lathe::clip_2d, loop ) == 24 && __builtin_offsetof ( lathe::animator_2d, playing ) == 36 && __builtin_offsetof ( lathe::object_2d, shape ) == 32, "fields sit where the engine keeps them" );
	report.expect ( lathe::event_key ( "foobar" ) == animation::posing_key ( "foobar" ) && lathe::event_key ( "step" ) == animation::posing_key ( "step" ), "game code's event keys are the engine's" );

}

void tests::clips_game_code_drives_animators ( check& report ) {

	code::model made;
	code::problems problems;
	const char* header =
		"#pragma once\n"
		"#include \"lathe.h\"\n"
		"namespace game {\n"
		"struct [[lathe::component]] hero { lathe::entity idle; lathe::entity walk; };\n"
		"}\n";
	const char* code =
		"#include \"game.h\"\n"
		"namespace game {\n"
		"[[lathe::system ( tick )]]\n"
		"void hero_walks ( lathe::query < lathe::animator_2d&, const hero& > heroes, const lathe::input& keys ) { }\n"
		"[[lathe::system ( after_tick )]]\n"
		"void hero_steps ( lathe::events < lathe::animation_event_2d > heard, lathe::query < const lathe::bone_2d&, lathe::ik_2d& > reaching ) { }\n"
		"}\n";

	if ( !report.expect ( generator_build ( header, code, made, problems ) && problems.errors == 0 && made.systems.count ( ) == 2, "systems may take animators, bones, IK and animation events" ) )
		return;

	int32_t animators = code::model_find_type ( made, stock::text ( "lathe::animator_2d" ), stock::text ( ) );
	int32_t events = code::model_find_type ( made, stock::text ( "lathe::animation_event_2d" ), stock::text ( ) );
	int32_t bones = code::model_find_type ( made, stock::text ( "lathe::bone_2d" ), stock::text ( ) );
	int32_t reaching = code::model_find_type ( made, stock::text ( "lathe::ik_2d" ), stock::text ( ) );
	const code::model_system& walks = made.systems [ 0 ];
	const code::model_system& steps = made.systems [ 1 ];
	bool writes_animators = false;
	bool reads_bones = false;
	bool writes_reaching = false;

	for ( const code::model_term& term : walks.parameters [ 0 ].terms )
		writes_animators = writes_animators || ( term.type == animators && term.write );

	for ( const code::model_term& term : steps.parameters [ 1 ].terms ) {

		reads_bones = reads_bones || ( term.type == bones && !term.write );
		writes_reaching = writes_reaching || ( term.type == reaching && term.write );

	}

	report.expect ( animators >= 0 && writes_animators, "a query writes animators" );
	report.expect ( events >= 0 && steps.parameters [ 0 ].kind == code::parameter_kind::EVENTS && steps.parameters [ 0 ].type == events, "animation events are read like any event" );
	report.expect ( reads_bones && writes_reaching, "and bones and reaching goals are queried as written" );

}

void tests::clips_tests ( suite& into ) {

	into.add ( "clips_sample_linear_step_and_bezier_exactly", clips_sample_linear_step_and_bezier_exactly );
	into.add ( "clips_round_trip_bytes_and_scenes", clips_round_trip_bytes_and_scenes );
	into.add ( "clips_refuse_damage_with_reasons", clips_refuse_damage_with_reasons );
	into.add ( "clips_animator_plays_blends_and_swaps", clips_animator_plays_blends_and_swaps );
	into.add ( "clips_animator_sends_events_on_frames", clips_animator_sends_events_on_frames );
	into.add ( "clips_animation_is_the_same_everywhere", clips_animation_is_the_same_everywhere );
	into.add ( "clips_types_match_the_sdk", clips_types_match_the_sdk );
	into.add ( "clips_game_code_drives_animators", clips_game_code_drives_animators );

}