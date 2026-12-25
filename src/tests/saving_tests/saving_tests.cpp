#include "tests/saving_tests/saving_tests.h"
#include "play/recording/recording.h"
#include "play/session/session.h"
#include "world/cells/cells.h"
#include "world/layouts/rows/rows.h"
#include "world/lines/lines.h"
#include "world/links/hierarchy/hierarchy.h"
#include "world/snapshots/snapshots.h"
#include "stock/essentials/basics/basics.h"
#include "stock/strings/writer/writer.h"

const char* const saving_scene =
	"lathe scene 1\n"
	"@1 entity\n@1 name.value \"Player\"\n@1 position.value 1.0 2.0 3.0\n"
	"@2 entity\n@2 position.value 0.5 0.0 0.0\n@2 parent.entity @1\n@2 parent.order 0\n"
	"@3 entity\n@3 name.value \"Door\"\n@3 position.value 10.0 0.0 0.0\n";

bool tests::saving_house ( check& report, world::world& game, world::scene_set& set ) {

	stock::text why;

	world::world_start ( game );
	world::scenes_start ( set, 1 );

	return report.expect ( world::scenes_load ( game, set, "house.scene", saving_scene, stock::length ( saving_scene ), why ) != SCENE_NONE, why.empty ( ) ? "a house is loaded" : why.get ( ) );

}

void tests::saves_come_back_to_the_same_hash ( check& report ) {

	world::world game;
	world::scene_set set;
	play::save_head head;
	play::save_head read;
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > state;
	stock::text why;

	if ( !saving_house ( report, game, set ) )
		return;

	head.game = "Cellar";
	head.title = "Before the door";
	game.tick = 4000;

	uint64_t saved = world::snapshot_hash ( game );

	report.expect ( play::saving_pack ( head, game, bytes ), "a running game is saved" );
	world::world_destroy ( game, world::scenes_find ( game, 3 ) );
	world::cells_put ( game, world::scenes_find ( game, 1 ), game.types.position, lathe::position { { 50.0, 0.0, 0.0 } } );
	game.tick = 9000;
	report.expect ( world::snapshot_hash ( game ) != saved, "the game goes on and changes" );
	report.expect ( play::saving_unpack ( bytes, "Cellar", read, state, why ) && play::saving_enter ( game, state, why ), why.empty ( ) ? "the save is read" : why.get ( ) );
	report.expect ( world::snapshot_hash ( game ) == saved && game.tick == 4000, "the game is where it was, to the last bit" );
	report.expect ( world::scenes_find ( game, 3 ).valid ( ) && world::hierarchy_parent ( game, world::scenes_find ( game, 2 ) ) == world::scenes_find ( game, 1 ), "what was destroyed is back, and links still hold" );

}

void tests::saves_are_described_without_reading_the_world ( check& report ) {

	world::world game;
	world::scene_set set;
	play::save_head head;
	play::save_head read;
	stock::list < uint8_t > bytes;
	stock::text why;
	int64_t body = 0;
	uint64_t seal = 0;

	if ( !saving_house ( report, game, set ) )
		return;

	head.game = "Cellar";
	head.title = "Before the door";
	head.scene = "house.scene";
	head.written = 1766500000;
	head.picture.fill ( 300, 7 );
	head.tick = 4000;
	game.tick = 9000;
	report.expect ( play::saving_pack ( head, game, bytes ), "a game with a picture is saved" );
	bytes.cut ( bytes.count ( ) - 1 );
	report.expect ( play::saving_look ( bytes, read, body, seal, why ), "its description reads even when the end of the file is gone" );
	report.same ( read.title, "Before the door", "the title is kept" );
	report.same ( read.scene, "house.scene", "and the scene" );
	report.expect ( read.tick == 4000 && read.written == 1766500000 && read.picture.count ( ) == 300 && read.picture [ 299 ] == 7, "and the tick, the time and the picture" );

	stock::writer longer;

	for ( int32_t i = 0; i <= SAVING_TITLE_MOST; i++ )
		longer.add ( "x" );

	head.title = longer.take ( );

	report.expect ( !play::saving_pack ( head, game, bytes ) && bytes.empty ( ), "a title that is too long is not saved" );

}

void tests::damaged_saves_leave_the_game_alone ( check& report ) {

	world::world game;
	world::scene_set set;
	play::save_head head;
	play::save_head read;
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > state;
	stock::text why;
	int32_t taken = 0;
	int32_t silent = 0;

	if ( !saving_house ( report, game, set ) )
		return;

	head.game = "Cellar";
	report.expect ( play::saving_pack ( head, game, bytes ), "a game is saved" );

	uint64_t running = world::snapshot_hash ( game );

	for ( int32_t i = 0; i < bytes.count ( ); i++ ) {

		stock::list < uint8_t > hurt = bytes;

		hurt [ i ] ^= static_cast < uint8_t > ( 1 << ( i % 8 ) );
		why = stock::text ( );
		taken += play::saving_unpack ( hurt, "Cellar", read, state, why ) ? 1 : 0;
		silent += why.empty ( ) ? 1 : 0;

	}

	for ( int32_t i = 0; i < bytes.count ( ); i++ ) {

		stock::list < uint8_t > torn = bytes;

		torn.cut ( i );
		why = stock::text ( );
		taken += play::saving_unpack ( torn, "Cellar", read, state, why ) ? 1 : 0;
		silent += why.empty ( ) ? 1 : 0;

	}

	report.same ( taken, 0, "no save with a changed or missing byte is taken" );
	report.same ( silent, 0, "each is refused with a reason" );
	report.expect ( play::saving_unpack ( bytes, "Cellar", read, state, why ), "the whole one still reads" );
	state.cut ( state.count ( ) / 2 );
	report.expect ( !play::saving_enter ( game, state, why ) && !why.empty ( ), "a world that ends halfway is refused" );
	report.expect ( world::snapshot_hash ( game ) == running && world::scenes_find ( game, 1 ).valid ( ), "and the running game goes on as it was" );

}

void tests::saves_of_another_game_are_refused ( check& report ) {

	world::world game;
	world::scene_set set;
	play::save_head head;
	play::save_head read;
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > state;
	stock::text why;

	if ( !saving_house ( report, game, set ) )
		return;

	head.game = "Attic";
	report.expect ( play::saving_pack ( head, game, bytes ), "a game is saved" );
	report.expect ( !play::saving_unpack ( bytes, "Cellar", read, state, why ) && state.empty ( ), "another game does not take it" );
	report.expect ( why.find ( "Attic" ) >= 0, "and says whose it is" );

}

void tests::save_slots_are_names_and_not_paths ( check& report ) {

	const char* const fine [ ] = { "1", "slot-2", "auto_save", "before-the-boss" };
	const char* const wrong [ ] = { "", ".", "..", "../other", "a/b", "a\\b", "c:", "Slot", "a b", "a.save", "caf\xC3\xA9" };
	stock::writer most;
	stock::writer over;

	for ( const char* name : fine )
		report.expect ( play::saving_slot ( name ), name );

	for ( const char* name : wrong )
		report.expect ( !play::saving_slot ( name ), "a name that could lead out of the folder or differ between systems is refused" );

	for ( int32_t i = 0; i < SAVING_SLOT_MOST; i++ )
		most.add ( "x" );

	for ( int32_t i = 0; i <= SAVING_SLOT_MOST; i++ )
		over.add ( "x" );

	report.expect ( play::saving_slot ( most.take ( ) ) && !play::saving_slot ( over.take ( ) ), "a name has a longest length" );

}

void tests::a_loaded_game_goes_on_as_it_would_have ( check& report ) {

	world::world authored;
	world::scene_set set;
	play::play_state game;
	play::save_head head;
	play::save_head read;
	stock::list < code::module_entry > modules;
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > state;
	stock::text why;

	if ( !saving_house ( report, authored, set ) || !report.expect ( play::play_start ( game, authored, modules ), "the game starts" ) )
		return;

	head.game = "Cellar";

	for ( int32_t i = 0; i < 50; i++ )
		play::play_tick ( game, nullptr );

	report.expect ( play::saving_pack ( head, *game.in, bytes ), "it is saved at tick 50" );

	for ( int32_t i = 0; i < 70; i++ )
		play::play_tick ( game, nullptr );

	uint64_t later = world::snapshot_hash ( *game.in );

	report.expect ( play::recording_start ( game, why ), "a recording begins" );
	play::play_tick ( game, nullptr );
	report.expect ( play::saving_unpack ( bytes, "Cellar", read, state, why ) && play::play_resume ( game, state, why ), why.empty ( ) ? "the save is loaded into the running game" : why.get ( ) );
	report.expect ( game.ticks == 50 && !game.recording && play::recording_ticks ( game ) == 0, "it is tick 50 again, and the recording of what is no longer true has ended" );

	for ( int32_t i = 0; i < 70; i++ )
		play::play_tick ( game, nullptr );

	report.expect ( game.ticks == 120 && world::snapshot_hash ( *game.in ) == later, "the ticks after it come out the same" );
	report.expect ( play::play_rewind ( game, 60, why ) && game.ticks == 60, "it rewinds as far as the save" );
	report.expect ( !play::play_rewind ( game, 40, why ), "and not to a time before it" );

	uint64_t running = world::snapshot_hash ( *game.in );

	state.cut ( state.count ( ) / 2 );
	report.expect ( !play::play_resume ( game, state, why ) && game.ticks == 60 && world::snapshot_hash ( *game.in ) == running, "a save that does not read changes nothing" );
	report.expect ( play::play_tick ( game, nullptr ) && game.ticks == 61, "and the game goes on" );

}

int32_t tests::saving_kind ( world::world& game, const char* name, world::type_role role, stock::text& why ) {

	world::type_record made;
	int32_t id = TYPES_NONE;

	made.name = stock::text ( name );
	made.size = 32;
	made.align = 8;
	made.role = role;
	made.fields.push ( world::field_make ( "says", world::field_kind::TEXT, 0 ) );
	made.fields.push ( world::field_make ( "kept", world::field_kind::TEXT, 8 ) );
	made.fields.push ( world::field_make ( "glow", world::field_kind::FLOAT32, 16 ) );
	made.fields.push ( world::field_make ( "oil", world::field_kind::FLOAT32, 20 ) );
	made.fields.push ( world::field_make ( "marks", world::field_kind::INT32, 24, 2 ) );
	made.fields [ 0 ].unsaved = true;
	made.fields [ 2 ].unsaved = true;
	made.fields [ 4 ].unsaved = true;
	made.defaults.fill ( 32, 0 );
	world::types_put_float ( made.defaults, 16, 7.0f );
	world::types_put_float ( made.defaults, 20, 5.0f );
	world::types_add ( game.types, stock::move ( made ), id, why );

	return id;

}

void tests::saves_leave_out_marked_fields ( check& report ) {

	world::world game;
	play::save_head head;
	play::save_head read;
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > state;
	stock::text why;

	world::world_start ( game );

	int32_t lamp = saving_kind ( game, "lamp", world::type_role::COMPONENT, why );
	int32_t night = saving_kind ( game, "night", world::type_role::RESOURCE, why );

	if ( !report.expect ( lamp != TYPES_NONE && night != TYPES_NONE, why.empty ( ) ? "a component and a resource have marked fields" : why.get ( ) ) )
		return;

	world::entity one = world::world_create_with ( game, &lamp, 1 );
	uint8_t* cells [ 2 ] = { world::world_write ( game, one, lamp ), world::resource_add ( game, night ) };
	const float shone [ 2 ] = { 1.5f, 2.5f };
	const int32_t marks [ 2 ] = { 3, 4 };

	for ( uint8_t* cell : cells ) {

		world::store_handle says;
		world::store_handle kept;

		world::store_text_set ( game.data, says, "flickers" );
		world::store_text_set ( game.data, kept, "by the door" );
		stock::bytes_copy ( cell, &says, 8 );
		stock::bytes_copy ( cell + 8, &kept, 8 );
		stock::bytes_copy ( cell + 16, shone, 8 );
		stock::bytes_copy ( cell + 24, marks, 8 );

	}

	head.game = "Cellar";
	report.expect ( play::saving_pack ( head, game, bytes ), "the game is saved" );
	report.expect ( play::saving_unpack ( bytes, "Cellar", read, state, why ) && play::saving_enter ( game, state, why ), why.empty ( ) ? "and loaded" : why.get ( ) );

	const uint8_t* loaded [ 2 ] = { world::world_read ( game, one, lamp ), world::resource_read ( game, night ) };

	for ( const uint8_t* cell : loaded ) {

		world::store_handle says;
		world::store_handle kept;
		float glow = 0.0f;
		float oil = 0.0f;
		int32_t left [ 2 ] = { 1, 1 };

		if ( !report.expect ( cell != nullptr, "what was saved is there" ) )
			return;

		stock::bytes_copy ( &says, cell, 8 );
		stock::bytes_copy ( &kept, cell + 8, 8 );
		stock::bytes_copy ( &glow, cell + 16, 4 );
		stock::bytes_copy ( &oil, cell + 20, 4 );
		stock::bytes_copy ( left, cell + 24, 8 );
		report.expect ( glow == 7.0f && left [ 0 ] == 0 && left [ 1 ] == 0, "marked fields have the values the code gives them" );
		report.expect ( stock::length ( world::store_text ( game.data, says ) ) == 0, "a marked text is empty again" );
		report.expect ( oil == 2.5f && stock::equal ( world::store_text ( game.data, kept ), "by the door" ), "and the fields beside them were saved" );

	}

}

void tests::saving_tests ( suite& into ) {

	into.add ( "saves_come_back_to_the_same_hash", saves_come_back_to_the_same_hash );
	into.add ( "saves_are_described_without_reading_the_world", saves_are_described_without_reading_the_world );
	into.add ( "damaged_saves_leave_the_game_alone", damaged_saves_leave_the_game_alone );
	into.add ( "saves_of_another_game_are_refused", saves_of_another_game_are_refused );
	into.add ( "save_slots_are_names_and_not_paths", save_slots_are_names_and_not_paths );
	into.add ( "a_loaded_game_goes_on_as_it_would_have", a_loaded_game_goes_on_as_it_would_have );
	into.add ( "saves_leave_out_marked_fields", saves_leave_out_marked_fields );

}