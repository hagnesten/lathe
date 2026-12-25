#include "tests/chopping_tests/chopping_tests.h"
#include "tests/breaking_tests/breaking_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/shell_tools/shell_tools.h"
#include "fonts/builtin/pixel/pixel.h"
#include "play/breaking/breaking.h"
#include "play/forming/forming.h"
#include "workshop/views/chopping/chopping.h"
#include "workshop/views/space/space.h"
#include "world/cells/cells.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

tests::chopping_bench::chopping_bench ( ) {

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	wall = workshop::actions_id ( workshop::actions_command ( registry, at, "breakable_add" ).value.get ( ) );

}

tests::chopping_bench::~chopping_bench ( ) {

	play::forming_close ( );

}

workshop::action_result tests::chopping_bench::act ( const char* action, const char* rest ) {

	return workshop::actions_command ( registry, at, stock::writer ( ).add ( action ).add ( " id=@" ).natural ( wall ).letter ( ' ' ).add ( rest ).get ( ) );

}

int32_t tests::chopping_bench::pieces ( ) {

	play::break_thing what;

	return workshop::chopping_look_up ( bench.game, world::scenes_find ( bench.game, wall ), what ) && play::breaking_cut ( what ) ? workshop::chopping_count ( what ) : 0;

}

void tests::chopping_is_done_by_actions ( check& report ) {

	chopping_bench made;
	int32_t steps = made.bench.doc.at;

	report.same ( made.pieces ( ), 24, "a new wall breaks into 24" );

	workshop::action_result bricks = made.act ( "cut_add", "way=bricks size=\"0.5 0.25 0.25\"" );

	report.expect ( bricks.fine && bricks.value == "0" && bricks.message == "85 pieces", bricks.message.get ( ) );
	report.same ( made.pieces ( ), 85, "4 by 2.5 meters are five rows of eight half meter bricks and five of nine" );
	report.same ( made.bench.doc.at, steps + 1, "in one step" );
	report.expect ( made.act ( "cut_add", "way=knife piece=0 along=\"1 0 0\" at=\"-1.75 0 0\"" ).fine && made.pieces ( ) == 86, "a knife parts the first brick" );
	report.expect ( made.act ( "cut_add", "way=join piece=0 with=85" ).fine && made.pieces ( ) == 85, "and join mends it" );
	report.expect ( made.act ( "cut_change", "index=0 size=\"1 0.5 0.25\" shift=0" ).fine && made.pieces ( ) == 21, "with larger bricks there are 20, the knife still parts the first, and there is no piece 85 to join" );
	report.expect ( made.act ( "cut_remove", "" ).fine && made.act ( "cut_remove", "index=0" ).fine, "a cut can be taken away" );

	workshop::action_result read = made.act ( "cuts_read", "" );

	report.expect ( read.fine && read.value.find ( "\"cuts\":[\"knife piece=0 along=1,0,0 at=-1.75,0,0\"]" ) >= 0, read.value.get ( ) );
	report.expect ( made.act ( "cuts_clear", "" ).fine && made.pieces ( ) == 24, "without cuts it breaks by its seed again" );
	report.expect ( workshop::actions_command ( made.registry, made.at, "edit_undo" ).fine && made.act ( "cuts_read", "" ).value.find ( "knife" ) >= 0, "and undo brings them back" );

}

void tests::chopping_refuses_what_cuts_nothing ( check& report ) {

	chopping_bench made;
	const char* wrong [ ] = { "way=knife along=\"1 0 0\" at=\"3 0 0\"", "way=knife piece=24", "way=join piece=1", "way=join piece=1 with=1", "way=bricks size=\"0.05 0.05 0.05\"", "way=bricks size=\"0 1 1\"", "way=slabs along=\"0 0 0\"", "way=slabs along=\"1 0\"", "way=saw", "way=shards count=257" };
	int32_t steps = made.bench.doc.at;

	for ( const char* one : wrong ) {

		workshop::action_result said = made.act ( "cut_add", one );

		report.expect ( !said.fine && !said.message.empty ( ), stock::writer ( ).add ( one ).add ( ": " ).add ( said.message ).get ( ) );

	}

	report.expect ( !made.act ( "cut_remove", "" ).fine && !made.act ( "cut_change", "index=0" ).fine, "there is no cut to change" );
	report.same ( made.bench.doc.at, steps, "and nothing is changed" );
	report.expect ( made.act ( "cut_add", "way=slabs piece=3 count=2" ).fine && made.pieces ( ) == 25, "the first cut can go through one of the pieces it had by its seed" );

	workshop::action_result ball = workshop::actions_command ( made.registry, made.at, "entity_create_3d kind=sphere" );

	made.wall = workshop::actions_id ( ball.value.get ( ) );
	report.expect ( !made.act ( "cut_add", "way=slabs" ).fine, "what is not breakable has no cuts" );

}

void tests::chopping_things_break_as_they_were_cut ( check& report ) {

	breaking_bench bench;
	world::world& game = bench.bodies.game;
	world::store_handle kept;
	lathe::breakable_3d how;
	int32_t whole = 0;
	bool bricks = true;

	world::store_text_set ( game.data, kept, "bricks along=0,1,0 size=0.5,0.25,0.25 shift=0.5" );
	world::cells_hold ( how.cuts, kept );
	how.strength = 40.0f;
	how.reach = 0.3f;
	how.density = 200.0f;

	world::entity wall = breaking_add ( game, { 0.0, 1.25, 0.0 }, { 4.0f, 2.5f, 0.25f }, how, 0.0f );

	breaking_ball ( game, { 0.0, 1.5, 1.5 }, 20.0f, { 0.0f, 0.0f, -20.0f } );
	bodies_run ( bench.bodies, 60 );

	stock::list < world::entity > all = breaking_all ( game );

	for ( world::entity one : all ) {

		lathe::rigid_body_3d rigid;

		whole += breaking_pieces ( game, one );

		if ( one != wall && world::cells_read ( game, one, game.types.rigid_body_3d, rigid ) && breaking_pieces ( game, one ) == 1 )
			bricks = bricks && ( stock::abs ( rigid.mass - 6.25f ) < 0.01f || stock::abs ( rigid.mass - 3.125f ) < 0.01f );

	}

	report.expect ( all.count ( ) > 3, stock::writer ( ).number ( all.count ( ) ).add ( " parts" ).get ( ) );
	report.same ( whole, 85, "every brick is somewhere, once" );
	report.expect ( bricks, "a brick of 0.5 by 0.25 by 0.25 meters weighs 6.25 kg at 200 kg a cubic meter, half a one half of it" );

}

void tests::chopping_is_picked_and_sliced_in_the_scene ( check& report ) {

	chopping_bench made;
	workshop::shell shell;
	stock::list < uint8_t > bytes;
	fonts::face font;
	workshop::chopping_edit edit;
	world::world& game = made.bench.game;

	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( shell, &made.bench.doc, made.registry, made.at, &font, true );
	shell.selected = made.wall;
	made.act ( "cut_add", "way=slabs count=2 along=\"1 0 0\"" );
	report.expect ( !workshop::views_chopping_scene ( shell, game, edit ), "the pieces are not shown until the Cuts view is open" );
	report.expect ( workshop::actions_command ( made.registry, made.at, "cuts_show" ).fine && workshop::views_chopping_scene ( shell, game, edit ), "with it they are" );

	shell.scene.orbit.pivot [ 1 ] = 1.25;
	shell.scene.orbit.yaw = 0.0f;
	shell.scene.orbit.pitch = 0.0f;
	shell.scene.orbit.distance = 6.0f;

	workshop::handle_view view = workshop::views_space_view ( shell.scene.orbit, 0.0f, 0.0f, 1000.0f, 800.0f );

	auto put = [ & ] ( double x, double y, bool down ) {

		const double at [ 3 ] = { x, y, 0.125 };

		workshop::handling_screen ( view, at, shell.ui.pointer.x, shell.ui.pointer.y );
		shell.ui.pointer.down = down;

	};

	auto press = [ & ] ( double x, double y ) {

		put ( x, y, true );

		return workshop::views_chopping_drag ( shell, game, view, true );

	};

	report.expect ( !press ( 3.0, 1.25 ) && shell.chopping.piece == -1, "a press beside the wall picks nothing" );
	report.expect ( press ( 1.0, 1.25 ) && shell.chopping.piece == 1, "one on its right half picks that" );
	report.expect ( press ( 1.0, 1.25 ) && shell.chopping.piece == -1, "another lets it go" );
	press ( 1.0, 1.25 );
	shell.ui.pointer.shift = true;
	report.expect ( press ( -1.0, 1.25 ) && shell.chopping.piece == 1 && shell.chopping.other == 0, "with Shift a second one is picked" );
	shell.ui.pointer.shift = false;
	shell.chopping.knife = true;
	report.expect ( press ( 0.5, 2.0 ) && shell.chopping.slicing, "with the knife a press begins a cut" );
	put ( 1.5, 1.0, true );
	workshop::views_chopping_drag ( shell, game, view, false );
	report.same ( made.pieces ( ), 2, "nothing is cut while it is drawn" );
	put ( 1.5, 1.0, false );
	workshop::views_chopping_drag ( shell, game, view, false );
	report.same ( made.pieces ( ), 3, "let go, the line has parted the picked half" );

	play::break_thing what;

	workshop::chopping_look_up ( game, world::scenes_find ( game, made.wall ), what );
	play::breaking_cut ( what );

	const physics::shard_piece& left = what.cut.set.get ( )->pieces [ 0 ];

	report.close ( left.volume, 1.25, 0.001, "and left the other half whole" );
	shell.chopping.piece = 1;
	shell.chopping.other = -1;
	shell.chopping.apart = 1.0f;
	workshop::views_chopping_open ( shell, game, edit );

	int32_t before = shell.chopping.piece;

	press ( 0.2, 1.25 );
	report.expect ( shell.chopping.piece == before && shell.chopping.slicing, "a press with the knife picks nothing" );
	shell.chopping.slicing = false;
	shell.chopping.knife = false;
	report.same ( workshop::views_chopping_under ( shell, edit, view, shell.ui.pointer.x, shell.ui.pointer.y ), -1, "drawn apart, there is a gap where they met" );

}

void tests::chopping_lists_pieces_in_a_narrow_window ( check& report ) {

	chopping_bench made;
	workshop::shell shell;
	stock::list < uint8_t > bytes;
	fonts::face font;
	stock::writer said;

	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( shell, &made.bench.doc, made.registry, made.at, &font, true );
	shell.selected = made.wall;
	made.act ( "cut_add", "way=slabs count=2 along=\"1 0 0\"" );
	report.expect ( workshop::actions_command ( made.registry, made.at, "cuts_show" ).fine, "the Cuts view opens" );

	int32_t notes = shell_audit_notes ( shell, 1100.0f, 720.0f, said );

	report.same ( notes, 0, said.get ( ) );
	report.expect ( shell_node ( shell, gui::node_kind::TEXT, "New cut" ) && !shell_node ( shell, gui::node_kind::TEXT, "Touches" ), "a narrow view begins with the cuts" );
	shell_click ( shell, gui::node_kind::SELECTABLE, "2 pieces" );
	said = stock::writer ( );
	notes = shell_audit_notes ( shell, 1100.0f, 720.0f, said );
	report.same ( notes, 0, said.get ( ) );
	report.expect ( shell_node ( shell, gui::node_kind::TEXT, "Touches" ) && !shell_node ( shell, gui::node_kind::TEXT, "New cut" ), "the count of pieces opens their list instead" );
	shell_audit_notes ( shell, 1920.0f, 1080.0f, said );
	report.expect ( shell_node ( shell, gui::node_kind::TEXT, "Touches" ) && shell_node ( shell, gui::node_kind::TEXT, "New cut" ), "a wide one shows both" );

}

void tests::chopping_tests ( suite& into ) {

	into.add ( "chopping_is_done_by_actions", chopping_is_done_by_actions );
	into.add ( "chopping_refuses_what_cuts_nothing", chopping_refuses_what_cuts_nothing );
	into.add ( "chopping_things_break_as_they_were_cut", chopping_things_break_as_they_were_cut );
	into.add ( "chopping_is_picked_and_sliced_in_the_scene", chopping_is_picked_and_sliced_in_the_scene );
	into.add ( "chopping_lists_pieces_in_a_narrow_window", chopping_lists_pieces_in_a_narrow_window );

}