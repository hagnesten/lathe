#include "tests/takes_tests/takes_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/animator_tests/animator_tests.h"
#include "fonts/builtin/pixel/pixel.h"
#include "world/lines/lines.h"
#include "world/cells/cells.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void tests::takes_start ( takes_bench& made ) {

	journal_bench_start ( made.bench );
	workshop::actions_builtin ( made.registry );
	made.at.doc = &made.bench.doc;
	fonts::pixel_font_open ( made.bytes, made.font );
	made.cart = workshop::journal_create ( made.bench.doc );
	made.lamp = workshop::journal_create ( made.bench.doc );
	workshop::journal_set ( made.bench.doc, made.cart, "name.value", "\"Cart\"" );
	workshop::journal_set ( made.bench.doc, made.cart, "position.value", "0 0 0" );
	workshop::journal_set ( made.bench.doc, made.cart, "mesh_3d.shape", "0" );
	workshop::journal_add ( made.bench.doc, made.cart, "rotation" );
	workshop::journal_set ( made.bench.doc, made.lamp, "name.value", "\"Lamp\"" );
	workshop::journal_set ( made.bench.doc, made.lamp, "light_3d.intensity", "1" );
	workshop::journal_move ( made.bench.doc, made.lamp, made.cart, 0 );
	workshop::shell_start ( made.made, &made.bench.doc, made.registry, made.at, &made.font, true );
	made.made.selected = made.cart;
	shell_frame_point ( made.made, 0.0f, 0.0f, false );
	takes_run ( made, "play_start" );

}

bool tests::takes_run ( takes_bench& made, const char* line ) {

	return workshop::actions_command ( made.registry, *made.made.at, line ).fine;

}

void tests::takes_step_to ( takes_bench& made, int64_t tick ) {

	while ( made.made.play.ticks < tick ) {

		world::world& played = *made.made.play.in;
		world::entity cart = world::scenes_find ( played, made.cart );
		world::entity lamp = world::scenes_find ( played, made.lamp );
		double now = static_cast < double > ( made.made.play.ticks + 1 );
		lathe::position place;
		lathe::rotation turn;
		lathe::light_3d light;

		world::cells_read ( played, cart, played.types.position, place );
		world::cells_read ( played, cart, played.types.rotation, turn );
		world::cells_read ( played, lamp, played.types.light_3d, light );

		stock::quaternion turned = stock::from_euler ( 0.0f, static_cast < float > ( now ) * 0.05f, 0.0f );

		place.value.x = stock::min ( now, 30.0 ) * 0.1;
		stock::bytes_copy ( &turn, &turned, sizeof ( turned ) );
		light.intensity = now < 30.0 ? 1.0f : 5.0f;
		world::cells_put ( played, cart, played.types.position, place );
		world::cells_put ( played, cart, played.types.rotation, turn );
		world::cells_put ( played, lamp, played.types.light_3d, light );

		if ( !takes_run ( made, "play_step ticks=1" ) )
			return;

	}

}

const animation::clip_track* tests::takes_track ( const animation::clip_data& data, const char* channel ) {

	for ( const animation::clip_track& track : data.tracks )
		if ( stock::equal ( animation::clips_channel_name ( data, track.channel ), channel ) )
			return &track;

	return nullptr;

}

bool tests::takes_clip ( const takes_bench& made, animation::clip_data& data ) {

	stock::text why;

	return made.made.animation.clip && animation::clips_read ( made.bench.game, world::scenes_find ( made.bench.game, made.made.animation.clip ), data, why );

}

void tests::takes_record_play_into_one_clip ( check& report ) {

	takes_bench made;
	animation::clip_data data;

	takes_start ( made );

	stock::text before = journal_text ( made.bench );
	int32_t steps = made.bench.doc.steps.count ( );
	stock::text place ( stock::writer ( ).add ( "play_take id=@" ).natural ( made.cart ).add ( " fields=position name=Roll" ).get ( ) );
	stock::text light ( stock::writer ( ).add ( "play_take id=@" ).natural ( made.cart ).add ( " fields=light_3d.intensity below=true" ).get ( ) );
	stock::text alone ( stock::writer ( ).add ( "play_take id=@" ).natural ( made.cart ).add ( " fields=light_3d.intensity" ).get ( ) );
	stock::text nothing ( stock::writer ( ).add ( "play_take id=@" ).natural ( made.cart ).add ( " fields=name" ).get ( ) );

	if ( !report.expect ( made.made.play.playing && takes_run ( made, place.get ( ) ), "recording a component starts while the game plays" ) )
		return;

	report.expect ( !takes_run ( made, nothing.get ( ) ) && made.made.takes.count ( ) == 1 && made.made.takes [ 0 ].fields.count ( ) == 1, "a component without numbers is refused and leaves the take alone" );
	report.expect ( takes_run ( made, stock::writer ( ).add ( "play_take id=@" ).natural ( made.lamp ).add ( " fields=light_3d.intensity name=Glow" ).get ( ) ), "a second entity gets a clip of its own" );
	report.expect ( !takes_run ( made, alone.get ( ) ), "fields the entity does not have are refused" );
	report.expect ( takes_run ( made, light.get ( ) ), "unless something below it has them" );
	takes_step_to ( made, 60 );
	report.expect ( journal_text ( made.bench ) == before && made.bench.doc.steps.count ( ) == steps, "nothing is written to the scene while it plays" );
	takes_run ( made, "play_stop" );
	report.expect ( made.bench.doc.steps.count ( ) == steps + 1 && made.made.takes.empty ( ), "stopping writes both clips as one step" );

	if ( !report.expect ( takes_clip ( made, data ), "and opens the last of them in the Animation view" ) )
		return;

	const animation::clip_track* glow = takes_track ( data, "light_3d.intensity" );

	report.expect ( glow && glow->keys.count ( ) >= 2 && glow->keys.count ( ) <= 4 && stock::abs ( data.length - 1.0f ) < 0.001f && !data.loop, "it is as long as was recorded, and holds few keys" );
	report.expect ( glow && animation::clips_sample ( *glow, 0.3f ) == 1.0f && animation::clips_sample ( *glow, 0.8f ) == 5.0f, "with the values the game had" );

	const world::entity* children = nullptr;
	world::entity cart = world::scenes_find ( made.bench.game, made.cart );
	int32_t count = world::hierarchy_children ( made.bench.game, cart, children );
	stock::text why;
	bool found = false;

	for ( int32_t c = 0; c < count; c++ ) {

		if ( !animation::clips_is ( made.bench.game, children [ c ] ) || !animation::clips_read ( made.bench.game, children [ c ], data, why ) )
			continue;

		const animation::clip_track* x = takes_track ( data, "position.value.x" );

		report.expect ( !takes_track ( data, "position.value.y" ) && !takes_track ( data, "position.value.z" ), "what never changed has no track" );

		const animation::clip_track* below = takes_track ( data, "light_3d.intensity" );

		found = true;
		report.expect ( below && below->target < static_cast < uint32_t > ( data.names.count ( ) ) && data.names [ static_cast < int32_t > ( below->target ) ] == "Lamp", "the lamp below it is in the same clip, by its name" );
		report.expect ( x && x->keys.count ( ) >= 3 && x->keys.count ( ) <= 4 && stock::abs ( animation::clips_sample ( *x, 0.25f ) - 1.5f ) < 0.02f && stock::abs ( animation::clips_sample ( *x, 0.9f ) - 3.0f ) < 0.02f, "a steady move and a stop are left with keys at their corners only" );

	}

	report.expect ( found, "the cart's clip is under the cart" );
	report.expect ( journal_text ( made.bench ).find ( "animator_2d.clip none" ) >= 0 && journal_text ( made.bench ).find ( "animator_2d.clip @" ) < 0, "a recorded clip does not start to play by itself" );
	takes_run ( made, "edit_undo" );
	report.expect ( journal_text ( made.bench ) == before, "undo takes both back" );

}

void tests::takes_forget_what_a_rewind_takes_back ( check& report ) {

	takes_bench made;
	animation::clip_data data;

	takes_start ( made );
	takes_run ( made, stock::writer ( ).add ( "play_take id=@" ).natural ( made.cart ).add ( " fields=position" ).get ( ) );
	takes_step_to ( made, 60 );
	report.expect ( takes_run ( made, "play_rewind tick=20" ), "the game goes back" );
	takes_run ( made, "play_stop" );

	if ( !report.expect ( takes_clip ( made, data ), "the take is still written" ) )
		return;

	report.expect ( stock::abs ( data.length - 20.0f / 60.0f ) < 0.001f, stock::writer ( ).add ( "and ends at the tick the game went back to, " ).real ( data.length ).get ( ) );

	bool inside = true;

	for ( const animation::clip_track& track : data.tracks )
		for ( const animation::clip_key& key : track.keys )
			inside = inside && key.time <= data.length + 0.001f;

	report.expect ( inside, "with no key after it" );

}

void tests::takes_turns_stay_on_the_near_reading ( check& report ) {

	takes_bench made;
	animation::clip_data data;

	takes_start ( made );
	takes_run ( made, stock::writer ( ).add ( "play_take id=@" ).natural ( made.cart ).add ( " fields=rotation" ).get ( ) );
	takes_step_to ( made, 120 );
	takes_run ( made, "play_stop" );

	if ( !report.expect ( takes_clip ( made, data ), "a tumbling cart is recorded" ) )
		return;

	const animation::clip_track* yaw = takes_track ( data, "rotation.value.yaw" );
	const animation::clip_track* pitch = takes_track ( data, "rotation.value.pitch" );
	const animation::clip_track* roll = takes_track ( data, "rotation.value.roll" );

	if ( !report.expect ( yaw && pitch && roll, "as yaw, pitch and roll" ) )
		return;

	float worst = 0.0f;

	for ( int32_t t = 2; t < 240; t++ ) {

		float time = static_cast < float > ( t ) / 120.0f;
		stock::quaternion wanted = stock::from_euler ( 0.0f, time * 3.0f, 0.0f );
		stock::quaternion got = stock::from_euler ( animation::clips_sample ( *yaw, time ), animation::clips_sample ( *pitch, time ), animation::clips_sample ( *roll, time ) );

		worst = stock::max ( worst, animator_turn_gap ( wanted, got ) );

	}

	report.expect ( worst < 0.03f, stock::writer ( ).add ( "six radians of pitch play back without a flip on the way, at most " ).real ( worst ).add ( " radians off" ).get ( ) );
	report.expect ( pitch->keys.count ( ) < 12, stock::writer ( ).add ( "in " ).number ( pitch->keys.count ( ) ).add ( " keys instead of 61" ).get ( ) );

}

void tests::takes_keys_thin_to_the_corners ( check& report ) {

	animation::clip_track line;
	animation::clip_track flags;

	for ( int32_t k = 0; k <= 100; k++ ) {

		animation::clip_key key;

		key.time = static_cast < float > ( k ) * 0.01f;
		key.value = k <= 50 ? static_cast < float > ( k ) : static_cast < float > ( 100 - k );
		line.keys.push ( key );
		key.value = k < 40 ? 0.0f : 1.0f;
		key.curve = CLIPS_STEP;
		flags.keys.push ( key );

	}

	report.same ( workshop::takes_thin ( line, 0.01f ), 98, "a tent of 101 keys loses 98" );
	report.expect ( line.keys.count ( ) == 3 && line.keys [ 1 ].value == 50.0f, "and keeps its ends and its top" );
	report.same ( workshop::takes_thin ( flags, 0.01f ), 99, "a switch loses all but two keys" );
	report.expect ( flags.keys.count ( ) == 2 && stock::abs ( flags.keys [ 1 ].time - 0.4f ) < 0.0001f && flags.keys [ 1 ].value == 1.0f, "a switch keeps the start and the moment it changed" );

}

void tests::takes_button_records_a_component ( check& report ) {

	takes_bench made;

	takes_start ( made );
	shell_frame_point ( made.made, 0.0f, 0.0f, false );

	if ( !report.expect ( shell_node ( made.made, gui::node_kind::BUTTON, "Record into a clip" ), "while playing, a component's header has a record button" ) )
		return;

	shell_click ( made.made, gui::node_kind::BUTTON, "Record into a clip" );
	shell_frame_point ( made.made, 0.0f, 0.0f, false );
	report.expect ( made.made.takes.count ( ) == 1 && shell_node ( made.made, gui::node_kind::BUTTON, "Stop recording" ), made.made.status.get ( ) );
	shell_click ( made.made, gui::node_kind::BUTTON, "Stop recording" );
	shell_frame_point ( made.made, 0.0f, 0.0f, false );
	report.expect ( made.made.takes.count ( ) == 1 && !made.made.takes [ 0 ].fields [ 0 ].going && !shell_node ( made.made, gui::node_kind::BUTTON, "Stop recording" ), "clicking it again stops" );
	takes_run ( made, "play_stop" );
	report.expect ( !made.made.play.playing && !shell_node ( made.made, gui::node_kind::BUTTON, "Stop recording" ), "and stopping play ends every take" );

}

void tests::takes_tests ( suite& into ) {

	into.add ( "takes_record_play_into_one_clip", takes_record_play_into_one_clip );
	into.add ( "takes_forget_what_a_rewind_takes_back", takes_forget_what_a_rewind_takes_back );
	into.add ( "takes_turns_stay_on_the_near_reading", takes_turns_stay_on_the_near_reading );
	into.add ( "takes_keys_thin_to_the_corners", takes_keys_thin_to_the_corners );
	into.add ( "takes_button_records_a_component", takes_button_records_a_component );

}