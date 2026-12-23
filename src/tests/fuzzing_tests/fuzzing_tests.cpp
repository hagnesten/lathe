#include "tests/fuzzing_tests/fuzzing_tests.h"
#include "input/moments/moments.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "world/binary/binary.h"
#include "world/resources/resources.h"

constinit int32_t tests::fuzzing_outside = 0;

bool tests::fuzzing_bench::open ( check& report, code::module_entry entry ) {

	stock::list < uint8_t > bytes;
	stock::text why;
	play::play_state played;

	world::world_start ( authored );
	world::world_create_with ( authored, &authored.types.position, 1 );
	modules.push ( entry );

	if ( !report.expect ( world::binary_write ( authored, bytes ) && play::play_open ( played, bytes.data ( ), bytes.count ( ), modules, false ), played.problem.get ( ) ) )
		return false;

	played.playing = true;
	world::resource_add ( *played.in, played.in->types.input );

	if ( !report.expect ( play::recording_start ( played, why ), why.get ( ) ) )
		return false;

	for ( int32_t t = 0; t < 120; t++ ) {

		lathe::input given;

		given.move.x = t < 60 ? 1.0f : -1.0f;
		given.buttons = t % 20 == 5 ? FUZZING_JUMP : t % 20 == 15 ? FUZZING_DUCK : 0u;
		given.pressed = given.buttons;
		input::moments_plain ( given );

		if ( !report.expect ( play::play_run_tick ( played, &given ), played.problem.get ( ) ) )
			return false;

		play::recording_note ( played, given );

	}

	tape = stock::move ( played.tape );
	wish.from = &tape;
	wish.authored = &authored;
	wish.modules = &modules;
	wish.runs = 40;
	wish.buttons = play::fuzzing_buttons ( tape );

	return report.same ( wish.buttons, FUZZING_JUMP | FUZZING_DUCK, "the recording presses two buttons, never both at once" );

}

void tests::fuzzing_moves ( world::system_context& context ) {

	world::world& in = *context.in;
	const lathe::input& given = *reinterpret_cast < const lathe::input* > ( world::resource_read ( in, in.types.input ) );
	world::entity one = { 0, in.entities.slots [ 0 ].generation };
	lathe::position& at = *reinterpret_cast < lathe::position* > ( world::world_write ( in, one, in.types.position ) );

	at.value.x += static_cast < double > ( given.move.x );
	at.value.y += ( given.pressed & FUZZING_JUMP ) != 0 ? 1.0 : 0.0;

}

void tests::fuzzing_breaks ( world::system_context& context ) {

	world::world& in = *context.in;
	const lathe::input& given = *reinterpret_cast < const lathe::input* > ( world::resource_read ( in, in.types.input ) );
	world::entity one = { 0, in.entities.slots [ 0 ].generation };

	if ( ( given.buttons & FUZZING_JUMP ) != 0 && ( given.buttons & FUZZING_DUCK ) != 0 )
		reinterpret_cast < lathe::position* > ( world::world_write ( in, one, in.types.position ) )->value.z = __builtin_nan ( "" );

}

void tests::fuzzing_strays ( world::system_context& context ) {

	world::world& in = *context.in;
	world::entity one = { 0, in.entities.slots [ 0 ].generation };

	reinterpret_cast < lathe::position* > ( world::world_write ( in, one, in.types.position ) )->value.z = static_cast < double > ( fuzzing_outside++ );

}

int32_t tests::fuzzing_sound ( lathe::registry* into ) {

	world::system_record moves;

	moves.name = stock::text ( "test_moves" );
	moves.run = fuzzing_moves;
	world::schedule_add ( *code::module_host_of ( into )->plan, moves );

	return 0;

}

int32_t tests::fuzzing_broken ( lathe::registry* into ) {

	world::system_record breaks;

	fuzzing_sound ( into );
	breaks.name = stock::text ( "test_breaks" );
	breaks.run = fuzzing_breaks;
	world::schedule_add ( *code::module_host_of ( into )->plan, breaks );

	return 0;

}

int32_t tests::fuzzing_stray ( lathe::registry* into ) {

	world::system_record strays;

	fuzzing_sound ( into );
	strays.name = stock::text ( "test_strays" );
	strays.run = fuzzing_strays;
	world::schedule_add ( *code::module_host_of ( into )->plan, strays );

	return 0;

}

void tests::fuzzing_finds_a_press_that_breaks_the_game ( check& report ) {

	fuzzing_bench sound;
	fuzzing_bench broken;
	play::fuzz_found again;

	if ( !sound.open ( report, fuzzing_sound ) || !broken.open ( report, fuzzing_broken ) )
		return;

	play::fuzzing_search ( sound.wish, sound.found );
	report.expect ( sound.found.fine && sound.found.runs == 40, sound.found.problem.empty ( ) ? "a game with no fault holds through every run" : sound.found.problem.get ( ) );
	play::fuzzing_search ( broken.wish, broken.found );
	report.expect ( !broken.found.fine && broken.found.runs > 0 && broken.found.problem.starts ( "position.value.z is no number after tick " ), broken.found.problem.empty ( ) ? "both buttons at once break the game" : broken.found.problem.get ( ) );

	world::replay_check checked = play::recording_check ( broken.found.tape, &broken.authored, broken.wish.time, broken.modules );

	report.expect ( checked.fine && checked.ticks == world::replay_ticks ( broken.found.tape ) && !broken.found.tape.reels.empty ( ), checked.problem.empty ( ) ? "the run that broke it is a recording that ends on the bad tick" : checked.problem.get ( ) );
	play::fuzzing_search ( broken.wish, again );
	report.expect ( again.runs == broken.found.runs && again.problem == broken.found.problem, "and the same seed finds it again" );

}

void tests::fuzzing_finds_what_is_kept_outside_the_world ( check& report ) {

	fuzzing_bench bench;

	fuzzing_outside = 0;

	if ( !bench.open ( report, fuzzing_stray ) )
		return;

	play::fuzzing_search ( bench.wish, bench.found );
	report.expect ( !bench.found.fine && bench.found.runs == 0 && bench.found.problem == "the same input made another world on tick 1 when it was played again", bench.found.problem.empty ( ) ? "a count kept outside the world shows at once" : bench.found.problem.get ( ) );

}

void tests::fuzzed_input_stays_like_a_players ( check& report ) {

	fuzzing_bench bench;
	int32_t differ = 0;
	int32_t presses = 0;
	int32_t moves = 0;
	int32_t odd = 0;

	if ( !bench.open ( report, fuzzing_sound ) )
		return;

	for ( uint64_t run = 0; run < 200; run++ ) {

		stock::random_state dice = stock::random_seeded ( 7, run );
		world::world_replay made;
		uint32_t before = 0;

		play::fuzzing_vary ( bench.tape, FUZZING_JUMP | FUZZING_DUCK, dice, made );
		differ += stock::bytes_equal ( made.inputs.data ( ), bench.tape.inputs.data ( ), made.inputs.count ( ) ) ? 0 : 1;

		for ( int32_t t = 0; t < 120; t++ ) {

			lathe::input one;

			stock::bytes_copy ( &one, made.inputs.data ( ) + t * static_cast < int32_t > ( sizeof ( one ) ), sizeof ( one ) );
			presses += one.pressed == ( one.buttons & ~before ) ? 0 : 1;
			moves += stock::abs ( one.move.x ) <= 1.0f && stock::abs ( one.move.y ) <= 1.0f && stock::abs ( one.aim.x ) <= LATHE_PI ? 0 : 1;
			odd += ( one.buttons & ~( FUZZING_JUMP | FUZZING_DUCK ) ) == 0 && one.event_count <= 2 ? 0 : 1;
			before = one.buttons;

		}

	}

	report.expect ( differ > 190, "nearly every run changes something" );
	report.same ( presses, 0, "a button is pressed on the tick it goes down and on no other" );
	report.same ( moves, 0, "sticks and aim stay in their range" );
	report.same ( odd, 0, "and only the game's own buttons are used" );

}

void tests::fuzzing_tests ( suite& into ) {

	into.add ( "fuzzing_finds_a_press_that_breaks_the_game", fuzzing_finds_a_press_that_breaks_the_game );
	into.add ( "fuzzing_finds_what_is_kept_outside_the_world", fuzzing_finds_what_is_kept_outside_the_world );
	into.add ( "fuzzed_input_stays_like_a_players", fuzzed_input_stays_like_a_players );

}