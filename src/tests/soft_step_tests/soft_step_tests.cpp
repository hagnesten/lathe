#include "tests/soft_step_tests/soft_step_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/shell_tools/shell_tools.h"
#include "fonts/builtin/pixel/pixel.h"
#include "play/forming/forming.h"
#include "workshop/views/stepping/stepping.h"
#include "stock/strings/writer/writer.h"

tests::soft_step_bench::soft_step_bench ( ) {

	journal_bench_start ( bench );
	workshop::actions_builtin ( registry );
	at.doc = &bench.doc;
	cloth = workshop::actions_id ( workshop::actions_command ( registry, at, "cloth_add hold=top" ).value.get ( ) );

}

tests::soft_step_bench::~soft_step_bench ( ) {

	play::forming_close ( );

}

workshop::action_result tests::soft_step_bench::act ( const char* action, const char* rest ) {

	return workshop::actions_command ( registry, at, stock::writer ( ).add ( action ).add ( " id=@" ).natural ( cloth ).letter ( ' ' ).add ( rest ).get ( ) );

}

void tests::soft_step_is_done_by_actions ( check& report ) {

	soft_step_bench made;
	int32_t steps = made.bench.doc.at;

	report.expect ( made.act ( "soft_steps_read", "" ).value.find ( "\"steps\":[],\"points\":625,\"held\":25,\"faces\":1152" ) >= 0, made.act ( "soft_steps_read", "" ).value.get ( ) );

	workshop::action_result freed = made.act ( "soft_step_add", "way=free from=\"0.2 1 0\" to=\"0.8 1 1\"" );

	report.expect ( freed.fine && freed.value == "0" && freed.message == "reaches 15 points", freed.message.get ( ) );
	report.same ( made.bench.doc.at, steps + 1, "in one step" );
	report.expect ( made.act ( "soft_step_add", "way=weigh amount=3 to=\"1 0.1 1\"" ).fine, "a heavy hem" );
	report.expect ( made.act ( "soft_step_add", "way=cut from=\"0.4 0.4 0\" to=\"0.6 0.6 1\"" ).fine, "and a hole" );

	workshop::action_result read = made.act ( "soft_steps_read", "" );

	report.expect ( read.value.find ( "\"step\":\"free from=0.2,1,0 to=0.8,1,1\",\"reaches\":15" ) >= 0 && read.value.find ( "\"held\":10" ) >= 0 && read.value.find ( "\"faces\":1120" ) >= 0, read.value.get ( ) );
	report.expect ( made.act ( "soft_step_change", "index=0 from=\"0 1 0\" to=\"1 1 1\"" ).fine && made.act ( "soft_steps_read", "" ).value.find ( "\"held\":0" ) >= 0, "changed to the whole edge, nothing holds it" );
	report.expect ( made.act ( "soft_step_add", "way=hold from=\"0 1 0\" to=\"0 1 1\"" ).fine && made.act ( "soft_steps_read", "" ).value.find ( "\"held\":1," ) >= 0, "but the corner a later step holds" );
	report.expect ( made.act ( "soft_step_move", "index=3 place=0" ).fine && made.act ( "soft_steps_read", "" ).value.find ( "\"held\":0" ) >= 0, "and moved before it, that one lets go again" );
	report.expect ( made.act ( "soft_step_remove", "index=3" ).fine && made.act ( "soft_steps_read", "" ).value.find ( "\"faces\":1152" ) >= 0, "without the cut it is whole" );
	report.expect ( made.act ( "soft_steps_clear", "" ).fine && made.act ( "soft_steps_read", "" ).value.find ( "\"held\":25" ) >= 0, "without steps all is as before" );
	report.expect ( workshop::actions_command ( made.registry, made.at, "edit_undo" ).fine && made.act ( "soft_steps_read", "" ).value.find ( "weigh amount=3" ) >= 0, "and undo brings them back" );

}

void tests::soft_step_refuses_what_does_nothing ( check& report ) {

	soft_step_bench made;
	const char* wrong [ ] = { "way=glue", "way=hold from=\"0.51 0.51 0\" to=\"0.52 0.52 1\"", "way=hold from=\"1 0\"", "way=hold from=\"0.6 0 0\" to=\"0.5 1 1\"", "way=firm amount=0", "way=finer amount=2", "way=hold facing=\"1 0 0\"", "way=cut", "way=hold fade=2" };
	int32_t steps = made.bench.doc.at;

	for ( const char* one : wrong ) {

		workshop::action_result said = made.act ( "soft_step_add", one );

		report.expect ( !said.fine && !said.message.empty ( ), stock::writer ( ).add ( one ).add ( ": " ).add ( said.message ).get ( ) );

	}

	report.expect ( !made.act ( "soft_step_remove", "index=0" ).fine && !made.act ( "soft_step_change", "index=0 fade=0.5" ).fine, "there is no step to change" );
	report.same ( made.bench.doc.at, steps, "and nothing is changed" );

	workshop::action_result ball = workshop::actions_command ( made.registry, made.at, "entity_create_3d kind=sphere" );

	made.cloth = workshop::actions_id ( ball.value.get ( ) );
	report.expect ( !made.act ( "soft_step_add", "way=hold" ).fine && !made.act ( "soft_steps_clear", "" ).fine, "what is not soft has no steps" );
	report.expect ( made.act ( "soft_add", "" ).fine && made.act ( "soft_step_add", "way=firm amount=4 from=\"0 0.5 0\"" ).fine, "a soft body has them" );
	report.expect ( !made.act ( "soft_step_add", "way=bend" ).fine && !made.act ( "soft_step_add", "way=hold rim=true" ).fine, "but does not bend and has no rim" );

}

void tests::soft_step_is_shown_in_a_view ( check& report ) {

	soft_step_bench made;
	workshop::shell shell;
	stock::list < uint8_t > bytes;
	fonts::face font;
	stock::writer said;
	workshop::stepping_edit edit;
	stock::list < graphics::mesh_line > lines;
	const double eye [ 3 ] = { 0.0, 1.0, 5.0 };

	fonts::pixel_font_open ( bytes, font );
	workshop::shell_start ( shell, &made.bench.doc, made.registry, made.at, &font, true );
	shell.selected = made.cloth;
	report.expect ( !workshop::views_stepping_scene ( shell, made.bench.game, edit ), "the scene shows no part until the view is open" );
	made.act ( "soft_step_add", "way=weigh amount=3 to=\"1 0.1 1\" fade=0.2" );
	report.expect ( workshop::actions_command ( made.registry, made.at, "soft_steps_show index=0" ).fine && workshop::views_stepping_scene ( shell, made.bench.game, edit ), "with it it does" );
	workshop::views_stepping_draw ( shell, made.bench.game, edit, eye, lines );
	report.expect ( lines.count ( ) > 12 + 75 * 2, stock::writer ( ).number ( lines.count ( ) ).add ( " lines mark the part and the points it reaches" ).get ( ) );

	int32_t notes = shell_audit_notes ( shell, 1100.0f, 720.0f, said );

	report.same ( notes, 0, said.get ( ) );
	report.expect ( shell_node ( shell, gui::node_kind::TEXT, "New step" ) && shell_node ( shell, gui::node_kind::TEXT, "Weigh 3 times" ) && !shell_node ( shell, gui::node_kind::TEXT, "Reached" ), "a narrow view begins with the steps" );
	shell_click ( shell, gui::node_kind::SELECTABLE, "Part" );
	said = stock::writer ( );
	notes = shell_audit_notes ( shell, 1100.0f, 720.0f, said );
	report.same ( notes, 0, said.get ( ) );
	report.expect ( shell_node ( shell, gui::node_kind::TEXT, "Facing" ) && !shell_node ( shell, gui::node_kind::TEXT, "New step" ), "shows the numbers of the picked one on the next page" );
	shell_click ( shell, gui::node_kind::SELECTABLE, "Map" );
	said = stock::writer ( );
	notes = shell_audit_notes ( shell, 1100.0f, 720.0f, said );
	report.same ( notes, 0, said.get ( ) );
	report.expect ( shell_node ( shell, gui::node_kind::TEXT, "Reached" ) && !shell_node ( shell, gui::node_kind::TEXT, "New step" ), "and opens the map instead" );
	report.same ( shell.stepping.map.dots.count ( ), 625, "with every point" );
	said = stock::writer ( );
	notes = shell_audit_notes ( shell, 1920.0f, 1080.0f, said );
	report.same ( notes, 0, said.get ( ) );
	report.expect ( shell_node ( shell, gui::node_kind::TEXT, "Reached" ) && shell_node ( shell, gui::node_kind::TEXT, "New step" ), "a wide one shows both" );

}

void tests::soft_step_tests ( suite& into ) {

	into.add ( "soft_step_is_done_by_actions", soft_step_is_done_by_actions );
	into.add ( "soft_step_refuses_what_does_nothing", soft_step_refuses_what_does_nothing );
	into.add ( "soft_step_is_shown_in_a_view", soft_step_is_shown_in_a_view );

}