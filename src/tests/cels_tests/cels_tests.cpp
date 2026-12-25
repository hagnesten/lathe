#include "tests/cels_tests/cels_tests.h"
#include "play/lineup/lineup.h"
#include "play/stretching/stretching.h"
#include "tests/drawing_tests/drawing_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/silhouette_tests/silhouette_tests.h"
#include "animation/skeletal/shelf/shelf.h"
#include "code/reflect/model/model.h"
#include "content/kinds/kinds.h"
#include "fonts/builtin/pixel/pixel.h"
#include "image/png/png.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "play/drawing/drawing.h"
#include "play/outlining/outlining.h"
#include "workshop/cels/cels.h"
#include "workshop/filling/filling.h"
#include "workshop/targeting/targeting.h"
#include "world/cells/cells.h"
#include "world/events/events.h"
#include "world/store/store.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

tests::cels_bench::~cels_bench ( ) {

	play::cel_close ( );
	animation::shelf_root ( stock::text ( ) );

	if ( !root.empty ( ) )
		os::folder_remove_tree ( root );

}

bool tests::cels_bench_start ( check& report, cels_bench& bench, const char* file ) {

	if ( !report.expect ( os::folder_temp_make ( "lathe-cels", bench.root ) == os::file_error::NONE, "a temporary folder is made" ) )
		return false;

	os::file_replace ( stock::path_join ( bench.root, stock::text ( "hero.cels" ) ), file, stock::length ( file ) );
	bench.project.file = stock::path_join ( bench.root, "Hero.project" );
	animation::shelf_root ( bench.root );
	journal_bench_start ( bench );
	workshop::actions_builtin ( bench.registry );
	bench.at.doc = &bench.doc;
	bench.at.game = &bench.project;
	bench.id = workshop::journal_create ( bench.doc );

	workshop::entity_filler made ( bench.doc, bench.id );

	made.text ( "sprite_2d.picture", stock::text ( "hero.png" ) ).text ( "cels_2d.sheet", stock::text ( "hero.cels" ) ).set ( "position_2d.value", "0 0" );
	bench.one = workshop::journal_entity ( bench.doc, bench.id );

	const play::cel_file* read = play::cel_find ( "hero.cels" );

	return report.expect ( made.fine && read->problem.empty ( ), read->problem.empty ( ) ? "the cel sheet is read" : read->problem.get ( ) );

}

bool tests::cels_act ( cels_bench& bench, const char* words ) {

	const char* rest = words;

	while ( *rest && *rest != ' ' )
		rest++;

	stock::writer line;

	line.add ( stock::text ( words, static_cast < int32_t > ( rest - words ) ) ).add ( " id=@" ).natural ( bench.id ).add ( rest );

	return workshop::actions_command ( bench.registry, bench.at, line.get ( ) ).fine;

}

lathe::cels_2d tests::cels_now ( const cels_bench& bench ) {

	lathe::cels_2d held;

	world::cells_read ( bench.game, bench.one, bench.game.types.cels_2d, held );

	return held;

}

lathe::sprite_2d tests::cels_sprite ( const cels_bench& bench ) {

	lathe::sprite_2d shown;

	world::cells_read ( bench.game, bench.one, bench.game.types.sprite_2d, shown );

	return shown;

}

stock::text tests::cels_file ( const cels_bench& bench ) {

	stock::list < uint8_t > bytes;

	os::file_load ( stock::path_join ( bench.root, "hero.cels" ), bytes );

	return stock::text ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

}

void tests::cels_run ( cels_bench& bench, float step, const char* clip ) {

	if ( clip ) {

		lathe::cels_2d held = cels_now ( bench );

		held.play ( clip );
		world::cells_write ( bench.game, bench.one, bench.game.types.cels_2d, held );

	}

	world::events_advance ( bench.game );
	play::cel_tick ( bench.game, step );
	world::events_advance ( bench.game );

}

void tests::cels_files_come_back_as_written ( check& report ) {

	const char* file =
		"lathe cels 1\n"
		"size 64 32\n"
		"pixels 16.0\n"
		"cell 0 0 16 32\n"
		"cell 16 0 48 32\n"
		"look \"plain\" \"hero.png\"\n"
		"look \"armor\" \"armor.png\" normals \"armor_n.png\"\n"
		"frame 0 pivot 0.5 0.0\n"
		"frame 1 point \"hand\" 0.75 0.5 30.0\n"
		"frame 1 shape 0.0 0.0 1.0 0.0 0.5 1.0\n"
		"clip \"walk\" rate 8.0 swing\n"
		"steps 0 1\n"
		"clip \"hit\" rate 12.0 once\n"
		"step 1 hold 2.5 event \"strike\"\n"
		"step 0\n";
	play::cel_sheet read;
	stock::text why;

	if ( !report.expect ( play::cel_parse ( file, stock::length ( file ), read, why ), why.empty ( ) ? "the file is read" : why.get ( ) ) )
		return;

	stock::text written = workshop::cels_text ( read );

	report.expect ( read.cells.count ( ) == 2 && read.looks.count ( ) == 2 && read.clips.count ( ) == 2 && read.clips [ 1 ].steps [ 0 ].event == "strike", "with its cells, looks, clips and events" );
	report.expect ( written == file, written == file ? "and written it is the same file" : written.get ( ) );
	report.expect ( content::kinds_of ( "art/hero.cels" ) == content::asset_kind::CELS && static_cast < int32_t > ( content::asset_kind::CELS ) == TYPES_ASSET_CELS && stock::equal ( workshop::targeting_asset_name ( TYPES_ASSET_CELS ), "cel sheet" ), "a .cels file is what the field asks for" );

}

void tests::cels_say_what_is_wrong ( check& report ) {

	const char* wrong [ ] = {
		"lathe cels 2\n",
		"lathe cels 1\nsheet 0 4\n",
		"lathe cels 1\ncell 0 0 8 8\n",
		"lathe cels 1\nsize 8 8\ncell 4 0 8 8\n",
		"lathe cels 1\nsheet 2 2\nclip \"a\" rate 0 loop\nstep 0\n",
		"lathe cels 1\nsheet 2 2\nclip \"a\" rate 5 backward\nstep 0\n",
		"lathe cels 1\nsheet 2 2\nclip \"a\" rate 5 loop\nstep 4\n",
		"lathe cels 1\nsheet 2 2\nclip \"a\" rate 5 loop\n",
		"lathe cels 1\nsheet 2 2\nstep 0\n",
		"lathe cels 1\nsheet 2 2\nclip \"a\" rate 5 loop\nstep 0 hold 1 more\n",
		"lathe cels 1\nsheet 2 2\nclip \"a\" rate 5 loop\nstep 0\nclip \"a\" rate 5 loop\nstep 0\n",
		"lathe cels 1\nsheet 2 2\nframe 0 shape 0 0 1 1\n",
		"lathe cels 1\nsheet 2 2\nwalk\n"
	};

	for ( const char* one : wrong ) {

		play::cel_sheet read;
		stock::text why;

		report.expect ( !play::cel_parse ( one, stock::length ( one ), read, why ) && !why.empty ( ), stock::writer ( ).add ( "refused with a reason: " ).add ( one ).add ( why ).get ( ) );

	}

}

void tests::cels_play_holds_ways_and_events ( check& report ) {

	cels_bench bench;

	if ( !cels_bench_start ( report, bench, "lathe cels 1\nsheet 4 2\nclip \"walk\" rate 10 loop\nstep 0\nstep 1 hold 2 event \"foot\"\nstep 2\nclip \"swing\" rate 10 swing\nsteps 4 6\nclip \"hit\" rate 10 once\nstep 7 event \"start\"\nstep 3\n" ) )
		return;

	int32_t count = 0;
	const uint32_t walk [ 6 ] = { 1, 1, 2, 0, 1, 1 };
	const uint32_t swing [ 6 ] = { 5, 6, 5, 4, 5, 6 };
	bool fine = true;
	int32_t feet = 0;

	for ( int32_t i = 0; i < 6; i++ ) {

		cels_run ( bench, i == 0 ? 0.15f : 0.1f, nullptr );
		fine = fine && cels_sprite ( bench ).frame == walk [ i ];
		world::events_read ( bench.game, bench.game.types.cels_event_2d, count );
		feet += count;

	}

	report.expect ( fine, "a step with a hold of two stays twice as long, and the loop starts over" );
	report.same ( feet, 2, "its event is sent once each time round" );
	cels_run ( bench, 0.15f, "swing" );
	fine = cels_sprite ( bench ).frame == swing [ 0 ];

	for ( int32_t i = 1; i < 6; i++ ) {

		cels_run ( bench, 0.1f, nullptr );
		fine = fine && cels_sprite ( bench ).frame == swing [ i ];

	}

	report.expect ( fine, "a swing goes there and back without showing its ends twice" );
	cels_run ( bench, 0.05f, "hit" );

	const uint8_t* told = world::events_read ( bench.game, bench.game.types.cels_event_2d, count );
	lathe::cels_event_2d event;

	if ( report.expect ( told && count == 1, "an event on the first step is sent as the clip starts" ) )
		stock::bytes_copy ( &event, told, sizeof ( event ) );

	report.expect ( event.key == lathe::event_key ( "start" ) && event.clip == lathe::event_key ( "hit" ) && event.who.index == bench.one.index && !event.ended, "naming the event, the clip and the entity" );
	cels_run ( bench, 5.0f, nullptr );
	told = world::events_read ( bench.game, bench.game.types.cels_event_2d, count );

	if ( report.expect ( told && count == 1, "the end of a clip played once is told too" ) )
		stock::bytes_copy ( &event, told, sizeof ( event ) );

	report.expect ( event.ended && !cels_now ( bench ).playing && cels_sprite ( bench ).frame == 3, "it stops on its last step" );
	cels_run ( bench, 1000.0f, "walk" );
	world::events_read ( bench.game, bench.game.types.cels_event_2d, count );
	report.expect ( count > 0 && count <= CEL_EVENTS_MOST && cels_now ( bench ).time < 0.4f + 1.0e-3f, "a very long step sends no flood of events and stays in the clip" );

}

void tests::cels_show_cells_looks_and_pivots ( check& report ) {

	cels_bench bench;
	play::drawing_frame view;
	code::module_picture picture;

	if ( !cels_bench_start ( report, bench, "lathe cels 1\nsize 64 32\npixels 16\ncell 0 0 16 32\ncell 16 8 48 16\nlook \"plain\" \"hero.png\"\nlook \"armor\" \"armor.png\" normals \"armor_n.png\"\nframe 1 pivot 0.25 0\nclip \"walk\" rate 10 loop\nsteps 0 1\n" ) )
		return;

	view.scale = 10.0f;
	view.width = 100.0f;
	view.height = 100.0f;
	cels_run ( bench, 0.15f, nullptr );

	lathe::sprite_2d shown = cels_sprite ( bench );
	bool drawn = play::drawing_picture ( bench.game, play::drawing_item_of ( bench.game, bench.one ), view, picture );

	report.expect ( shown.frame == 1 && shown.size.x == 3.0f && shown.size.y == 1.0f && shown.pivot.x == 0.25f, "a cell of its own size is as large as its pixels say, on its own pivot" );
	report.expect ( drawn && drawing_near ( picture.window [ 0 ], 0.25f ) && drawing_near ( picture.window [ 1 ], 0.25f ) && drawing_near ( picture.window [ 2 ], 0.75f ) && drawing_near ( picture.window [ 3 ], 0.5f ), "and is cut from its place in the picture" );
	report.expect ( stock::equal ( world::cells_text ( bench.game, shown.picture ), "hero.png" ), "the first look is worn" );

	lathe::cels_2d held = cels_now ( bench );

	held.wear ( "armor" );
	world::cells_write ( bench.game, bench.one, bench.game.types.cels_2d, held );
	cels_run ( bench, 0.01f, nullptr );
	shown = cels_sprite ( bench );
	report.expect ( stock::equal ( world::cells_text ( bench.game, shown.picture ), "armor.png" ) && stock::equal ( world::cells_text ( bench.game, shown.normals ), "armor_n.png" ) && shown.frame == 1, "another is put on with its normals, and the clip goes on" );
	report.expect ( cels_act ( bench, "cels_use look=plain" ), "a look is chosen in the editor" );
	shown = cels_sprite ( bench );
	report.expect ( stock::equal ( world::cells_text ( bench.game, shown.picture ), "hero.png" ), "and is seen at once" );

}

void tests::cels_clips_fade_into_each_other ( check& report ) {

	cels_bench bench;
	play::drawing_frame view;
	play::lineup_state kept;
	stock::list < code::module_picture > pieces;

	if ( !cels_bench_start ( report, bench, "lathe cels 1\nsheet 4 2\nclip \"walk\" rate 10 loop\nstep 0\nstep 1 event \"foot\"\nstep 2\nclip \"hit\" rate 1 loop\nsteps 4 5\n" ) )
		return;

	view.scale = 10.0f;
	view.width = 100.0f;
	view.height = 100.0f;
	cels_run ( bench, 0.05f, nullptr );
	play::lineup_update ( kept, bench.game, view );
	report.expect ( kept.spans.count ( ) == 1 && kept.spans [ 0 ].way == play::lineup_way::SPRITES, "one clip is a plain sprite" );

	lathe::cels_2d held = cels_now ( bench );

	held.play ( "hit", 0.4f );
	world::cells_write ( bench.game, bench.one, bench.game.types.cels_2d, held );
	bench.game.tick++;
	cels_run ( bench, 0.1f, nullptr );

	int32_t told = 0;

	world::events_read ( bench.game, bench.game.types.cels_event_2d, told );
	play::stretching_pictures ( bench.game, play::drawing_item_of ( bench.game, bench.one ), view, pieces );
	play::lineup_update ( kept, bench.game, view );

	if ( !report.expect ( pieces.count ( ) == 2, "a fade draws both clips" ) )
		return;

	report.expect ( drawing_near ( pieces [ 0 ].window [ 0 ], 0.25f ) && pieces [ 0 ].window [ 1 ] == 0.0f && pieces [ 1 ].window [ 0 ] == 0.0f && drawing_near ( pieces [ 1 ].window [ 1 ], 0.5f ), "the old one below goes on playing, the new one is over it" );
	report.expect ( drawing_near ( pieces [ 0 ].color [ 3 ], 1.0f ) && drawing_near ( pieces [ 1 ].color [ 3 ], 0.5f ), "a quarter through, the old one is whole and the new one half there" );
	report.expect ( told == 0, "the clip that leaves sends no events" );
	report.expect ( kept.spans.count ( ) == 1 && kept.spans [ 0 ].way == play::lineup_way::STRETCHED, "and the two are drawn apart from plain sprites" );

	bench.game.tick++;
	cels_run ( bench, 0.2f, nullptr );
	pieces.clear ( );
	play::stretching_pictures ( bench.game, play::drawing_item_of ( bench.game, bench.one ), view, pieces );
	report.expect ( pieces.count ( ) == 2 && drawing_near ( pieces [ 0 ].color [ 3 ], 0.5f ) && drawing_near ( pieces [ 1 ].color [ 3 ], 1.0f ), "three quarters through it is the other way around, so what both cover is never seen through" );

	bench.game.tick++;
	cels_run ( bench, 0.2f, nullptr );
	pieces.clear ( );
	play::stretching_pictures ( bench.game, play::drawing_item_of ( bench.game, bench.one ), view, pieces );
	play::lineup_update ( kept, bench.game, view );
	held = cels_now ( bench );
	report.expect ( pieces.count ( ) == 1 && held.blend == 0.0f && held.is ( "hit" ) && drawing_near ( held.time, 0.5f ), "then only the new clip is left, as far along as if nothing had faded" );
	report.expect ( kept.spans.count ( ) == 1 && kept.spans [ 0 ].way == play::lineup_way::SPRITES, "and it is a plain sprite again" );

	held.keep ( "hit", 0.4f );
	report.expect ( held.blend == 0.0f, "keeping the clip that plays starts no fade" );
	held.play ( "walk" );
	world::cells_write ( bench.game, bench.one, bench.game.types.cels_2d, held );
	pieces.clear ( );
	play::stretching_pictures ( bench.game, play::drawing_item_of ( bench.game, bench.one ), view, pieces );
	report.same ( pieces.count ( ), 1, "and without a time a clip still starts at once" );

}

void tests::cels_carry_what_is_pegged ( check& report ) {

	cels_bench bench;

	if ( !cels_bench_start ( report, bench, "lathe cels 1\nsheet 2 1\nframe 0 point \"hand\" 0.75 0.5 30\nframe 1 point \"hand\" 1 1\nclip \"walk\" rate 10 loop\nsteps 0 1\n" ) )
		return;

	uint64_t id = workshop::journal_create ( bench.doc );
	workshop::entity_filler sword ( bench.doc, id );
	lathe::position_2d place;
	lathe::rotation_2d turn;
	lathe::sprite_2d own;

	workshop::journal_move ( bench.doc, id, bench.id, 0 );
	sword.text ( "peg_2d.point", stock::text ( "hand" ) ).set ( "position_2d.value", "0 0" ).set ( "rotation_2d.angle", "0" ).text ( "sprite_2d.picture", stock::text ( "sword.png" ) );
	workshop::journal_set ( bench.doc, bench.id, "sprite_2d.size", "4 2" );

	world::entity one = workshop::journal_entity ( bench.doc, id );

	cels_run ( bench, 0.05f, nullptr );
	world::cells_read ( bench.game, one, bench.game.types.position_2d, place );
	world::cells_read ( bench.game, one, bench.game.types.rotation_2d, turn );
	report.expect ( drawing_near ( static_cast < float > ( place.value.x ), 1.0f ) && drawing_near ( static_cast < float > ( place.value.y ), 0.0f ) && drawing_near ( turn.angle, 0.5235988f ), "a pegged entity stands on the named point and turns with it" );
	cels_run ( bench, 0.1f, nullptr );
	world::cells_read ( bench.game, one, bench.game.types.position_2d, place );
	report.expect ( drawing_near ( static_cast < float > ( place.value.x ), 2.0f ) && drawing_near ( static_cast < float > ( place.value.y ), 1.0f ), "the next frame carries it on" );
	workshop::journal_set ( bench.doc, bench.id, "sprite_2d.flip_x", "true" );
	cels_run ( bench, 0.1f, nullptr );
	world::cells_read ( bench.game, one, bench.game.types.position_2d, place );
	world::cells_read ( bench.game, one, bench.game.types.rotation_2d, turn );
	world::cells_read ( bench.game, one, bench.game.types.sprite_2d, own );
	report.expect ( drawing_near ( static_cast < float > ( place.value.x ), -1.0f ) && drawing_near ( turn.angle, 2.6179939f ) && own.flip_y, "and flipping the parent mirrors where it is, how it turns and its own picture" );

}

void tests::cels_actions_edit_the_file ( check& report ) {

	cels_bench bench;

	if ( !cels_bench_start ( report, bench, "lathe cels 1\nsheet 4 2\nclip \"walk\" rate 10 loop\nsteps 0 3\n" ) )
		return;

	stock::text first = cels_file ( bench );

	report.expect ( cels_act ( bench, "cels_step clip=walk step=1 hold=2 event=foot" ) && cels_file ( bench ).find ( "step 1 hold 2.0 event \"foot\"" ) >= 0, "a step gets a hold and an event" );
	report.expect ( cels_act ( bench, "cels_clip name=walk frames=\"0 1 5-4\" rate=8 way=swing rename=run" ) && cels_file ( bench ).find ( "clip \"run\" rate 8.0 swing\nstep 0\nstep 1 hold 2.0 event \"foot\"\nstep 5\nstep 4\n" ) >= 0, "a clip is changed in one go, and a step still on its frame keeps both" );
	report.expect ( cels_act ( bench, "cels_clip name=run frames=\"0 7 1 5-4\"" ) && cels_file ( bench ).find ( "step 0\nstep 7\nstep 1 hold 2.0 event \"foot\"\nstep 5\nstep 4\n" ) >= 0, "one put in between leaves what the others had" );
	report.expect ( cels_act ( bench, "cels_clip name=hit frames=6-7 way=once" ) && cels_act ( bench, "cels_look name=armor picture=armor.png" ) && cels_act ( bench, "cels_point frame=2 name=hand x=0.5 y=0.25 turn=90" ) && cels_act ( bench, "cels_pivot frame=2 x=0.5 y=0" ), "clips, looks, points and pivots are added" );
	report.expect ( cels_file ( bench ).find ( "frame 2 point \"hand\" 0.5 0.25 90.0" ) >= 0 && cels_file ( bench ).find ( "frame 2 pivot 0.5 0.0" ) >= 0, "and are in the file" );
	report.expect ( cels_act ( bench, "cels_use clip=hit" ) && cels_sprite ( bench ).frame == 6, "the clip chosen shows its first frame at once" );
	report.expect ( !cels_act ( bench, "cels_use clip=jump" ) && !cels_act ( bench, "cels_clip name=walk frames=8" ) && !cels_act ( bench, "cels_clip name=new" ) && !cels_act ( bench, "cels_step clip=hit step=2 hold=2" ) && !cels_act ( bench, "cels_point frame=8 name=hand x=0 y=0" ) && !cels_act ( bench, "cels_remove part=look name=cape" ), "what is not there is refused" );
	report.expect ( cels_act ( bench, "cels_remove part=clip name=hit" ) && cels_act ( bench, "cels_remove part=look name=armor" ) && cels_act ( bench, "cels_remove part=point name=hand" ) && cels_file ( bench ).find ( "hand" ) < 0 && cels_file ( bench ).find ( "armor" ) < 0, "parts are taken out by name" );

	for ( int32_t i = 0; i < 11; i++ )
		workshop::journal_undo ( bench.doc );

	stock::text back = cels_file ( bench );

	report.expect ( back == first && cels_sprite ( bench ).frame == 0, back == first ? "undo goes back, step by step, to the file as it was" : back.get ( ) );

}

void tests::cels_view_picks_points_by_name ( check& report ) {

	cels_bench bench;
	workshop::shell made;
	stock::list < uint8_t > bytes;
	fonts::face font;

	if ( !cels_bench_start ( report, bench, "lathe cels 1\nsheet 4 2\nframe 0 point \"hand\" 0.8 0.4 20.0\nclip \"walk\" rate 10 loop\nsteps 0 3\n" ) )
		return;

	stock::text first = cels_file ( bench );

	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( made, &bench.doc, bench.registry, bench.at, &font, true );
	made.selected = bench.id;
	made.chosen.push ( bench.id );
	workshop::shell_act ( made, "view_show view=cels" );
	workshop::shell_act ( made, "cels_use clip=walk" );
	made.cels.still = true;
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );
	cels_type_point ( report, made, "pivot", "hand" );
	report.expect ( made.cels.point == "hand" && cels_file ( bench ) == first, "typing the name of a point that is there picks it and leaves it where it is" );
	cels_type_point ( report, made, "hand", "pivot" );
	report.expect ( made.cels.point == "pivot" && cels_file ( bench ) == first, "and the pivot is picked the same way" );
	cels_type_point ( report, made, "pivot", "foot" );
	report.expect ( made.cels.point == "foot" && cels_file ( bench ).find ( "frame 0 point \"foot\" 0.5 0.5" ) >= 0 && cels_file ( bench ).find ( "frame 0 point \"hand\" 0.8 0.4 20.0" ) >= 0, "a new name puts a point in the middle of the cell" );
	report.expect ( made.status == "placed foot on cell 0", made.status.get ( ) );

}

void tests::cels_type_point ( check& report, workshop::shell& made, const char* now, const char* wanted ) {

	gui::node field;

	if ( !shell_take ( report, shell_field ( made, now ), now, field ) )
		return;

	shell_frame_at ( made, &field, false );
	shell_frame_at ( made, &field, true );
	shell_frame_at ( made, &field, false );

	for ( int32_t i = 0; i < stock::length ( now ); i++ ) {

		made.ui.keys.backspace = true;
		shell_frame_at ( made, &field, false );

	}

	made.ui.keys.typed = stock::text ( wanted );
	shell_frame_at ( made, &field, false );
	made.ui.keys.enter = true;
	shell_frame_at ( made, &field, false );
	shell_frame_at ( made, nullptr, false );

}

void tests::cels_shapes_follow_the_frame ( check& report ) {

	const char* lines [ 4 ] = { "####....", "####....", "########", "########" };
	cels_bench bench;
	image::picture drawn;
	stock::list < uint8_t > bytes;
	lathe::outline_2d held;

	if ( !cels_bench_start ( report, bench, "lathe cels 1\nsheet 2 1\nclip \"walk\" rate 10 loop\nsteps 0 1\n" ) )
		return;

	silhouette_picture ( lines, 8, 4, drawn );
	image::png_write ( drawn, bytes );
	os::file_save ( stock::path_join ( bench.root, "hero.png" ), bytes );
	workshop::journal_set ( bench.doc, bench.id, "collider_2d.shape", "3" );
	workshop::journal_set ( bench.doc, bench.id, "outline_2d.closed", "true" );
	workshop::journal_set ( bench.doc, bench.id, "sprite_2d.size", "2 4" );
	report.expect ( cels_act ( bench, "cels_trace tolerance=0" ), "both frames are traced" );
	cels_run ( bench, 0.05f, nullptr );
	world::cells_read ( bench.game, bench.one, bench.game.types.outline_2d, held );

	auto tall = [ & ] {

		float low = held.points [ 0 ].y;
		float high = low;

		for ( uint32_t i = 1; i < held.count; i++ ) {

			low = stock::min ( low, held.points [ i ].y );
			high = stock::max ( high, held.points [ i ].y );

		}

		return high - low;

	};

	report.expect ( held.count == 4 && drawing_near ( tall ( ), 4.0f ), "the outline is the full first frame" );
	cels_run ( bench, 0.1f, nullptr );
	world::cells_read ( bench.game, bench.one, bench.game.types.outline_2d, held );
	report.expect ( held.count == 4 && drawing_near ( tall ( ), 2.0f ) && held.closed, "then the lower half, as the second frame shows" );

	uint64_t before = play::outlining_hash ( bench.game, bench.one );

	cels_run ( bench, 0.01f, nullptr );
	report.expect ( before != 0 && play::outlining_hash ( bench.game, bench.one ) == before, "and nothing changes while the frame stays" );

}

void tests::cels_aseprite_tags_become_clips ( check& report ) {

	image::aseprite_file file;
	image::aseprite_sheet sheet;
	image::aseprite_tag tag;
	image::aseprite_slice slice;
	image::aseprite_slice_key key;
	play::cel_sheet made;
	stock::text why;

	file.width = 8;
	file.height = 8;

	for ( int32_t i = 0; i < 4; i++ ) {

		image::aseprite_frame frame;

		frame.duration = i == 2 ? 250 : 100;
		file.frames.push ( frame );

	}

	tag.name = stock::text ( "step" );
	tag.from = 1;
	tag.to = 3;
	tag.repeat = 1;
	file.tags.push ( tag );
	slice.name = stock::text ( "hand" );
	slice.flags = ASEPRITE_SLICE_PIVOT;
	key.x = 2;
	key.pivot [ 0 ] = 4;
	key.pivot [ 1 ] = 2;
	slice.keys.push ( key );
	file.slices.push ( slice );

	if ( !report.expect ( image::aseprite_sheet_make ( file, -1, sheet, why ), "the sheet is laid out" ) )
		return;

	workshop::cels_from_aseprite ( file, sheet, made );
	report.expect ( made.clips.count ( ) == 2 && made.clips [ 0 ].name == "all" && made.clips [ 1 ].name == "step" && made.clips [ 1 ].way == play::cel_way::ONCE && made.clips [ 0 ].way == play::cel_way::LOOP, "the whole file and each tag are clips, a tag played once plays once" );
	report.expect ( made.clips [ 1 ].steps.count ( ) == 3 && made.clips [ 1 ].steps [ 1 ].frame == 2 && drawing_near ( made.clips [ 1 ].steps [ 1 ].hold, 2.5f ) && drawing_near ( made.clips [ 1 ].rate, 10.0f ), "each frame keeps its own time, with no cell shown twice" );
	report.expect ( made.frames.count ( ) == 4 && made.frames [ 3 ].points.count ( ) == 1 && drawing_near ( made.frames [ 3 ].points [ 0 ].at.x, 0.75f ) && drawing_near ( made.frames [ 3 ].points [ 0 ].at.y, 0.75f ), "and a slice with a pivot is a point on every frame from its first" );

}

void tests::cels_types_match_the_sdk ( check& report ) {

	world::world game;
	code::model mirror;
	lathe::cels_2d held;
	lathe::peg_2d peg;

	world::world_start ( game );
	code::model_builtins ( mirror );

	const world::type_record* record = world::types_at ( game.types, game.types.cels_2d );
	const world::type_record* pegged = world::types_at ( game.types, game.types.peg_2d );
	int32_t found = code::model_find_type ( mirror, stock::text ( "lathe::cels_2d" ), stock::text ( ) );

	report.expect ( record && record->size == static_cast < int32_t > ( sizeof ( held ) ) && stock::bytes_equal ( record->defaults.data ( ), &held, sizeof ( held ) ) && found >= 0 && mirror.types [ found ].fields.count ( ) == record->fields.count ( ), "cels_2d has the same size, defaults and fields in the engine, the SDK and the generator" );
	report.expect ( pegged && pegged->size == static_cast < int32_t > ( sizeof ( peg ) ) && stock::bytes_equal ( pegged->defaults.data ( ), &peg, sizeof ( peg ) ), "and so has peg_2d" );

}

void tests::cels_tests ( suite& into ) {

	into.add ( "cels_files_come_back_as_written", cels_files_come_back_as_written );
	into.add ( "cels_say_what_is_wrong", cels_say_what_is_wrong );
	into.add ( "cels_play_holds_ways_and_events", cels_play_holds_ways_and_events );
	into.add ( "cels_show_cells_looks_and_pivots", cels_show_cells_looks_and_pivots );
	into.add ( "cels_clips_fade_into_each_other", cels_clips_fade_into_each_other );
	into.add ( "cels_carry_what_is_pegged", cels_carry_what_is_pegged );
	into.add ( "cels_actions_edit_the_file", cels_actions_edit_the_file );
	into.add ( "cels_view_picks_points_by_name", cels_view_picks_points_by_name );
	into.add ( "cels_shapes_follow_the_frame", cels_shapes_follow_the_frame );
	into.add ( "cels_aseprite_tags_become_clips", cels_aseprite_tags_become_clips );
	into.add ( "cels_types_match_the_sdk", cels_types_match_the_sdk );

}