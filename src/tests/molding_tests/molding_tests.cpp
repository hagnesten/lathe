#include "tests/molding_tests/molding_tests.h"
#include "animation/fields/fields.h"
#include "animation/molds/molds.h"
#include "workshop/molding/molding.h"
#include "workshop/views/inspector/inspector.h"
#include "workshop/views/scene/scene.h"
#include "world/lines/lines.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

uint64_t tests::molding_sprite ( shell_bench& bench ) {

	uint64_t id = workshop::journal_create ( bench.doc );

	workshop::journal_set ( bench.doc, id, "position.value", "0 0 0" );
	workshop::journal_set ( bench.doc, id, "sprite_2d.picture", "\"face.png\"" );
	workshop::journal_set ( bench.doc, id, "sprite_2d.size", "4 2" );

	return id;

}

workshop::action_result tests::molding_act ( shell_bench& bench, const char* action, uint64_t id, const char* rest ) {

	return workshop::actions_command ( bench.registry, bench.at, stock::writer ( ).add ( action ).add ( " id=@" ).natural ( id ).letter ( ' ' ).add ( rest ).get ( ) );

}

double tests::molding_farthest ( shell_bench& bench, uint64_t id ) {

	animation::skin_mesh mesh;
	double most = -1.0e9;

	animation::skins_mesh ( bench.game, world::scenes_find ( bench.game, id ), mesh );

	for ( int32_t i = 1; i < mesh.points.count ( ); i += 2 )
		most = stock::max ( most, mesh.points [ i ] );

	return most;

}

void tests::molding_shapes_move_points_without_bones ( check& report ) {

	shell_bench bench;

	shell_bench_start ( bench );

	uint64_t id = molding_sprite ( bench );
	workshop::action_result added = molding_act ( bench, "morph_add", id, "name=Tall columns=4 rows=2" );

	report.expect ( added.fine && added.value == "Tall", added.message.get ( ) );
	report.expect ( stock::abs ( molding_farthest ( bench, id ) - 1.0 ) < 0.0001, "a new shape leaves the sprite as it is" );
	report.expect ( !molding_act ( bench, "morph_pull", id, "name=Tall x=0 y=1 up=1 radius=0.5" ).fine, "a shape that weighs nothing cannot be pulled, since nothing would be seen" );
	molding_act ( bench, "morph_set", id, "name=Tall value=1" );

	workshop::action_result pulled = molding_act ( bench, "morph_pull", id, "name=Tall x=0 y=1 up=1 radius=0.5" );

	report.expect ( pulled.fine && stock::abs ( molding_farthest ( bench, id ) - 2.0 ) < 0.0001, pulled.message.get ( ) );
	molding_act ( bench, "morph_set", id, "name=Tall value=0.5" );
	report.expect ( stock::abs ( molding_farthest ( bench, id ) - 1.5 ) < 0.0001, "half its weight moves the point half as far" );
	molding_act ( bench, "morph_pull", id, "name=Tall x=0 y=1.5 up=0.5 radius=0.5" );
	report.expect ( stock::abs ( molding_farthest ( bench, id ) - 2.0 ) < 0.0001, "a pull at half weight still follows the brush" );
	molding_act ( bench, "morph_add", id, "name=Low" );
	molding_act ( bench, "morph_set", id, "name=Low value=1" );
	molding_act ( bench, "morph_pull", id, "name=Low x=0 y=2 up=-0.25 radius=0.5" );
	report.expect ( stock::abs ( molding_farthest ( bench, id ) - 1.75 ) < 0.0001, "two shapes add up" );
	workshop::journal_set ( bench.doc, id, "morph_2d.amount", "0" );
	report.expect ( stock::abs ( molding_farthest ( bench, id ) - 1.0 ) < 0.0001, "and the amount turns them all off" );

}

void tests::molding_shapes_ride_on_bones ( check& report ) {

	shell_bench bench;

	shell_bench_start ( bench );

	workshop::action_result bone = workshop::actions_command ( bench.registry, bench.at, "bone_create name=Neck length=1" );
	uint64_t id = molding_sprite ( bench );

	molding_act ( bench, "skin_bind", id, stock::writer ( ).add ( "columns=4 rows=2 bones=\"" ).add ( bone.value ).add ( "\"" ).get ( ) );
	workshop::journal_set ( bench.doc, workshop::actions_id ( bone.value.get ( ) ), "rotation_2d.angle", "1.5707963" );
	molding_act ( bench, "morph_add", id, "name=Nod" );
	molding_act ( bench, "morph_set", id, "name=Nod value=1" );

	double before = molding_farthest ( bench, id );
	workshop::action_result pulled = molding_act ( bench, "morph_pull", id, "name=Nod x=0 y=2 up=0.5 radius=0.4" );

	report.expect ( stock::abs ( before - 2.0 ) < 0.001, "the bone turned the sprite on its side" );
	report.expect ( pulled.fine && stock::abs ( molding_farthest ( bench, id ) - 2.5 ) < 0.001, "and a pull up moves a point up on screen, though that is along the sprite's own width" );
	workshop::journal_set ( bench.doc, workshop::actions_id ( bone.value.get ( ) ), "rotation_2d.angle", "0" );
	report.expect ( stock::abs ( molding_farthest ( bench, id ) - 1.0 ) < 0.001, "turned back, the shape has turned with the bone" );

}

void tests::molding_shapes_fit_another_grid ( check& report ) {

	animation::mold_data data;
	animation::mold_data back;
	animation::mold_shape shape;
	stock::list < uint8_t > bytes;
	stock::text why;

	shape.name = stock::text ( "Lean" );

	for ( int32_t i = 0; i < 9; i++ ) {

		shape.moves.push ( static_cast < float > ( i / 3 ) * 0.5f );
		shape.moves.push ( static_cast < float > ( i % 3 ) * 0.25f );

	}

	data.columns = 2;
	data.rows = 2;
	data.shapes.push ( shape );
	animation::molds_encode ( data, bytes );
	back.shapes.push ( shape );
	report.expect ( animation::molds_decode ( bytes.data ( ), bytes.count ( ), back, why ) && back.columns == 2 && back.shapes [ 0 ].moves [ 17 ] == 0.5f, "shapes are stored and read back" );
	report.expect ( !animation::molds_decode ( bytes.data ( ), bytes.count ( ) - 4, back, why ) && !why.empty ( ), "a shape that is cut off is refused with the reason" );
	animation::molds_fit ( data, 8, 4 );

	float most = 0.0f;

	for ( int32_t i = 0; i < 45; i++ ) {

		most = stock::max ( most, stock::abs ( data.shapes [ 0 ].moves [ i * 2 ] - static_cast < float > ( i / 9 ) * 0.25f ) );
		most = stock::max ( most, stock::abs ( data.shapes [ 0 ].moves [ i * 2 + 1 ] - static_cast < float > ( i % 9 ) * 0.0625f ) );

	}

	report.expect ( data.shapes [ 0 ].moves.count ( ) == 90 && most < 0.0001f, "a sprite whose grid gets finer keeps its shapes" );

}

void tests::molding_actions_are_steps ( check& report ) {

	shell_bench bench;

	shell_bench_start ( bench );

	uint64_t id = molding_sprite ( bench );
	stock::text bare = journal_text ( bench );
	int32_t steps = bench.doc.at;

	molding_act ( bench, "morph_add", id, "" );
	report.expect ( bench.doc.at == steps + 1, "a sprite gets its grid, its shapes and the first of them in one step" );
	report.expect ( !molding_act ( bench, "morph_add", id, "name=\"Shape 1\"" ).fine, "two shapes cannot have one name" );
	molding_act ( bench, "morph_set", id, "name=\"Shape 1\" value=0.75" );
	molding_act ( bench, "morph_rename", id, "name=\"Shape 1\" to=Smile" );

	world::entity one = world::scenes_find ( bench.game, id );
	stock::text named = journal_text ( bench );

	report.expect ( animation::molds_weight ( bench.game, one, "Smile" ) == 0.75f && animation::molds_weight ( bench.game, one, "Shape 1" ) == 0.0f, "a shape keeps its weight under its new name" );
	molding_act ( bench, "morph_drop", id, "name=Smile" );

	animation::mold_data data;
	stock::text why;

	report.expect ( animation::molds_read ( bench.game, one, data, why ) && data.shapes.empty ( ) && animation::molds_weight ( bench.game, one, "Smile" ) == 0.0f, "a removed shape is gone with its weight" );
	workshop::actions_command ( bench.registry, bench.at, "edit_undo" );
	report.expect ( journal_text ( bench ) == named, "undo brings it back as it was" );

	for ( int32_t i = 0; i < 3; i++ )
		workshop::actions_command ( bench.registry, bench.at, "edit_undo" );

	report.expect ( journal_text ( bench ) == bare, "and four undos leave the sprite as it began" );

}

void tests::molding_weights_are_keyed ( check& report ) {

	shell_bench bench;

	shell_bench_start ( bench );

	uint64_t id = molding_sprite ( bench );
	animation::field_place place;
	float value = 0.0f;

	molding_act ( bench, "morph_add", id, "name=Wink" );

	world::entity one = world::scenes_find ( bench.game, id );

	report.expect ( animation::fields_find ( bench.game.types, "morph_2d.Wink", place ) && animation::fields_set ( bench.game, one, place, 0.4f ) && animation::fields_get ( bench.game, one, place, value ) && value == 0.4f, "a clip finds a shape by its name, as it does a model's" );
	report.expect ( stock::abs ( animation::molds_weight ( bench.game, one, "Wink" ) - 0.4f ) < 0.0001f, "and what it writes is what the sprite is drawn with" );

}

void tests::molding_bones_are_listed_without_gaps ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;
	world::field_record field;

	shell_bench_start ( bench );
	field.kind = world::field_kind::ENTITY;
	field.count = 4;
	report.expect ( workshop::views_field_plain ( bench.game, field, stock::text ( "none none none none" ) ).empty ( ), "a list with no link in it shows nothing" );
	report.same ( workshop::views_field_plain ( bench.game, field, stock::text ( "@3 none @5 none" ) ), "@3 none @5", "one with links ends at the last" );
	report.same ( workshop::views_field_typed ( field, stock::text ( "@3 none @5" ) ), "@3 none @5 none", "and is written back whole" );

	uint64_t id = molding_sprite ( bench );

	molding_act ( bench, "morph_add", id, "name=Tall" );
	shell_bench_open ( bench );
	made.selected = id;
	made.chosen.push ( id );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	bool gaps = false;

	for ( const gui::node& one : made.ui.nodes )
		gaps = gaps || one.words.find ( "none none" ) >= 0;

	report.expect ( !gaps && shell_node ( made, gui::node_kind::TEXT, "Bones" ) != nullptr, "the inspector shows no row of nones for a sprite without bones" );
	report.expect ( shell_node ( made, gui::node_kind::TEXT, "Morph 2D" ) != nullptr, "with its shapes below" );

}

void tests::molding_brush_drags ( check& report ) {

	shell_bench bench;
	workshop::shell& made = bench.made;

	shell_bench_start ( bench );

	uint64_t id = molding_sprite ( bench );

	molding_act ( bench, "morph_add", id, "name=Tall columns=4 rows=2" );
	shell_bench_open ( bench );
	shell_frame_at ( made, nullptr, false );
	shell_frame_at ( made, nullptr, false );

	const gui::node* found = shell_node ( made, gui::node_kind::VIEWPORT, nullptr );

	if ( !report.expect ( found != nullptr, "the scene view is there" ) )
		return;

	gui::node view = *found;
	float from_x = 0.0f;
	float from_y = 0.0f;
	float to_y = 0.0f;

	made.selected = id;
	made.chosen.clear ( );
	made.chosen.push ( id );
	report.expect ( stock::abs ( workshop::molding_reach ( bench.game, world::scenes_find ( bench.game, id ) ) - 1.5f ) < 0.001f, "the brush starts at one and a half cells" );
	workshop::shell_act ( made, "morph_brush radius=0.5" );
	report.expect ( made.scene.molds.held && made.scene.molds.shape == "Tall" && animation::molds_weight ( bench.game, world::scenes_find ( bench.game, id ), "Tall" ) == 1.0f, "the brush is taken up for the first shape, which shows whole so that pulling it can be seen" );
	workshop::views_scene_to_screen ( made.scene.camera, view.x, view.y, view.width, view.height, 0.0, 1.0, from_x, from_y );
	workshop::views_scene_to_screen ( made.scene.camera, view.x, view.y, view.width, view.height, 0.0, 1.8, from_x, to_y );

	int32_t steps = bench.doc.at;

	shell_pointer_held ( made, from_x, from_y, false, false );
	shell_pointer_held ( made, from_x, from_y, true, false );

	for ( int32_t i = 1; i <= 4; i++ )
		shell_pointer_held ( made, from_x, from_y + ( to_y - from_y ) * static_cast < float > ( i ) / 4.0f, true, false );

	shell_pointer_held ( made, from_x, to_y, false, false );
	report.expect ( bench.doc.at == steps + 1 && bench.doc.steps.back ( ).title == "Pull shape", "a drag is one step" );
	report.expect ( stock::abs ( molding_farthest ( bench, id ) - 1.8 ) < 0.02, stock::writer ( ).add ( "and the point under the brush went with it, to " ).real ( molding_farthest ( bench, id ) ).get ( ) );
	workshop::shell_act ( made, "morph_brush" );
	report.expect ( !made.scene.molds.held, "the action puts the brush down again" );

	float corners [ 8 ];
	float turn_x = 0.0f;
	float turn_y = 0.0f;
	world::entity one = world::scenes_find ( bench.game, id );

	workshop::views_scene_handles ( made, bench.game, one, view.x, view.y, view.width, view.height, corners, turn_x, turn_y );
	report.expect ( workshop::views_scene_grab ( made, bench.game, view.x, view.y, view.width, view.height, turn_x, turn_y ) == SCENE_TURN && workshop::views_scene_grab ( made, bench.game, view.x, view.y, view.width, view.height, corners [ 0 ], corners [ 1 ] ) == SCENE_SIZE, "a sprite with shapes and no bones keeps its grips" );

	workshop::action_result bone = workshop::actions_command ( bench.registry, bench.at, "bone_create name=Neck length=1" );

	molding_act ( bench, "skin_bind", id, stock::writer ( ).add ( "columns=4 rows=2 bones=\"" ).add ( bone.value ).add ( "\"" ).get ( ) );
	report.expect ( animation::skins_held ( bench.game, one ) && workshop::views_scene_grab ( made, bench.game, view.x, view.y, view.width, view.height, turn_x, turn_y ) == -1, "one that bones move has none" );

}

void tests::molding_tests ( suite& into ) {

	into.add ( "molding_shapes_move_points_without_bones", molding_shapes_move_points_without_bones );
	into.add ( "molding_shapes_ride_on_bones", molding_shapes_ride_on_bones );
	into.add ( "molding_shapes_fit_another_grid", molding_shapes_fit_another_grid );
	into.add ( "molding_actions_are_steps", molding_actions_are_steps );
	into.add ( "molding_weights_are_keyed", molding_weights_are_keyed );
	into.add ( "molding_bones_are_listed_without_gaps", molding_bones_are_listed_without_gaps );
	into.add ( "molding_brush_drags", molding_brush_drags );

}