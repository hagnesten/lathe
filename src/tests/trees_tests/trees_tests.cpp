#include "tests/trees_tests/trees_tests.h"
#include "tests/build_tests/build_tests.h"
#include "tests/gpu_reference_tests/gpu_reference_tests.h"
#include "content/kinds/kinds.h"
#include "models/fitting/fitting.h"
#include "models/glb/glb.h"
#include "models/loading/loading.h"
#include "graphics/meshes/meshes.h"
#include "graphics/offscreen/offscreen.h"
#include "graphics/packs/packs.h"
#include "image/resize/resize.h"
#include "models/trees/coloring/coloring.h"
#include "models/trees/covering/covering.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/matrices/matrices.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

models::tree_recipe tests::trees_recipe ( const char* name ) {

	models::tree_recipe out;

	models::trees_grower ( stock::text ( name ), out );

	return out;

}

bool tests::trees_same ( const models::model& a, const models::model& b ) {

	return a.vertices.count ( ) == b.vertices.count ( ) && a.indices.count ( ) == b.indices.count ( ) && stock::bytes_equal ( a.vertices.data ( ), b.vertices.data ( ), static_cast < int64_t > ( a.vertices.count ( ) ) * static_cast < int64_t > ( sizeof ( models::model_vertex ) ) ) && stock::bytes_equal ( a.indices.data ( ), b.indices.data ( ), static_cast < int64_t > ( a.indices.count ( ) ) * 4 );

}

int32_t tests::trees_turned_in ( const models::model& made, int32_t part ) {

	const models::model_part& of = made.parts [ part ];
	int32_t wrong = 0;

	for ( int32_t i = of.first_index; i < of.first_index + of.index_count; i += 3 ) {

		stock::vector3 corners [ 3 ];
		stock::vector3 normal;

		for ( int32_t k = 0; k < 3; k++ ) {

			const models::model_vertex& one = made.vertices [ static_cast < int32_t > ( made.indices [ i + k ] ) ];

			corners [ k ] = { one.position [ 0 ], one.position [ 1 ], one.position [ 2 ] };
			normal = normal + stock::vector3 { one.normal [ 0 ], one.normal [ 1 ], one.normal [ 2 ] };

		}

		stock::vector3 facing = stock::cross ( corners [ 1 ] - corners [ 0 ], corners [ 2 ] - corners [ 0 ] );

		wrong += stock::dot ( facing, normal ) < 0.0f ? 1 : 0;

	}

	return wrong;

}

void tests::trees_keep_their_recipe ( check& report ) {

	for ( const models::tree_grower& one : models::tree_growers ) {

		models::tree_recipe first;
		models::tree_recipe second;
		stock::text why;
		bool same = true;

		report.expect ( models::trees_grower ( stock::text ( one.name ), first ), one.name );

		stock::text written = models::trees_text ( first );

		report.expect ( models::trees_parse ( written.get ( ), written.size ( ), second, why ), "a written tree is read" );

		for ( int32_t i = 0; i < TREE_FIELDS_ALL; i++ )
			same = same && ( !models::trees_field ( i ).row || models::trees_field_same ( first, second, i ) );

		report.expect ( same && models::trees_text ( second ) == written, "and keeps every value" );

	}

	models::tree_recipe set;
	stock::text why;
	int32_t kept = 0;
	int32_t known = 0;

	for ( int32_t i = 0; i < TREE_FIELDS_ALL; i++ ) {

		models::tree_field field = models::trees_field ( i );

		if ( !field.row )
			continue;

		stock::text name = models::trees_field_name ( i );
		stock::text value = field.row->kind == models::tree_kind::CHOICE ? stock::text ( field.row->choices [ 1 ] ) : field.row->kind == models::tree_kind::PICTURE ? stock::text ( "art/a \"b\".png" ) : field.row->kind == models::tree_kind::COLOR ? stock::text ( "0.25 0.5 0.75" ) : field.row->kind == models::tree_kind::WHOLE ? stock::writer ( ).number ( static_cast < int64_t > ( field.row->most ) ).take ( ) : stock::writer ( ).real ( field.row->most ).take ( );
		models::tree_recipe read;

		known++;

		bool put = models::trees_field_find ( name ) == i && models::trees_field_put ( set, name, value, why ) && models::trees_field_value ( set, i ) == value;
		stock::text written = models::trees_text ( set );

		kept += put && models::trees_parse ( written.get ( ), written.size ( ), read, why ) && models::trees_field_same ( set, read, i ) ? 1 : 0;

	}

	report.same ( kept, known, "every field is set by its name, written and read back" );

}

void tests::trees_say_what_is_wrong ( check& report ) {

	const char* files [ ] = { "lathe tree 1\nheight tall\n", "lathe tree 1\n\nleafs 4\n", "lathe tree 1\ncrown round\n", "lathe tree 2\n", "lathe tree 1\nleaf_color 1 0\n", "lathe tree 1\ntrunk_flat 1\n" };
	const char* words [ ] = { "line 2: height takes a number from", "line 3: leafs is not part of a tree", "crown takes one of even, cone", "does not start with lathe tree 1", "leaf_color takes three numbers", "trunk_flat is not part of a tree" };

	for ( int32_t i = 0; i < 6; i++ ) {

		models::tree_recipe out;
		stock::text why;

		report.expect ( !models::trees_parse ( files [ i ], stock::length ( files [ i ] ), out, why ) && why.find ( words [ i ] ) >= 0, words [ i ] );

	}

	models::tree_recipe much = trees_recipe ( "oak" );
	models::tree_grown grown;
	stock::text why;

	much.limbs [ 1 ].count = 400;
	much.limbs [ 2 ].count = 400;
	report.expect ( !models::trees_grow ( much, grown, why ) && why.find ( "lower branch_count or twig_count" ) >= 0, "a tree with too many branches says which numbers to lower" );
	much = trees_recipe ( "oak" );
	much.leaf_count = 400;
	much.limbs [ 2 ].count = 60;
	report.expect ( !models::trees_grow ( much, grown, why ) && why.find ( "lower leaf_count" ) >= 0, "and so does one with too many leaves" );

}

void tests::trees_grow_by_rule ( check& report ) {

	models::tree_recipe by = trees_recipe ( "pine" );
	stock::list < float > heights;
	stock::list < uint64_t > seeds;
	stock::text why;
	int32_t before = 0;
	float tall = 0.0f;
	bool rises = true;
	bool more = true;
	float moved = 0.0f;
	int32_t met = 0;

	by.clear = 0.0f;
	by.limbs [ 0 ].gnarl = 0.0f;

	for ( int32_t i = 1; i <= TREES_TESTS_AGES; i++ ) {

		models::tree_grown grown;

		by.age = static_cast < float > ( i ) / TREES_TESTS_AGES;
		report.expect ( models::trees_grow ( by, grown, why ), "a tree grows at every age" );
		rises = rises && grown.woods [ 0 ].length > tall;
		tall = grown.woods [ 0 ].length;

		int32_t branches = 0;

		for ( const models::tree_wood& wood : grown.woods ) {

			if ( wood.level != 1 )
				continue;

			float height = grown.rings [ wood.first_ring ].place.y;
			int32_t known = seeds.find ( wood.seed );

			branches++;

			if ( known < 0 ) {

				seeds.push ( wood.seed );
				heights.push ( height );

				continue;

			}

			met++;
			moved = stock::max ( moved, stock::abs ( heights [ known ] - height ) );

		}

		more = more && branches >= before;
		before = branches;

	}

	report.expect ( rises && stock::abs ( tall - by.height ) < 0.001f, "the trunk only grows, up to its height" );
	report.expect ( more && before == by.limbs [ 1 ].count, "branches are only added, until all are there" );
	report.expect ( met > 1000 && moved < 0.01f, "and each one stays at the height where it started" );

}

void tests::trees_shed_low_branches ( check& report ) {

	models::tree_recipe by = trees_recipe ( "oak" );
	models::tree_grown young;
	models::tree_grown old;
	stock::text why;
	int32_t low_young = 0;
	int32_t low_old = 0;

	by.clear = 0.5f;
	by.age = 0.5f;
	models::trees_grow ( by, young, why );
	by.age = 1.0f;
	models::trees_grow ( by, old, why );

	float middle = by.height * ( by.limbs [ 1 ].start + ( by.limbs [ 1 ].end - by.limbs [ 1 ].start ) * 0.4f ) * 0.8f;

	for ( const models::tree_wood& wood : young.woods )
		low_young += wood.level == 1 && young.rings [ wood.first_ring ].place.y < middle ? 1 : 0;

	for ( const models::tree_wood& wood : old.woods )
		low_old += wood.level == 1 && old.rings [ wood.first_ring ].place.y < middle ? 1 : 0;

	report.expect ( low_young > 0 && low_old == 0, "a young tree has the low branches an old one has shed" );

}

void tests::trees_come_in_variants ( check& report ) {

	models::tree_recipe by = trees_recipe ( "birch" );
	stock::list < models::model > made;
	stock::text why;
	int32_t twins = 0;
	bool within = true;
	bool again = true;

	for ( int32_t i = 0; i < TREES_TESTS_VARIANTS; i++ ) {

		models::model one;
		models::model two;
		models::tree_recipe varied = by;
		models::tree_asked asked;

		asked.variant = i;
		report.expect ( models::trees_make ( by, asked, stock::text ( ), one, why ) && models::trees_make ( by, asked, stock::text ( ), two, why ), "every variant is a tree" );
		again = again && trees_same ( one, two );
		models::trees_vary ( varied, i );
		within = within && stock::abs ( varied.height / by.height - 1.0f ) <= by.vary + 0.001f;

		for ( const models::model& other : made )
			twins += trees_same ( one, other ) ? 1 : 0;

		made.push ( stock::move ( one ) );

	}

	report.expect ( again, "the same variant is the same tree each time" );
	report.same ( twins, 0, "no two variants are alike" );
	report.expect ( within, "and none is further off than the recipe allows" );

}

void tests::trees_have_levels_of_detail ( check& report ) {

	for ( const models::tree_grower& one : models::tree_growers ) {

		models::tree_recipe by = trees_recipe ( one.name );
		models::tree_asked asked;
		models::model full;
		stock::text why;
		int32_t before = 0;

		for ( int32_t level = 0; level < TREE_LEVELS; level++ ) {

			models::model made;

			asked.level = level;
			report.expect ( models::trees_make ( by, asked, stock::text ( ), made, why ), one.name );
			report.expect ( level == 0 || made.indices.count ( ) * 10 < before * 8, "each level has fewer triangles than the one before" );
			before = made.indices.count ( );

			if ( level == 0 ) {

				full = stock::move ( made );

				continue;

			}

			float high = full.high [ 1 ] - full.low [ 1 ];

			stock::text said = stock::writer ( ).add ( one.name ).add ( " level " ).number ( level ).add ( ": " ).number ( made.indices.count ( ) / 3 ).add ( " triangles, top " ).real ( made.high [ 1 ] ).add ( " of " ).real ( full.high [ 1 ] ).add ( ", right " ).real ( made.high [ 0 ] ).add ( " of " ).real ( full.high [ 0 ] ).add ( ", left " ).real ( made.low [ 0 ] ).add ( " of " ).real ( full.low [ 0 ] ).take ( );

			report.expect ( stock::abs ( made.high [ 1 ] - full.high [ 1 ] ) < high * 0.15f && stock::abs ( made.high [ 0 ] - full.high [ 0 ] ) < high * 0.2f && stock::abs ( made.low [ 0 ] - full.low [ 0 ] ) < high * 0.2f, said.get ( ) );

		}

	}

}

void tests::trees_put_leaves_on_branches ( check& report ) {

	models::tree_recipe by = trees_recipe ( "pine" );
	models::tree_grown bare;
	models::tree_grown full;
	stock::text why;
	int32_t inner = 0;
	bool outer = true;

	by.leaf_inner = 0;
	report.expect ( models::trees_grow ( by, bare, why ), why.get ( ) );
	by.leaf_inner = 12;
	report.expect ( models::trees_grow ( by, full, why ) && full.leaves.count ( ) > bare.leaves.count ( ), "leaf_inner adds leaf cards" );

	for ( const models::tree_leaf& leaf : full.leaves ) {

		if ( full.woods [ leaf.wood ].level != 1 )
			continue;

		inner++;
		outer = outer && leaf.along >= TREE_LEAF_INNER_FROM;

	}

	report.same ( inner, full.leaves.count ( ) - bare.leaves.count ( ), "all of them on the branches themselves" );
	report.expect ( outer, "and none on the third nearest the trunk" );
	by.leaf_count = 0;
	report.expect ( models::trees_grow ( by, full, why ) && full.leaves.empty ( ), "a tree with no leaves on its twigs is bare" );

}

void tests::trees_paint_twigs_of_small_leaves ( check& report ) {

	models::tree_recipe by = trees_recipe ( "oak" );
	models::tree_sprig sprig;
	bool inside = true;
	float longest = 0.0f;

	models::coloring_sprig ( by, sprig );

	for ( const models::tree_sprig_leaf& one : sprig.leaves ) {

		float x = one.x + one.along_x * one.length;
		float y = one.y + one.along_y * one.length;

		longest = stock::max ( longest, one.length * by.leaf_size );
		inside = inside && stock::abs ( x ) <= by.leaf_width * 0.5f && y >= 0.0f && y <= 1.0f;

	}

	report.expect ( sprig.leaves.count ( ) >= 16 && sprig.stems.count ( ) > 2, "an oak card holds a twig with side shoots and many leaves" );
	report.expect ( longest > 0.08f && longest < 0.14f, stock::writer ( ).add ( "whose longest is " ).fixed ( longest * 100.0f, 1 ).add ( " cm" ).take ( ).get ( ) );
	report.expect ( inside, "and all of them end on the card" );

	models::tree_sprig one;

	by.leaf_sprig = 1;
	models::coloring_sprig ( by, one );
	report.expect ( one.leaves.count ( ) == 1 && one.stems.empty ( ), "a single leaf still fills its card" );

	for ( int32_t i = 0; i < 400; i++ ) {

		stock::random_state drawn = stock::random_seeded ( static_cast < uint64_t > ( i ) + 1 );

		by.leaf_sprig = 1 + static_cast < int32_t > ( stock::random_below ( drawn, 96 ) );
		by.leaf_length = stock::random_between ( drawn, 0.05f, 0.42f );
		by.leaf_width = stock::random_between ( drawn, 0.02f, 4.0f );

		models::tree_sprig other;

		models::coloring_sprig ( by, other );

		for ( const models::tree_sprig_leaf& each : other.leaves )
			inside = inside && stock::is_finite ( each.length + each.x + each.y ) && each.length <= 1.0f;

	}

	report.expect ( inside, "whatever the recipe asks for" );

}

void tests::trees_bend_their_leaf_cards ( check& report ) {

	models::tree_recipe by = trees_recipe ( "oak" );
	models::tree_grown grown;
	models::model bent;
	models::model flat;
	models::model lower;
	stock::text why;

	if ( !report.expect ( models::trees_grow ( by, grown, why ) && models::trees_mesh ( by, grown, 0, bent, why ) && models::trees_mesh ( by, grown, 1, lower, why ), why.get ( ) ) )
		return;

	by.leaf_bend = 0.0f;
	models::trees_mesh ( by, grown, 0, flat, why );
	report.expect ( bent.parts [ 1 ].index_count == grown.leaves.count ( ) * 24 && flat.parts [ 1 ].index_count == grown.leaves.count ( ) * 6, "a bent card has 8 triangles and a flat one 2" );
	report.expect ( lower.parts [ 1 ].index_count < flat.parts [ 1 ].index_count, "the lower levels keep flat cards" );

	int32_t thick = 0;

	for ( int32_t i = 0; i < grown.leaves.count ( ); i++ ) {

		const models::model_vertex* card = &bent.vertices [ static_cast < int32_t > ( bent.indices [ bent.parts [ 1 ].first_index + i * 24 ] ) ];
		stock::vector3 across = stock::vector3 { card [ 2 ].position [ 0 ] - card [ 0 ].position [ 0 ], card [ 2 ].position [ 1 ] - card [ 0 ].position [ 1 ], card [ 2 ].position [ 2 ] - card [ 0 ].position [ 2 ] };
		stock::vector3 middle = stock::vector3 { card [ 1 ].position [ 0 ] - card [ 0 ].position [ 0 ], card [ 1 ].position [ 1 ] - card [ 0 ].position [ 1 ], card [ 1 ].position [ 2 ] - card [ 0 ].position [ 2 ] } - across * 0.5f;

		thick += stock::length ( middle ) > stock::length ( across ) * 0.2f ? 1 : 0;

	}

	report.same ( thick, grown.leaves.count ( ), "and none of them is a line from any side" );

}

void tests::trees_hold_their_lower_levels_down ( check& report ) {

	const int32_t most [ TREE_LEVELS ] = { TREE_LEAVES_MOST, 6000, 2600, 950 };
	models::tree_recipe by = trees_recipe ( "pine" );

	by.leaf_count = 60;

	for ( int32_t level = 1; level < TREE_LEVELS; level++ ) {

		models::tree_asked asked;
		models::model made;
		stock::text why;

		asked.level = level;
		report.expect ( models::trees_make ( by, asked, stock::text ( ), made, why ), why.get ( ) );

		int32_t cards = made.parts [ 1 ].index_count / 6;

		report.expect ( cards > most [ level ] * 9 / 10 && cards < most [ level ] * 11 / 10, stock::writer ( ).add ( "a very full tree has about " ).number ( most [ level ] ).add ( " leaf cards at level " ).number ( level ).add ( ", not " ).number ( cards ).take ( ).get ( ) );

	}

}

void tests::trees_carry_bend_weights ( check& report ) {

	models::tree_recipe by = trees_recipe ( "oak" );
	models::model made;
	stock::text why;
	bool within = true;
	float foot = 0.0f;
	float top = 0.0f;
	float tips = 1.0f;

	by.limbs [ 2 ].count = 4;
	report.expect ( models::trees_make ( by, models::tree_asked ( ), stock::text ( ), made, why ) && made.sways.count ( ) == made.vertices.count ( ), "every corner has its weights" );

	for ( int32_t i = 0; i < made.sways.count ( ); i++ ) {

		const models::model_sway& one = made.sways [ i ];
		float height = made.vertices [ i ].position [ 1 ];

		within = within && one.trunk >= 0.0f && one.trunk <= 1.0f && one.branch >= 0.0f && one.branch <= 1.0f && one.phase >= 0.0f && one.phase <= 1.0f;
		foot = height <= 0.0f && one.branch == 0.0f ? stock::max ( foot, one.trunk ) : foot;
		top = stock::max ( top, one.trunk );

	}

	const models::model_part& leaves = made.parts [ 1 ];

	for ( int32_t i = leaves.first_index; i < leaves.first_index + leaves.index_count; i++ ) {

		int32_t v = static_cast < int32_t > ( made.indices [ i ] );

		if ( made.vertices [ v ].uv [ 1 ] == 0.0f )
			tips = stock::min ( tips, made.sways [ v ].leaf );

	}

	report.expect ( within && foot == 0.0f && top > 0.9f && tips == 1.0f, "the foot stands still, the top and the leaf tips move most" );

	models::fitting wanted;

	wanted.smooth = 30.0f;
	models::fitting_apply ( made, wanted );
	report.same ( made.sways.count ( ), made.vertices.count ( ), "and they follow their corners through the import settings" );

}

void tests::trees_face_outward ( check& report ) {

	for ( const models::tree_grower& one : models::tree_growers ) {

		models::model made;
		stock::text why;
		bool whole = true;

		models::trees_make ( trees_recipe ( one.name ), models::tree_asked ( ), stock::text ( ), made, why );

		for ( const models::model_vertex& vertex : made.vertices ) {

			float length = vertex.normal [ 0 ] * vertex.normal [ 0 ] + vertex.normal [ 1 ] * vertex.normal [ 1 ] + vertex.normal [ 2 ] * vertex.normal [ 2 ];

			whole = whole && stock::abs ( length - 1.0f ) < 0.01f && stock::is_finite ( vertex.position [ 0 ] + vertex.position [ 1 ] + vertex.position [ 2 ] );

		}

		report.expect ( whole, one.name );
		report.expect ( trees_turned_in ( made, 0 ) * 200 < made.parts [ 0 ].index_count / 3, "its wood faces outward" );

	}

}

void tests::trees_open_as_models ( check& report ) {

	stock::text root;

	if ( !report.expect ( os::folder_temp_make ( "trees", root ) == os::file_error::NONE, "a folder for the trees" ) )
		return;

	stock::text path = stock::path_join ( root, stock::text ( "oak.tree" ) );
	models::tree_recipe by = trees_recipe ( "bush" );
	models::tree_recipe wanted = by;
	models::tree_asked asked;
	models::model plain;
	models::model changed;
	stock::text why;

	build_write ( root, "oak.tree", models::trees_text ( by ).get ( ) );
	report.expect ( models::loading_known ( path ) && content::kinds_of ( stock::text ( "oak.tree?variant=3&age=0.5" ) ) == content::asset_kind::MODEL, "a tree is a model, with or without words after it" );
	report.expect ( models::model_load ( path, plain, why ) && plain.parts.count ( ) == 2 && plain.images.count ( ) == 3 && plain.parts [ 0 ].material == TREE_BARK_NAME && plain.parts [ 1 ].cutout > 0.0f, "it opens with bark, bumps and leaves" );
	wanted.age = 0.5f;
	wanted.leaf_color [ 0 ] = 0.75f;
	asked.variant = 3;
	asked.level = 1;

	stock::text worded = models::trees_path ( path, by, wanted, asked );

	report.expect ( worded.ends ( "oak.tree?variant=3&level=1&age=0.5&leaf_color=0.75,0.3,0.09" ), "a changed value goes into the path" );
	report.expect ( models::model_load ( worded, changed, why ) && !trees_same ( plain, changed ), "and grows another tree from the same file" );
	report.expect ( !models::model_load ( stock::writer ( ).add ( path ).add ( "?age=old" ).take ( ), changed, why ) && why.find ( "age takes a number from 0.0 to 1.0" ) >= 0 && !models::model_load ( stock::writer ( ).add ( path ).add ( "?level=9" ).take ( ), changed, why ) && why.find ( "0 to 3" ) >= 0, "a wrong word says what it takes" );
	by.leaf_picture = stock::text ( "sprig.png" );
	build_write ( root, "oak.tree", models::trees_text ( by ).get ( ) );
	report.expect ( !models::model_load ( path, changed, why ) && why.find ( "sprig.png is not in the tree's folder" ) >= 0, "a picture that is not there is named" );

	stock::list < stock::text > beside;

	models::loading_side_files ( path, beside );
	report.expect ( beside.count ( ) == 1 && beside [ 0 ] == "sprig.png" && models::trees_rests_on ( stock::path_normalize ( worded ), stock::path_normalize ( stock::path_join ( root, stock::text ( "sprig.png" ) ) ) ), "and goes with the tree, which is read again when it changes" );
	os::folder_remove_tree ( root );

}

void tests::trees_keep_their_cover_from_afar ( check& report ) {

	const char* names [ 3 ] = { "pine", "birch", "willow" };

	for ( const char* name : names ) {

		image::picture painted;
		stock::list < image::picture > plain;
		stock::list < image::picture > kept;
		int64_t counts [ 256 ] = { };
		double shares [ 3 ] = { };

		if ( !report.expect ( models::coloring_leaf ( trees_recipe ( name ), painted ) && graphics::packs_levels ( painted, plain ) && graphics::packs_levels ( painted, kept, TREE_CUTOUT ), "the leaf's picture has smaller sizes" ) )
			return;

		const image::picture* looked [ 3 ] = { &plain [ 0 ], &plain [ 4 ], &kept [ 4 ] };

		for ( int32_t i = 0; i < 3; i++ ) {

			image::mip_alphas ( *looked [ i ], counts );

			for ( int32_t a = 128; a < 256; a++ )
				shares [ i ] += static_cast < double > ( counts [ a ] );

			shares [ i ] /= static_cast < double > ( looked [ i ]->width * looked [ i ]->height );

		}

		report.expect ( stock::abs ( static_cast < float > ( shares [ 2 ] - shares [ 0 ] ) ) < 0.06f, stock::writer ( ).add ( name ).add ( ": of the whole picture " ).fixed ( shares [ 0 ], 3 ).add ( " is leaf, at a sixteenth " ).fixed ( shares [ 2 ], 3 ).add ( ", and without care " ).fixed ( shares [ 1 ], 3 ).take ( ).get ( ) );

	}

}

bool tests::trees_card_fill ( graphics::canvas& paint, gpu::commands list, void* given ) {

	const trees_card& one = *static_cast < const trees_card* > ( given );
	graphics::scene_view view;
	graphics::mesh_item leaf;
	stock::matrix4 look = stock::look_at ( one.eye, one.middle, one.up );
	stock::matrix4 lens = stock::perspective ( stock::pi_float / 9.0f, 1.0f, 0.1f, 100.0f );
	stock::matrix4 both = lens * look;

	paint.content_root = one.root;
	stock::bytes_copy ( view.view_projection, &both, 64 );
	view.eye [ 0 ] = one.eye.x;
	view.eye [ 1 ] = one.eye.y;
	view.eye [ 2 ] = one.eye.z;
	leaf.file = one.file;
	view.items.push ( leaf );

	return graphics::canvas_scene ( paint, view, 0.0f, 0.0f, static_cast < float > ( TREES_CARD_SIZE ), static_cast < float > ( TREES_CARD_SIZE ) );

}

int32_t tests::trees_card_seen ( gpu::device on, trees_card& one, const char* file, float degrees, stock::text& why ) {

	stock::list < uint8_t > pixels;
	float angle = degrees * stock::pi_float / 180.0f;
	int32_t seen = 0;

	one.file = stock::text ( file );
	one.eye = one.middle + ( one.along * stock::cos ( angle ) + one.facing * stock::sin ( angle ) ) * TREES_CARD_AWAY;

	if ( !graphics::offscreen_draw ( on, TREES_CARD_SIZE, TREES_CARD_SIZE, nullptr, trees_card_fill, &one, pixels, why ) )
		return -1;

	for ( int32_t i = 0; i + 3 < pixels.count ( ); i += 4 )
		if ( pixels [ i ] > pixels [ i + 1 ] + 25 && pixels [ i ] > pixels [ i + 2 ] + 25 )
			seen++;

	return seen;

}

void tests::trees_fade_cards_seen_from_their_edge ( check& report ) {

	trees_card one;
	models::tree_recipe by;
	models::model leaf;
	stock::list < uint8_t > file;
	stock::list < uint8_t > beside;
	stock::text why;

	if ( !report.expect ( os::folder_temp_make ( "trees", one.root ) == os::file_error::NONE, "a folder for the tree" ) )
		return;

	for ( int32_t i = 1; i < TREE_LIMBS; i++ )
		by.limbs [ i ].count = 0;

	by.height = 0.05f;
	by.width = 0.002f;
	by.leaf_count = 1;
	by.leaf_size = 2.0f;
	by.leaf_vary = 0.0f;
	by.leaf_sprig = 1;
	by.leaf_shape = static_cast < int32_t > ( models::tree_leaf_shape::ROUND );

	for ( int32_t c = 0; c < 3; c++ )
		by.leaf_color [ c ] = by.leaf_mix [ c ] = c == 0 ? 1.0f : 0.05f;

	build_write ( one.root, "leaf.tree", models::trees_text ( by ).get ( ) );

	bool made = models::model_load ( stock::path_join ( one.root, "leaf.tree" ), leaf, why ) && leaf.parts.count ( ) == 2 && leaf.parts [ 1 ].cards && leaf.parts [ 1 ].index_count == 6 && models::glb_write ( leaf, nullptr, file, beside, why ) && os::file_replace ( stock::path_join ( one.root, "sheet.glb" ), file.data ( ), file.count ( ) ) == os::file_error::NONE;

	if ( !report.expect ( made, why.empty ( ) ? "a tree of one leaf card is made, and the same leaf as a plain model" : why.get ( ) ) ) {

		os::folder_remove_tree ( one.root );

		return;

	}

	stock::vector3 least;
	stock::vector3 most;
	stock::vector3 corners [ 3 ];

	for ( int32_t i = 0; i < 6; i++ ) {

		const float* at = leaf.vertices [ static_cast < int32_t > ( leaf.indices [ leaf.parts [ 1 ].first_index + i ] ) ].position;
		stock::vector3 corner { at [ 0 ], at [ 1 ], at [ 2 ] };

		least = i == 0 ? corner : stock::vector3 { stock::min ( least.x, corner.x ), stock::min ( least.y, corner.y ), stock::min ( least.z, corner.z ) };
		most = i == 0 ? corner : stock::vector3 { stock::max ( most.x, corner.x ), stock::max ( most.y, corner.y ), stock::max ( most.z, corner.z ) };

		if ( i < 3 )
			corners [ i ] = corner;

	}

	one.middle = ( least + most ) * 0.5f;
	one.along = stock::normalize ( corners [ 1 ] - corners [ 0 ] );
	one.facing = stock::normalize ( stock::cross ( corners [ 1 ] - corners [ 0 ], corners [ 2 ] - corners [ 0 ] ) );
	one.up = stock::cross ( one.along, one.facing );

	gpu::device on = reference_device_open ( report );

	if ( !gpu::device_valid ( on ) ) {

		os::folder_remove_tree ( one.root );

		return;

	}

	int32_t front = trees_card_seen ( on, one, "leaf.tree", 90.0f, why );
	int32_t slant = trees_card_seen ( on, one, "leaf.tree", 30.0f, why );
	int32_t half = trees_card_seen ( on, one, "leaf.tree", 11.0f, why );
	int32_t edge = trees_card_seen ( on, one, "leaf.tree", 4.0f, why );
	int32_t sheet_slant = trees_card_seen ( on, one, "sheet.glb", 30.0f, why );
	int32_t sheet_half = trees_card_seen ( on, one, "sheet.glb", 11.0f, why );
	int32_t sheet_edge = trees_card_seen ( on, one, "sheet.glb", 4.0f, why );

	gpu::device_close ( on );
	os::folder_remove_tree ( one.root );

	stock::text said = stock::writer ( ).add ( "pixels from the front, 30, 11 and 4 degrees: " ).number ( front ).add ( ", " ).number ( slant ).add ( ", " ).number ( half ).add ( ", " ).number ( edge ).add ( "; as a plain model from 30, 11 and 4: " ).number ( sheet_slant ).add ( ", " ).number ( sheet_half ).add ( ", " ).number ( sheet_edge ).add ( ". " ).add ( why ).take ( );

	report.expect ( front > slant && slant == sheet_slant && slant > 200, said.get ( ) );
	report.expect ( half > 0 && half < sheet_half, "a card thins out as it turns its edge to the eye" );
	report.expect ( edge == 0 && sheet_edge > 0, "and is gone before it is a line, while a plain thin sheet stays" );

}
void tests::trees_survive_damage ( check& report ) {

	stock::random_state drawn = stock::random_seeded ( 318 );
	int32_t read = 0;

	for ( int32_t round = 0; round < TREES_TESTS_ROUNDS; round++ ) {

		stock::text good = models::trees_text ( trees_recipe ( models::tree_growers [ round % TREE_KINDS ].name ) );
		stock::list < char > letters;
		models::tree_recipe out;
		models::tree_asked asked;
		stock::text why;

		letters.add ( good.get ( ), good.size ( ) );

		for ( int32_t i = 0; i < 1 + round % 5; i++ ) {

			int32_t at = static_cast < int32_t > ( stock::random_below ( drawn, static_cast < uint32_t > ( letters.count ( ) ) ) );

			if ( stock::random_chance ( drawn, 0.3f ) )
				letters.resize ( stock::max ( at, 1 ) );
			else
				letters [ at ] = static_cast < char > ( stock::random_chance ( drawn, 0.6f ) ? '0' + stock::random_below ( drawn, 10 ) : stock::random_below ( drawn, 256 ) );

		}

		bool fine = models::trees_parse ( letters.data ( ), letters.count ( ), out, why );
		models::tree_grown grown;

		report.expect ( fine || !why.empty ( ), "a damaged tree says why" );
		models::trees_ask ( stock::text ( letters.data ( ), letters.count ( ) ), out, asked, why );
		read += fine ? 1 : 0;

		if ( fine && round % 8 == 0 && models::trees_grow ( out, grown, why ) )
			report.expect ( !grown.rings.empty ( ) && stock::is_finite ( grown.rings.back ( ).place.x + grown.rings.back ( ).place.y ), "and what still reads still grows" );

	}

	report.expect ( read > TREES_TESTS_ROUNDS / 20, "some damaged files still read" );

}

void tests::trees_tests ( suite& into ) {

	into.add ( "trees_keep_their_recipe", trees_keep_their_recipe );
	into.add ( "trees_say_what_is_wrong", trees_say_what_is_wrong );
	into.add ( "trees_grow_by_rule", trees_grow_by_rule );
	into.add ( "trees_shed_low_branches", trees_shed_low_branches );
	into.add ( "trees_come_in_variants", trees_come_in_variants );
	into.add ( "trees_have_levels_of_detail", trees_have_levels_of_detail );
	into.add ( "trees_put_leaves_on_branches", trees_put_leaves_on_branches );
	into.add ( "trees_paint_twigs_of_small_leaves", trees_paint_twigs_of_small_leaves );
	into.add ( "trees_bend_their_leaf_cards", trees_bend_their_leaf_cards );
	into.add ( "trees_hold_their_lower_levels_down", trees_hold_their_lower_levels_down );
	into.add ( "trees_carry_bend_weights", trees_carry_bend_weights );
	into.add ( "trees_face_outward", trees_face_outward );
	into.add ( "trees_open_as_models", trees_open_as_models );
	into.add ( "trees_keep_their_cover_from_afar", trees_keep_their_cover_from_afar );
	into.add ( "trees_fade_cards_seen_from_their_edge", trees_fade_cards_seen_from_their_edge );
	into.add ( "trees_survive_damage", trees_survive_damage );

}