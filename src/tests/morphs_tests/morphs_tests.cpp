#include "tests/morphs_tests/morphs_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "play/morphs/morphs.h"
#include "animation/skeletal/shelf/shelf.h"
#include "world/cells/cells.h"
#include "os/files/files/files.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool tests::morphs_bench_open ( check& report, figures_bench& made ) {

	stock::list < uint8_t > file;

	if ( !figures_bench_open ( report, made ) )
		return false;

	figure_arm ( FIGURE_GLOWING, file );
	os::file_replace ( stock::path_join ( made.root, "arm.glb" ), file.data ( ), file.count ( ) );

	return report.expect ( workshop::journal_set ( made.bench.doc, made.hero, "model_3d.path", "\"arm.glb\"" ), "the entity shows an arm with one morph target, Bulge" );

}

float tests::morphs_drawn_weight ( figures_bench& made, const char* clip, float time ) {

	graphics::mesh_item item;

	item.animated = clip != nullptr;
	item.clip = stock::text ( clip ? clip : "" );
	item.clip_time = time;
	item.loop = false;
	play::morphs_drawn ( made.bench.game, world::scenes_find ( made.bench.game, made.hero ), item );

	return item.weights.count ( ) == 1 ? item.weights [ 0 ] : -1.0f;

}

void tests::morph_weights_are_set_by_name_in_one_step ( check& report ) {

	figures_bench made;

	if ( !morphs_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	stock::text before = journal_text ( made.bench );
	int32_t steps = made.bench.doc.at;
	stock::text line = stock::writer ( ).add ( "morph_set id=@" ).natural ( made.hero ).add ( " name=" ).take ( );
	workshop::action_result set = figures_act ( made, stock::writer ( ).add ( line ).add ( "Bulge value=0.75" ).get ( ) );

	report.expect ( set.fine, set.message.get ( ) );
	report.expect ( made.bench.doc.at == steps + 1 && morphs_drawn_weight ( made, nullptr, 0.0f ) == 0.75f, "a target set by name gives the model a morph_3d and draws at that weight, in one step" );
	report.expect ( !figures_act ( made, stock::writer ( ).add ( line ).add ( "Smile value=1" ).get ( ) ).fine && made.bench.doc.at == steps + 1, "a name the model does not have is refused and changes nothing" );
	figures_act ( made, stock::writer ( ).add ( line ).add ( "Bulge" ).get ( ) );
	report.expect ( made.bench.doc.at == steps + 2 && morphs_drawn_weight ( made, nullptr, 0.0f ) == 0.0f, "without a value it goes back to the model's own weight" );
	figures_act ( made, "edit_undo" );
	report.expect ( morphs_drawn_weight ( made, nullptr, 0.0f ) == 0.75f, "undo brings the weight back" );
	figures_act ( made, "edit_undo" );
	report.expect ( journal_text ( made.bench ) == before, "and undone again the scene is as it was" );
	figures_bench_close ( made );

}

void tests::morph_weights_blend_over_the_clip ( check& report ) {

	figures_bench made;

	if ( !morphs_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	world::world& game = made.bench.game;
	world::entity one = world::scenes_find ( game, made.hero );
	const animation::shelf_model* model = animation::shelf_model_find ( "arm.glb" );
	lathe::morph_3d kept;

	world::cells_put ( game, one, game.types.morph_3d, kept );

	float clip = morphs_drawn_weight ( made, "Flex", 0.5f );

	report.expect ( clip > 0.1f && clip < 0.9f, "with no target set the Flex clip's own weight is drawn" );
	kept.set ( "Bulge", 1.0f );
	world::cells_put ( game, one, game.types.morph_3d, kept );
	report.expect ( morphs_drawn_weight ( made, "Flex", 0.5f ) == 1.0f, "a target set by the game wins over the clip" );
	kept.amount = 0.5f;
	world::cells_put ( game, one, game.types.morph_3d, kept );
	report.expect ( stock::abs ( morphs_drawn_weight ( made, "Flex", 0.5f ) - ( clip + 1.0f ) * 0.5f ) < 0.00001f, "at half its amount it is half way between the clip's weight and its own" );

	graphics::mesh_item posed;

	posed.weights.push ( 0.2f );
	play::morphs_drawn ( game, one, posed );
	report.expect ( model && posed.weights.count ( ) == 1 && stock::abs ( posed.weights [ 0 ] - 0.6f ) < 0.00001f, "and a character's posed weight is blended the same way" );
	figures_bench_close ( made );

}

void tests::morph_targets_rest_at_the_models_own_weights ( check& report ) {

	models::model face;
	models::model_node head;
	models::model_node teeth;
	animation::skeleton bones;
	animation::pose rest;
	stock::text why;

	head.name = stock::text ( "Head" );
	head.weights.push ( 0.25f );
	head.weights.push ( 0.0f );
	head.morph_names.push ( stock::text ( "Smile" ) );
	teeth.name = stock::text ( "Teeth" );
	teeth.weights.push ( 0.5f );
	teeth.morph_names.push ( stock::text ( "Smile" ) );
	face.nodes.push ( head );
	face.nodes.push ( teeth );

	if ( !report.expect ( animation::skeletons_make ( face, bones, why ) && bones.morphs.count ( ) == 3, "a head and its teeth have three morph targets" ) )
		return;

	animation::skeletons_rest ( bones, rest );
	report.expect ( rest.weights [ 0 ] == 0.25f && rest.weights [ 1 ] == 0.0f && rest.weights [ 2 ] == 0.5f, "a pose no clip moves keeps the weights the model was saved with" );
	report.expect ( bones.morphs [ 1 ].name == "Target 2" && animation::skeletons_morph_find ( bones, bones.morphs [ 2 ].key ) == 0, "a target without a name is called by its number, and one name on two meshes is one target" );

	lathe::morph_3d kept;

	kept.set ( "Smile", 1.0f );
	play::morphs_apply ( kept, bones, rest.weights );
	report.expect ( rest.weights [ 0 ] == 1.0f && rest.weights [ 1 ] == 0.0f && rest.weights [ 2 ] == 1.0f, "so a smile moves the teeth along with the head" );

}

void tests::morph_names_fill_and_free_their_places ( check& report ) {

	lathe::morph_3d kept;
	bool all = true;

	for ( int32_t i = 0; i < 64; i++ )
		all = all && kept.set ( stock::writer ( ).add ( "shape" ).number ( i ).get ( ), static_cast < float > ( i ) );

	report.expect ( all && kept.get ( "shape63" ) == 63.0f && !kept.set ( "one more", 1.0f ), "a morph_3d holds 64 targets and refuses the next" );
	kept.clear ( "shape10" );
	report.expect ( kept.get ( "shape10", -1.0f ) == -1.0f && kept.set ( "one more", 1.0f ) && kept.get ( "one more" ) == 1.0f, "a cleared one leaves its place to another" );

}

void tests::morphs_tests ( suite& into ) {

	into.add ( "morph_weights_are_set_by_name_in_one_step", morph_weights_are_set_by_name_in_one_step );
	into.add ( "morph_weights_blend_over_the_clip", morph_weights_blend_over_the_clip );
	into.add ( "morph_targets_rest_at_the_models_own_weights", morph_targets_rest_at_the_models_own_weights );
	into.add ( "morph_names_fill_and_free_their_places", morph_names_fill_and_free_their_places );

}