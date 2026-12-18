#include "tests/scenes_tests/scenes_tests.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

uint32_t tests::scenes_test_build ( world::world& game, world::scene_set& set, scene_test_types& types ) {

	types = scene_test_register ( game );
	world::scenes_start ( set, 9 );

	uint32_t number = world::scenes_open ( set, "level" );

	scene_test_fill ( game, types );

	for ( int32_t index = 0; index < game.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( game.entities, static_cast < uint32_t > ( index ) );

		if ( one.valid ( ) )
			world::scenes_adopt ( game, set, one, number );

	}

	return number;

}

stock::text tests::scenes_test_text ( const world::world& game, uint32_t scene ) {

	stock::lines_writer out;

	world::scenes_save ( game, scene, out );

	return stock::text ( out.out.get ( ), out.out.size ( ) );

}

bool tests::scenes_test_ascending ( const stock::text& text ) {

	stock::lines_document document;
	uint64_t last = 0;
	int32_t seen = 0;

	if ( !stock::lines_read ( text.get ( ), text.size ( ), document ) )
		return false;

	for ( int32_t line = 1; line < stock::lines_count ( document ); line++ ) {

		if ( !stock::lines_word_is ( document, line, 1, "entity" ) )
			continue;

		uint64_t id = stock::lines_token_at ( document, line, 0 )->reference;

		if ( seen > 0 && id <= last )
			return false;

		last = id;
		seen++;

	}

	return seen > 0;

}

stock::text tests::scenes_test_without ( const stock::text& text, uint64_t id ) {

	stock::writer head;
	stock::writer kept;
	int32_t start = 0;

	head.letter ( '@' ).natural ( id ).letter ( ' ' );

	for ( int32_t at = 0; at <= text.size ( ); at++ ) {

		if ( at < text.size ( ) && text [ at ] != '\n' )
			continue;

		stock::text line = text.part ( start, at - start );

		if ( !line.starts ( head.get ( ) ) ) {

			kept.add ( line );

			if ( at < text.size ( ) )
				kept.letter ( '\n' );

		}

		start = at + 1;

	}

	return stock::text ( kept.get ( ), kept.size ( ) );

}

void tests::scenes_keep_ids_through_saves ( check& report ) {

	world::world first;
	world::world second;
	world::scene_set made;
	world::scene_set loaded;
	scene_test_types types;
	stock::text why;
	uint32_t number = scenes_test_build ( first, made, types );
	stock::text written = scenes_test_text ( first, number );

	report.expect ( world::scenes_count ( first, number ) == 3 && scenes_test_ascending ( written ), "three entities are written in the order of their stable ids" );

	scene_test_register ( second );
	world::scenes_start ( loaded, 10 );

	uint32_t again = world::scenes_load ( second, loaded, "level", written.get ( ), written.size ( ), why );

	report.expect ( again != SCENE_NONE, why.empty ( ) ? "the scene loads into another world" : why.get ( ) );

	stock::text rewritten = scenes_test_text ( second, again );

	report.expect ( rewritten == written.get ( ), "and saves to the same text" );

	bool found = true;

	for ( int32_t index = 0; index < first.entities.slots.count ( ); index++ ) {

		world::entity one = world::entities_at ( first.entities, static_cast < uint32_t > ( index ) );

		if ( one.valid ( ) )
			found = found && world::scenes_find ( second, world::scene_key ( first, one ) ).valid ( );

	}

	report.expect ( found && world::scenes_named ( loaded, "level" ) == again, "every id is found again, and the scene by its name" );

	stock::text plain = scene_text ( first );

	report.expect ( plain == written.get ( ), "the whole world writes the same, since every entity is in the one scene" );

}

void tests::scenes_change_only_the_lines_that_changed ( check& report ) {

	world::world game;
	world::scene_set set;
	scene_test_types types;
	uint32_t number = scenes_test_build ( game, set, types );
	stock::text before = scenes_test_text ( game, number );
	world::entity added = world::scenes_create ( game, set, number );
	uint8_t* health = world::world_add ( game, added, types.base.health );
	float amount = 7.0f;

	stock::bytes_copy ( health + 4, &amount, 4 );

	stock::text after = scenes_test_text ( game, number );
	uint64_t id = world::scene_key ( game, added );

	report.expect ( scenes_test_ascending ( after ) && after.size ( ) > before.size ( ), "a new entity takes its place by id" );
	report.expect ( scenes_test_without ( after, id ) == before.get ( ), "and the file changes only by the new entity's lines" );

	world::entity first = world::entities_at ( game.entities, 0 );
	uint8_t* changed = world::world_write ( game, first, types.base.health );

	amount = 2.5f;
	stock::bytes_copy ( changed + 4, &amount, 4 );

	stock::text edited = scenes_test_text ( game, number );

	report.same ( scene_lines_differing ( after.get ( ), edited.get ( ) ), 1, "changing one field changes one line" );

	world::world_destroy ( game, added );
	report.expect ( scenes_test_text ( game, number ) == scenes_test_without ( edited, id ).get ( ), "removing an entity removes only its lines" );

}

void tests::scenes_load_several_at_once ( check& report ) {

	world::world source;
	world::scene_set made;
	scene_test_types types;
	uint32_t number = scenes_test_build ( source, made, types );
	stock::text level = scenes_test_text ( source, number );
	world::entity third = world::entities_at ( source.entities, 2 );
	stock::writer extra;

	extra.add ( "lathe scene 1\n@77 entity\n@77 aim.target @" ).natural ( world::scene_key ( source, third ) ).add ( "\n@77 aim.steps 4 5 6\n" );

	world::world game;
	world::scene_set set;
	stock::text why;

	scene_test_register ( game );
	world::scenes_start ( set, 11 );

	uint32_t a = world::scenes_load ( game, set, "level", level.get ( ), level.size ( ), why );
	uint32_t b = world::scenes_load ( game, set, "extra", extra.get ( ), extra.size ( ), why );

	report.expect ( a != SCENE_NONE && b != SCENE_NONE && a != b, why.empty ( ) ? "two scenes load into one world" : why.get ( ) );
	report.expect ( world::scenes_count ( game, a ) == 3 && world::scenes_count ( game, b ) == 1, "each keeps its own entities" );

	world::entity holder = world::scenes_find ( game, 77 );
	world::entity target = world::scenes_find ( game, world::scene_key ( source, third ) );
	world::entity linked;
	const uint8_t* aim = holder.valid ( ) ? world::world_read ( game, holder, types.aim ) : nullptr;

	if ( aim )
		stock::bytes_copy ( &linked, aim, 8 );

	report.expect ( target.valid ( ) && linked == target, "a link from one scene to another resolves by stable id" );
	report.expect ( scenes_test_text ( game, b ) == extra.get ( ) && scenes_test_text ( game, a ) == level.get ( ), "each scene saves only its own entities, unchanged" );

	report.same ( world::scenes_unload ( game, set, b ), 1, "unloading a scene destroys its entities" );
	report.expect ( world::scenes_count ( game, a ) == 3 && world::world_count ( game ) == 3, "and leaves the others" );

	uint32_t twice = world::scenes_load ( game, set, "level", level.get ( ), level.size ( ), why );

	report.expect ( twice == SCENE_NONE && why.find ( "already loaded" ) >= 0 && world::world_count ( game ) == 3, "a scene loaded twice is refused and nothing of it stays" );

	report.same ( world::scenes_unload ( game, set, a ), 3, "the first scene unloads" );
	report.same ( world::world_count ( game ), 0, "leaving an empty world" );

	uint32_t alone = world::scenes_load ( game, set, "extra", extra.get ( ), extra.size ( ), why );

	report.expect ( alone == SCENE_NONE && why.find ( "any loaded scene" ) >= 0 && world::world_count ( game ) == 0, "a link to a scene that is not loaded is refused" );

	uint32_t back = world::scenes_load ( game, set, "level", level.get ( ), level.size ( ), why );

	report.expect ( back != SCENE_NONE && scenes_test_text ( game, back ) == level.get ( ), "and the first scene loads again as it was" );

}

void tests::scenes_tests ( suite& into ) {

	into.add ( "scenes_keep_ids_through_saves", scenes_keep_ids_through_saves );
	into.add ( "scenes_change_only_the_lines_that_changed", scenes_change_only_the_lines_that_changed );
	into.add ( "scenes_load_several_at_once", scenes_load_several_at_once );

}