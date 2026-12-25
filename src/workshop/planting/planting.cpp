#include "workshop/planting/planting.h"
#include "workshop/browsing/browsing.h"
#include "workshop/docking/docking.h"
#include "workshop/filling/filling.h"
#include "workshop/journal/journal.h"
#include "workshop/mixing/mixing.h"
#include "workshop/surfacing/surfacing.h"
#include "gui/widgets/number/number.h"
#include "models/trees/growing/growing.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

void workshop::planting_register ( action_registry& registry ) {

	stock::writer kinds;

	for ( int32_t i = 0; i < TREE_KINDS; i++ )
		kinds.add ( i > 0 ? " " : "" ).add ( models::tree_growers [ i ].name );

	const argument_row path = { .name = "path", .tip = "The .tree file in the game's folder", .required = true };
	const argument_row variant = { .name = "variant", .kind = argument_kind::NUMBER, .tip = "Which of the recipe's trees; every number is another one", .fallback = "0", .least = 0.0, .most = TREE_VARIANTS_MOST };
	const argument_row age = { .name = "age", .kind = argument_kind::NUMBER, .tip = "0 is a seedling and 1 fully grown; left out, the recipe's own age", .least = 0.0, .most = 1.0 };
	const action_row rows [ ] = {
		{
			.name = "tree_new",
			.title = "New tree",
			.description = "Writes a new .tree file, the recipe of a tree, and shows it in the Tree view.",
			.menu = "Game/New/New tree",
			.keywords = "tree plant oak pine birch palm bush foliage grow create vegetation",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = planting_new,
			.arguments = { { .name = "path", .tip = "Where it goes in the game's folder, ending .tree", .required = true }, { .name = "kind", .kind = argument_kind::CHOICE, .tip = "The kind of tree to start from", .fallback = "oak", .choices = kinds.get ( ) } }
		},
		{
			.name = "tree_set",
			.title = "Change tree",
			.description = "Sets one part of a tree's recipe: a number, three numbers for a color, a word or a picture's path. Every tree grown from it changes with it. It is one step.",
			.keywords = "tree branch leaf trunk bark seed age height recipe",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_PROJECT,
			.run = planting_set,
			.arguments = { path, { .name = "field", .tip = "The part of the recipe, such as height, branch_count or leaf_color", .required = true }, { .name = "value", .tip = "The new value; an empty one takes a picture away" } }
		},
		{
			.name = "tree_open",
			.title = "Open tree",
			.description = "Shows a tree's recipe in the Tree view, with the tree it grows.",
			.menu = "Game/Open/Open tree",
			.keywords = "tree view edit show plant",
			.needs = ACTION_NEEDS_PROJECT,
			.journaled = false,
			.run = planting_show,
			.arguments = { path }
		},
		{
			.name = "tree_place",
			.title = "Place trees",
			.description = "Places one tree in the scene, or a grove of up to 200 in which each is another variant. It is one step.",
			.keywords = "tree forest grove plant scatter variants entity",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.run = planting_place,
			.arguments = {
				path,
				{ .name = "count", .kind = argument_kind::NUMBER, .tip = "How many", .fallback = "1", .least = 1.0, .most = PLANTING_MOST },
				variant,
				age,
				{ .name = "x", .kind = argument_kind::NUMBER, .tip = "Where across, in units", .fallback = "0" },
				{ .name = "y", .kind = argument_kind::NUMBER, .tip = "Where up, in units", .fallback = "0" },
				{ .name = "z", .kind = argument_kind::NUMBER, .tip = "Where along, in units", .fallback = "0" }
			}
		},
		{
			.name = "tree_use",
			.title = "Use tree",
			.description = "Gives an entity this tree as its model. It is one step.",
			.keywords = "tree model entity assign replace",
			.needs = ACTION_NEEDS_DOCUMENT | ACTION_NEEDS_STOPPED | ACTION_NEEDS_PROJECT,
			.run = planting_use,
			.arguments = { { .name = "id", .kind = argument_kind::ENTITY, .tip = "The entity to become the tree, as @id", .required = true }, path, variant, age }
		}
	};

	actions_rows ( registry, rows );

}

bool workshop::planting_named ( const stock::text& path, stock::text& why ) {

	if ( models::trees_is ( path ) && path.find ( "?" ) < 0 )
		return true;

	why = stock::text ( "a tree's path ends in .tree" );

	return false;

}

bool workshop::planting_open ( const action_context& at, const action_values& given, planting_edit& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	out.path = browsing_within ( *at.game, given.get ( "path" ) );
	out.file = browsing_place ( *at.game, out.path );

	if ( !planting_named ( out.path, why ) )
		return false;

	if ( os::file_load ( out.file, bytes ) != os::file_error::NONE ) {

		why = stock::writer ( ).add ( "there is no tree at " ).add ( out.path ).add ( "; tree_new makes one" ).take ( );

		return false;

	}

	out.before.set ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ) );

	return models::trees_parse ( out.before.get ( ), out.before.size ( ), out.made, why );

}

bool workshop::planting_store ( action_context& at, const planting_edit& edit, action_result& out ) {

	stock::text after = models::trees_text ( edit.made );

	out.value = edit.path;

	if ( after == edit.before || journal_file ( *at.doc, edit.file.get ( ), edit.before, after, mixing_write, "Change tree" ) )
		return true;

	out.message = at.doc->problem;

	return false;

}

bool workshop::planting_new ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path ( given.get ( "path" ) );
	stock::text file = browsing_place ( *at.game, path );
	models::tree_recipe made;

	if ( !planting_named ( path, out.message ) || !models::trees_grower ( stock::text ( given.get ( "kind" ) ), made ) )
		return false;

	if ( os::file_exists ( file ) ) {

		out.message = stock::writer ( ).add ( "there is already a " ).add ( path ).take ( );

		return false;

	}

	os::folder_create ( stock::path_parent ( file ) );

	if ( !mixing_write ( file, models::trees_text ( made ), out.message ) || !planting_show ( at, given, out ) )
		return false;

	out.message = stock::writer ( ).add ( "made " ).add ( path ).take ( );

	return true;

}

bool workshop::planting_set ( action_context& at, const action_values& given, action_result& out ) {

	planting_edit edit;
	stock::text field ( given.get ( "field" ) );
	stock::text value ( given.get ( "value" ) );

	if ( !planting_open ( at, given, edit, out.message ) )
		return false;

	int32_t known = models::trees_field_find ( field );

	if ( known >= 0 && models::trees_field ( known ).row->kind == models::tree_kind::PICTURE && !value.empty ( ) ) {

		stock::text folder = stock::path_normalize ( stock::path_parent ( edit.file ) );
		stock::text picture = stock::path_normalize ( stock::path_is_absolute ( value ) ? value : stock::path_join ( folder, value ) );

		if ( !stock::path_holds ( folder, picture ) || !stock::path_relative_to ( picture, folder, value ) || !os::file_exists ( picture ) ) {

			out.message = stock::writer ( ).add ( stock::path_name ( picture ) ).add ( stock::path_holds ( folder, picture ) ? " is not in the tree's folder" : " must be in the tree's folder or below it" ).take ( );

			return false;

		}

	}

	if ( !models::trees_field_put ( edit.made, field, value, out.message ) )
		return false;

	out.message = stock::writer ( ).add ( "changed " ).add ( field ).add ( " of " ).add ( edit.path ).take ( );

	return planting_store ( at, edit, out );

}

bool workshop::planting_show ( action_context& at, const action_values& given, action_result& out ) {

	stock::text path = browsing_within ( *at.game, given.get ( "path" ) );

	if ( !planting_named ( path, out.message ) )
		return false;

	if ( !os::file_exists ( browsing_place ( *at.game, path ) ) ) {

		out.message = stock::writer ( ).add ( "there is no tree at " ).add ( path ).add ( "; tree_new makes one" ).take ( );

		return false;

	}

	if ( at.planting )
		at.planting->path = path;

	if ( at.layout )
		dock_show ( *at.layout, static_cast < int32_t > ( dock_view::TREE ) );

	out.value = path;
	out.message = stock::writer ( ).add ( "showing " ).add ( path ).take ( );

	return true;

}

bool workshop::planting_variant ( const action_context& at, const action_values& given, planting_edit& edit, models::tree_asked& asked, models::tree_recipe& wanted, stock::text& why ) {

	if ( !planting_open ( at, given, edit, why ) )
		return false;

	wanted = edit.made;
	asked.variant = static_cast < int32_t > ( planting_number ( given, "variant", 0.0 ) );
	wanted.age = static_cast < float > ( planting_number ( given, "age", static_cast < double > ( wanted.age ) ) );

	return true;

}

double workshop::planting_number ( const action_values& given, const char* name, double usual ) {

	stock::text typed ( given.get ( name ) );
	double read = usual;

	return !typed.empty ( ) && gui::number_read ( typed, read ) ? read : usual;

}

bool workshop::planting_place ( action_context& at, const action_values& given, action_result& out ) {

	planting_edit edit;
	models::tree_asked asked;
	models::tree_recipe wanted;
	models::tree_grown grown;
	const double place [ 3 ] = { planting_number ( given, "x", 0.0 ), planting_number ( given, "y", 0.0 ), planting_number ( given, "z", 0.0 ) };

	if ( !planting_variant ( at, given, edit, asked, wanted, out.message ) || !models::trees_grow ( wanted, grown, out.message ) )
		return false;

	int32_t trees = static_cast < int32_t > ( planting_number ( given, "count", 1.0 ) );
	stock::text name = stock::path_stem ( edit.path );
	float apart = stock::max ( stock::max ( grown.reach.x, grown.reach.z ) * 2.0f, wanted.height * 0.25f ) * PLANTING_APART;
	uint64_t group = trees > 1 ? journal_create ( *at.doc ) : 0;
	uint64_t made = group;
	bool fine = true;

	if ( group )
		fine = entity_filler ( *at.doc, group ).text ( "name.value", stock::writer ( ).add ( name ).add ( " grove" ).take ( ) ).place ( "position.value", place [ 0 ], place [ 1 ], place [ 2 ] ).fine;

	for ( int32_t i = 0; fine && i < trees; i++ ) {

		float away = stock::sqrt ( static_cast < float > ( i ) ) * apart;
		float around = static_cast < float > ( i ) * 137.5f * stock::pi_float / 180.0f;
		uint64_t id = journal_create ( *at.doc );
		double x = static_cast < double > ( away * stock::cos ( around ) ) + ( group ? 0.0 : place [ 0 ] );
		double z = static_cast < double > ( away * stock::sin ( around ) ) + ( group ? 0.0 : place [ 2 ] );

		fine = entity_filler ( *at.doc, id ).text ( "name.value", name ).place ( "position.value", x, group ? 0.0 : place [ 1 ], z ).text ( "model_3d.path", models::trees_path ( edit.path, edit.made, wanted, asked ) ).fine;
		fine = fine && ( !group || journal_move ( *at.doc, id, group, i ) );
		made = group ? group : id;
		asked.variant++;

	}

	if ( !fine ) {

		out.message = at.doc->problem;

		return false;

	}

	out.value = stock::writer ( ).letter ( '@' ).natural ( made ).take ( );
	out.message = stock::writer ( ).add ( "placed " ).number ( trees ).add ( trees == 1 ? " tree of " : " trees of " ).add ( edit.path ).take ( );

	return true;

}

bool workshop::planting_use ( action_context& at, const action_values& given, action_result& out ) {

	planting_edit edit;
	models::tree_asked asked;
	models::tree_recipe wanted;

	if ( !planting_variant ( at, given, edit, asked, wanted, out.message ) )
		return false;

	if ( !entity_filler ( *at.doc, actions_id ( given.get ( "id" ) ) ).text ( "model_3d.path", models::trees_path ( edit.path, edit.made, wanted, asked ) ).fine ) {

		out.message = at.doc->problem;

		return false;

	}

	out.value = stock::text ( given.get ( "id" ) );
	out.message = stock::writer ( ).add ( "it is " ).add ( edit.path ).add ( " now" ).take ( );

	return true;

}

stock::text workshop::planting_free ( const project& game, const stock::text& stem ) {

	for ( int32_t i = 1; ; i++ ) {

		stock::writer tried;

		tried.add ( stem );

		if ( i > 1 )
			tried.letter ( ' ' ).number ( i );

		stock::text path = tried.add ( TREE_ENDING ).take ( );

		if ( !os::file_exists ( browsing_place ( game, path ) ) )
			return path;

	}

}

void workshop::planting_look ( planting_sheet& sheet, const project* game ) {

	os::file_facts facts;

	if ( !game || sheet.path.empty ( ) )
		return;

	stock::text file = browsing_place ( *game, sheet.path );
	int64_t stamp = os::file_look ( file, facts ) == os::file_error::NONE ? facts.modified * 31 + facts.size : 0;
	bool other = !( sheet.path == sheet.shown );

	if ( !other && stamp == sheet.stamp )
		return;

	stock::list < uint8_t > bytes;

	sheet.shown = sheet.path;
	sheet.stamp = stamp;
	sheet.problem = stock::text ( );
	sheet.dragged = -1;

	if ( !planting_named ( sheet.path, sheet.problem ) )
		return;

	if ( os::file_load ( file, bytes ) != os::file_error::NONE ) {

		sheet.problem = stock::writer ( ).add ( "there is no tree at " ).add ( sheet.path ).take ( );

		return;

	}

	if ( !models::trees_parse ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), sheet.own, sheet.problem ) )
		return;

	sheet.laid = sheet.own;
	planting_measure ( sheet );

	if ( !other )
		return;

	sheet.first = sheet.own;
	sheet.asked = models::tree_asked ( );
	sheet.growing = 0;
	sheet.away = 1.0f;

}

void workshop::planting_measure ( planting_sheet& sheet ) {

	models::tree_recipe whole = sheet.own;
	models::tree_grown grown;

	whole.age = stock::max ( whole.age, 0.05f );

	if ( !models::trees_grow ( whole, grown, sheet.problem ) )
		return;

	sheet.top = 0.0f;
	sheet.reach = 0.0f;

	for ( const models::tree_ring& ring : grown.rings ) {

		sheet.top = stock::max ( sheet.top, ring.place.y );
		sheet.reach = stock::max ( sheet.reach, stock::max ( stock::abs ( ring.place.x ), stock::abs ( ring.place.z ) ) );

	}

	sheet.top += whole.leaf_count > 0 ? whole.leaf_size * 0.7f : 0.0f;
	sheet.reach = ( sheet.reach + ( whole.leaf_count > 0 ? whole.leaf_size * 0.7f : 0.0f ) ) * 2.0f;

}

stock::text workshop::planting_path ( const planting_sheet& sheet, int32_t variant, float age ) {

	models::tree_recipe wanted = sheet.laid;
	models::tree_asked asked = sheet.asked;

	asked.variant = variant;
	wanted.age = age;

	return models::trees_path ( sheet.path, sheet.first, wanted, asked );

}