#include "models/trees/recipes/recipes.h"
#include "models/outfits/wearing/wearing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

constinit const models::tree_row models::tree_rows [ TREE_FIELDS ] = {

	{ "seed", tree_kind::WHOLE, __builtin_offsetof ( tree_recipe, seed ), 0, 0.0f, 1000000.0f, "Another number grows another tree by the same rules" },
	{ "vary", tree_kind::NUMBER, __builtin_offsetof ( tree_recipe, vary ), 0, 0.0f, 0.9f, "How far one variant's size, branches and angles may be from another's" },
	{ "age", tree_kind::NUMBER, __builtin_offsetof ( tree_recipe, age ), 0, 0.0f, 1.0f, "0 is a seedling, 1 is fully grown; every branch starts when the wood it stands on has grown that far" },
	{ "height", tree_kind::METERS, __builtin_offsetof ( tree_recipe, height ), 0, 0.05f, 150.0f, "How many meters of trunk the grown tree has" },
	{ "width", tree_kind::METERS, __builtin_offsetof ( tree_recipe, width ), 0, 0.002f, 20.0f, "How many meters thick the grown trunk is" },
	{ "flare", tree_kind::NUMBER, __builtin_offsetof ( tree_recipe, flare ), 0, 0.0f, 4.0f, "How much wider the trunk is where it meets the ground" },
	{ "depth", tree_kind::METERS, __builtin_offsetof ( tree_recipe, depth ), 0, 0.0f, 10.0f, "How many meters the trunk goes on below the ground, for slopes" },
	{ "crown", tree_kind::CHOICE, __builtin_offsetof ( tree_recipe, crown ), 0, 0.0f, 0.0f, "How long the branches are from the lowest to the highest", { "even", "cone", "ball", "dome", "flame", "column", "flat", "vase" } },
	{ "clear", tree_kind::NUMBER, __builtin_offsetof ( tree_recipe, clear ), 0, 0.0f, 0.95f, "The share of its lowest branches an old tree has shed" },
	{ "leaf_count", tree_kind::WHOLE, __builtin_offsetof ( tree_recipe, leaf_count ), 0, 0.0f, 400.0f, "Leaf cards on each of the last branches; 0 is a bare tree" },
	{ "leaf_inner", tree_kind::WHOLE, __builtin_offsetof ( tree_recipe, leaf_inner ), 0, 0.0f, 400.0f, "Leaf cards on the outer two thirds of each branch itself, beside those on its twigs" },
	{ "leaf_ring", tree_kind::WHOLE, __builtin_offsetof ( tree_recipe, leaf_ring ), 0, 1.0f, 32.0f, "How many stand at the same place, all around" },
	{ "leaf_start", tree_kind::NUMBER, __builtin_offsetof ( tree_recipe, leaf_start ), 0, 0.0f, 1.0f, "Where on the branch they begin; 1 is its tip" },
	{ "leaf_size", tree_kind::METERS, __builtin_offsetof ( tree_recipe, leaf_size ), 0, 0.005f, 20.0f, "How many meters long a leaf card is" },
	{ "leaf_width", tree_kind::NUMBER, __builtin_offsetof ( tree_recipe, leaf_width ), 0, 0.02f, 4.0f, "How wide it is for its length" },
	{ "leaf_vary", tree_kind::NUMBER, __builtin_offsetof ( tree_recipe, leaf_vary ), 0, 0.0f, 0.9f, "How much their size differs" },
	{ "leaf_bend", tree_kind::NUMBER, __builtin_offsetof ( tree_recipe, leaf_bend ), 0, 0.0f, 1.0f, "How much a leaf card is folded along its middle, its tip hanging; 0 is flat, and any more takes 8 triangles instead of 2" },
	{ "leaf_angle", tree_kind::NUMBER, __builtin_offsetof ( tree_recipe, leaf_angle ), 0, 0.0f, 180.0f, "Degrees between a leaf card and its branch" },
	{ "leaf_turn", tree_kind::NUMBER, __builtin_offsetof ( tree_recipe, leaf_turn ), 0, -360.0f, 360.0f, "Degrees around the branch from one to the next; 137.5 spreads them evenly and 180 puts them left and right" },
	{ "leaf_flat", tree_kind::NUMBER, __builtin_offsetof ( tree_recipe, leaf_flat ), 0, 0.0f, 1.0f, "1 spreads them to the sides only, as on a fern or a palm" },
	{ "leaf_droop", tree_kind::NUMBER, __builtin_offsetof ( tree_recipe, leaf_droop ), 0, -1.0f, 1.0f, "How much they hang down; below 0 they reach up" },
	{ "leaf_soft", tree_kind::NUMBER, __builtin_offsetof ( tree_recipe, leaf_soft ), 0, 0.0f, 1.0f, "1 lights the leaves as one round crown, 0 each card on its own" },
	{ "leaf_fall", tree_kind::NUMBER, __builtin_offsetof ( tree_recipe, leaf_fall ), 0, 0.0f, 1.0f, "The share of the leaves that has fallen" },
	{ "leaf_shape", tree_kind::CHOICE, __builtin_offsetof ( tree_recipe, leaf_shape ), 0, 0.0f, 0.0f, "The shape of the painted leaves", { "oval", "round", "lobed", "pointed", "needle", "blade" } },
	{ "leaf_sprig", tree_kind::WHOLE, __builtin_offsetof ( tree_recipe, leaf_sprig ), 0, 1.0f, 96.0f, "How many leaves are painted on one card" },
	{ "leaf_length", tree_kind::NUMBER, __builtin_offsetof ( tree_recipe, leaf_length ), 0, 0.05f, 0.42f, "How long a painted leaf is for the length of its card; below 0.3 the leaves stand on side shoots" },
	{ "leaf_color", tree_kind::COLOR, __builtin_offsetof ( tree_recipe, leaf_color ), 0, 0.0f, 1.0f, "The color of the painted leaves; a leaf picture keeps its own" },
	{ "leaf_mix", tree_kind::COLOR, __builtin_offsetof ( tree_recipe, leaf_mix ), 0, 0.0f, 1.0f, "Each painted leaf is somewhere between the first color and this one" },
	{ "leaf_rough", tree_kind::NUMBER, __builtin_offsetof ( tree_recipe, leaf_rough ), 0, 0.0f, 1.0f, "0 for wet leaves, 1 for dry ones" },
	{ "leaf_picture", tree_kind::PICTURE, __builtin_offsetof ( tree_recipe, leaf_picture ), 0, 0.0f, 0.0f, "A picture of a sprig growing upward, instead of the painted leaves" },
	{ "bark", tree_kind::CHOICE, __builtin_offsetof ( tree_recipe, bark ), 0, 0.0f, 0.0f, "The pattern of the painted bark", { "ridged", "plated", "banded", "ringed", "smooth" } },
	{ "bark_color", tree_kind::COLOR, __builtin_offsetof ( tree_recipe, bark_color ), 0, 0.0f, 1.0f, "The color of the painted bark; a bark picture keeps its own" },
	{ "bark_size", tree_kind::METERS, __builtin_offsetof ( tree_recipe, bark_size ), 0, 0.02f, 50.0f, "How many meters one repeat of the bark covers" },
	{ "bark_deep", tree_kind::NUMBER, __builtin_offsetof ( tree_recipe, bark_deep ), 0, 0.0f, 1.0f, "How deep and dark its cracks are" },
	{ "bark_rough", tree_kind::NUMBER, __builtin_offsetof ( tree_recipe, bark_rough ), 0, 0.0f, 1.0f, "0 for polished wood, 1 for dry bark" },
	{ "bark_picture", tree_kind::PICTURE, __builtin_offsetof ( tree_recipe, bark_picture ), 0, 0.0f, 0.0f, "A picture that repeats, instead of the painted bark" },
	{ "bark_bumps", tree_kind::PICTURE, __builtin_offsetof ( tree_recipe, bark_bumps ), 0, 0.0f, 0.0f, "The bumps of the bark picture, a normal map with green pointing up" }

};

constinit const models::tree_row models::tree_limb_rows [ TREE_LIMB_FIELDS ] = {

	{ "count", tree_kind::WHOLE, __builtin_offsetof ( tree_limb, count ), TREE_EVERY, 0.0f, 400.0f, "How many grow on each one of the level below; more than one trunk is a clump" },
	{ "ring", tree_kind::WHOLE, __builtin_offsetof ( tree_limb, ring ), TREE_SIDE, 1.0f, 32.0f, "How many grow at the same height, all around, as on a pine" },
	{ "start", tree_kind::NUMBER, __builtin_offsetof ( tree_limb, start ), TREE_SIDE, 0.0f, 1.0f, "Where the first one grows; 0 is the foot and 1 the tip" },
	{ "end", tree_kind::NUMBER, __builtin_offsetof ( tree_limb, end ), TREE_SIDE, 0.0f, 1.0f, "Where the last one grows" },
	{ "length", tree_kind::NUMBER, __builtin_offsetof ( tree_limb, length ), TREE_SIDE, 0.01f, 2.0f, "How long the longest is for the length of what it grows on" },
	{ "length_vary", tree_kind::NUMBER, __builtin_offsetof ( tree_limb, length_vary ), TREE_EVERY, 0.0f, 0.9f, "How much their length differs" },
	{ "angle", tree_kind::NUMBER, __builtin_offsetof ( tree_limb, angle ), TREE_EVERY, 0.0f, 180.0f, "Degrees between it and what it grows on, at the foot; for trunks, how far they lean" },
	{ "angle_tip", tree_kind::NUMBER, __builtin_offsetof ( tree_limb, angle_tip ), TREE_SIDE, 0.0f, 180.0f, "The same degrees at the tip" },
	{ "angle_vary", tree_kind::NUMBER, __builtin_offsetof ( tree_limb, angle_vary ), TREE_EVERY, 0.0f, 90.0f, "How many degrees that differs" },
	{ "turn", tree_kind::NUMBER, __builtin_offsetof ( tree_limb, turn ), TREE_EVERY, -360.0f, 360.0f, "Degrees around from one to the next; 137.5 spreads them evenly" },
	{ "turn_vary", tree_kind::NUMBER, __builtin_offsetof ( tree_limb, turn_vary ), TREE_EVERY, 0.0f, 180.0f, "How many degrees that differs" },
	{ "flat", tree_kind::NUMBER, __builtin_offsetof ( tree_limb, flat ), TREE_TWIG, 0.0f, 1.0f, "1 spreads them to the sides only, as on a fir or a fern" },
	{ "bend", tree_kind::NUMBER, __builtin_offsetof ( tree_limb, bend ), TREE_EVERY, -360.0f, 360.0f, "Degrees it bends up along its length; below 0 it bends down" },
	{ "gnarl", tree_kind::NUMBER, __builtin_offsetof ( tree_limb, gnarl ), TREE_EVERY, 0.0f, 180.0f, "Degrees it wanders off along its length" },
	{ "rise", tree_kind::NUMBER, __builtin_offsetof ( tree_limb, rise ), TREE_EVERY, -8.0f, 8.0f, "How strongly it grows toward the light; below 0 it hangs" },
	{ "thick", tree_kind::NUMBER, __builtin_offsetof ( tree_limb, thick ), TREE_SIDE, 0.01f, 1.0f, "How thick it is for the wood it grows on" },
	{ "taper", tree_kind::NUMBER, __builtin_offsetof ( tree_limb, taper ), TREE_EVERY, 0.0f, 1.0f, "1 ends in a point, 0 is as thick at the tip as at the foot" },
	{ "sides", tree_kind::WHOLE, __builtin_offsetof ( tree_limb, sides ), TREE_EVERY, 3.0f, 64.0f, "Corners around it; more is rounder and slower to draw" },
	{ "steps", tree_kind::WHOLE, __builtin_offsetof ( tree_limb, steps ), TREE_EVERY, 1.0f, 64.0f, "Pieces along it; more bends more smoothly" }

};

constinit const models::tree_grower models::tree_growers [ TREE_KINDS ] = {

	{ "oak", "lathe tree 1\nheight 8\nwidth 0.75\nflare 0.7\ncrown ball\nclear 0.12\n"
		"trunk_count 1\ntrunk_angle 0\ntrunk_gnarl 28\ntrunk_taper 0.85\ntrunk_sides 14\ntrunk_steps 14\n"
		"branch_count 26\nbranch_start 0.22\nbranch_length 0.72\nbranch_angle 74\nbranch_angle_tip 28\nbranch_bend 14\nbranch_gnarl 60\nbranch_rise 0.35\nbranch_thick 0.55\nbranch_sides 8\nbranch_steps 9\n"
		"twig_count 16\ntwig_start 0.22\ntwig_length 0.38\ntwig_angle 58\ntwig_gnarl 45\ntwig_rise 0.3\ntwig_thick 0.5\ntwig_sides 4\ntwig_steps 4\n"
		"leaf_count 16\nleaf_size 0.55\nleaf_width 0.9\nleaf_bend 0.6\nleaf_shape lobed\nleaf_sprig 22\nleaf_length 0.24\nleaf_color 0.2 0.33 0.08\nleaf_mix 0.36 0.45 0.12\nbark ridged\nbark_color 0.33 0.27 0.21\nbark_deep 0.75\n" },
	{ "pine", "lathe tree 1\nheight 15\nwidth 0.42\nflare 0.4\ncrown cone\nclear 0.1\nvary 0.12\n"
		"trunk_count 1\ntrunk_angle 0\ntrunk_gnarl 4\ntrunk_taper 0.95\ntrunk_sides 12\ntrunk_steps 14\n"
		"branch_count 120\nbranch_ring 5\nbranch_start 0.08\nbranch_end 0.985\nbranch_length 0.3\nbranch_length_vary 0.18\nbranch_angle 98\nbranch_angle_tip 48\nbranch_turn 31\nbranch_bend 22\nbranch_gnarl 12\nbranch_thick 0.3\nbranch_sides 5\nbranch_steps 6\n"
		"twig_count 16\ntwig_start 0.12\ntwig_length 0.34\ntwig_angle 56\ntwig_angle_tip 38\ntwig_turn 180\ntwig_flat 0.9\ntwig_gnarl 10\ntwig_rise -0.25\ntwig_thick 0.45\ntwig_sides 3\ntwig_steps 2\n"
		"leaf_count 36\nleaf_inner 30\nleaf_ring 3\nleaf_start 0.02\nleaf_size 0.36\nleaf_width 0.9\nleaf_angle 38\nleaf_turn 47\nleaf_flat 0.15\nleaf_shape needle\nleaf_sprig 14\nleaf_color 0.13 0.29 0.14\nleaf_mix 0.26 0.42 0.18\nleaf_soft 0.6\nbark plated\nbark_color 0.36 0.24 0.17\nbark_size 0.34\n" },
	{ "birch", "lathe tree 1\nheight 11\nwidth 0.26\nflare 0.3\ncrown flame\nclear 0.14\nvary 0.2\n"
		"trunk_count 1\ntrunk_angle 0\ntrunk_gnarl 14\ntrunk_taper 0.93\ntrunk_sides 12\ntrunk_steps 14\n"
		"branch_count 34\nbranch_start 0.24\nbranch_end 0.97\nbranch_length 0.34\nbranch_angle 52\nbranch_angle_tip 24\nbranch_bend -18\nbranch_gnarl 26\nbranch_rise 0.3\nbranch_thick 0.42\nbranch_sides 6\nbranch_steps 7\n"
		"twig_count 12\ntwig_start 0.25\ntwig_length 0.42\ntwig_angle 48\ntwig_gnarl 25\ntwig_rise -1.6\ntwig_thick 0.42\ntwig_sides 3\ntwig_steps 4\n"
		"leaf_count 11\nleaf_size 0.34\nleaf_width 0.9\nleaf_bend 0.5\nleaf_droop 0.45\nleaf_shape pointed\nleaf_sprig 20\nleaf_length 0.24\nleaf_color 0.3 0.46 0.11\nleaf_mix 0.5 0.58 0.16\nbark banded\nbark_color 0.86 0.84 0.8\nbark_size 0.8\nbark_deep 0.5\nbark_rough 0.7\n" },
	{ "willow", "lathe tree 1\nheight 6.5\nwidth 0.8\nflare 0.6\ncrown dome\nclear 0.1\n"
		"trunk_count 1\ntrunk_angle 0\ntrunk_gnarl 34\ntrunk_taper 0.8\ntrunk_sides 14\ntrunk_steps 12\n"
		"branch_count 26\nbranch_start 0.32\nbranch_length 0.8\nbranch_angle 52\nbranch_angle_tip 22\nbranch_bend -62\nbranch_gnarl 34\nbranch_thick 0.45\nbranch_sides 7\nbranch_steps 9\n"
		"twig_count 20\ntwig_start 0.3\ntwig_length 0.75\ntwig_angle 60\ntwig_gnarl 14\ntwig_rise -5\ntwig_thick 0.28\ntwig_sides 3\ntwig_steps 7\n"
		"leaf_count 18\nleaf_start 0.05\nleaf_size 0.42\nleaf_width 0.6\nleaf_angle 26\nleaf_droop 0.7\nleaf_shape blade\nleaf_sprig 12\nleaf_color 0.34 0.46 0.14\nleaf_mix 0.5 0.58 0.24\nbark ridged\nbark_color 0.37 0.32 0.25\nbark_deep 0.8\n" },
	{ "palm", "lathe tree 1\nheight 9\nwidth 0.34\nflare 0.8\ncrown even\nvary 0.25\n"
		"trunk_count 1\ntrunk_angle 9\ntrunk_bend 14\ntrunk_gnarl 6\ntrunk_taper 0.3\ntrunk_sides 14\ntrunk_steps 18\n"
		"branch_count 26\nbranch_start 0.975\nbranch_length 0.36\nbranch_length_vary 0.1\nbranch_angle 104\nbranch_angle_tip 22\nbranch_bend -78\nbranch_gnarl 6\nbranch_thick 0.16\nbranch_sides 4\nbranch_steps 9\n"
		"twig_count 0\n"
		"leaf_count 80\nleaf_start 0.1\nleaf_size 0.75\nleaf_width 0.09\nleaf_vary 0.12\nleaf_angle 54\nleaf_turn 180\nleaf_flat 1\nleaf_droop 0.3\nleaf_soft 0.35\nleaf_shape blade\nleaf_sprig 1\nleaf_color 0.2 0.36 0.1\nleaf_mix 0.36 0.48 0.14\nleaf_rough 0.45\nbark ringed\nbark_color 0.48 0.4 0.31\nbark_size 0.9\n" },
	{ "poplar", "lathe tree 1\nheight 17\nwidth 0.45\nflare 0.4\ncrown column\n"
		"trunk_count 1\ntrunk_angle 0\ntrunk_gnarl 6\ntrunk_taper 0.95\ntrunk_sides 12\ntrunk_steps 14\n"
		"branch_count 80\nbranch_start 0.07\nbranch_end 0.985\nbranch_length 0.2\nbranch_angle 34\nbranch_angle_tip 18\nbranch_gnarl 16\nbranch_rise 1.6\nbranch_thick 0.35\nbranch_sides 5\nbranch_steps 6\n"
		"twig_count 8\ntwig_start 0.15\ntwig_length 0.4\ntwig_angle 38\ntwig_rise 0.8\ntwig_thick 0.45\ntwig_sides 3\ntwig_steps 3\n"
		"leaf_count 9\nleaf_size 0.42\nleaf_width 0.95\nleaf_bend 0.5\nleaf_shape pointed\nleaf_sprig 20\nleaf_length 0.25\nleaf_color 0.2 0.36 0.1\nleaf_mix 0.36 0.48 0.14\nbark ridged\nbark_color 0.42 0.38 0.31\n" },
	{ "bush", "lathe tree 1\nheight 1.3\nwidth 0.045\nflare 0\ndepth 0.1\ncrown ball\nvary 0.25\n"
		"trunk_count 9\ntrunk_length_vary 0.35\ntrunk_angle 34\ntrunk_angle_vary 18\ntrunk_gnarl 40\ntrunk_rise 0.4\ntrunk_sides 5\ntrunk_steps 6\n"
		"branch_count 9\nbranch_start 0.2\nbranch_length 0.46\nbranch_angle 52\nbranch_gnarl 40\nbranch_rise 0.3\nbranch_sides 3\nbranch_steps 4\n"
		"twig_count 0\n"
		"leaf_count 14\nleaf_size 0.24\nleaf_width 0.9\nleaf_bend 0.5\nleaf_shape oval\nleaf_sprig 18\nleaf_length 0.29\nleaf_color 0.16 0.3 0.09\nleaf_mix 0.32 0.45 0.14\nbark smooth\nbark_color 0.35 0.27 0.19\nbark_size 0.3\n" },
	{ "dead", "lathe tree 1\nheight 7\nwidth 0.6\nflare 0.8\ncrown flame\nclear 0.2\nvary 0.3\n"
		"trunk_count 1\ntrunk_angle 3\ntrunk_gnarl 55\ntrunk_taper 0.88\ntrunk_sides 12\ntrunk_steps 14\n"
		"branch_count 15\nbranch_start 0.25\nbranch_length 0.52\nbranch_length_vary 0.45\nbranch_angle 72\nbranch_angle_tip 32\nbranch_gnarl 110\nbranch_rise 0.5\nbranch_thick 0.45\nbranch_sides 7\nbranch_steps 10\n"
		"twig_count 9\ntwig_start 0.2\ntwig_length 0.42\ntwig_length_vary 0.4\ntwig_angle 55\ntwig_gnarl 90\ntwig_rise 0.3\ntwig_thick 0.45\ntwig_sides 4\ntwig_steps 6\n"
		"leaf_count 0\nbark ridged\nbark_color 0.46 0.43 0.39\nbark_deep 0.9\n" }

};

const char* models::trees_limb_name ( int32_t limb ) {

	const char* names [ TREE_LIMBS ] = { "trunk", "branch", "twig" };

	return limb >= 0 && limb < TREE_LIMBS ? names [ limb ] : "";

}

models::tree_field models::trees_field ( int32_t at ) {

	tree_field out;

	if ( at < 0 || at >= TREE_FIELDS_ALL )
		return out;

	if ( at < TREE_FIELDS ) {

		out.row = &tree_rows [ at ];
		out.offset = out.row->offset;

		return out;

	}

	out.limb = ( at - TREE_FIELDS ) / TREE_LIMB_FIELDS;
	out.row = &tree_limb_rows [ ( at - TREE_FIELDS ) % TREE_LIMB_FIELDS ];
	out.offset = static_cast < int32_t > ( __builtin_offsetof ( tree_recipe, limbs ) ) + out.limb * static_cast < int32_t > ( sizeof ( tree_limb ) ) + out.row->offset;

	if ( !( out.row->limbs & 1 << out.limb ) )
		out.row = nullptr;

	return out;

}

stock::text models::trees_field_name ( int32_t at ) {

	tree_field field = trees_field ( at );

	if ( !field.row )
		return stock::text ( );

	return field.limb < 0 ? stock::text ( field.row->name ) : stock::writer ( ).add ( trees_limb_name ( field.limb ) ).letter ( '_' ).add ( field.row->name ).take ( );

}

int32_t models::trees_field_find ( const stock::text& name ) {

	for ( int32_t i = 0; i < TREE_FIELDS; i++ )
		if ( name == tree_rows [ i ].name )
			return i;

	for ( int32_t limb = 0; limb < TREE_LIMBS; limb++ ) {

		stock::text head = stock::writer ( ).add ( trees_limb_name ( limb ) ).letter ( '_' ).take ( );

		if ( !name.starts ( head.get ( ) ) )
			continue;

		stock::text rest = name.part ( head.size ( ), name.size ( ) - head.size ( ) );

		for ( int32_t i = 0; i < TREE_LIMB_FIELDS; i++ )
			if ( ( tree_limb_rows [ i ].limbs & 1 << limb ) && rest == tree_limb_rows [ i ].name )
				return TREE_FIELDS + limb * TREE_LIMB_FIELDS + i;

	}

	return -1;

}

int32_t models::trees_choices ( const tree_row& row ) {

	int32_t count = 0;

	while ( count < TREE_CHOICES && row.choices [ count ] )
		count++;

	return count;

}

int32_t models::trees_numbers ( const tree_row& row ) {

	return row.kind == tree_kind::COLOR ? 3 : 1;

}

bool models::trees_field_read ( const stock::lines_document& read, int32_t line, int32_t at, tree_recipe& out ) {

	tree_field field = trees_field ( at );
	const tree_row& row = *field.row;
	uint8_t* into = reinterpret_cast < uint8_t* > ( &out ) + field.offset;

	if ( stock::lines_tokens ( read, line ) != trees_numbers ( row ) + 1 )
		return false;

	if ( row.kind == tree_kind::CHOICE ) {

		for ( int32_t i = 0; i < trees_choices ( row ); i++ ) {

			if ( !stock::lines_word_is ( read, line, 1, row.choices [ i ] ) )
				continue;

			stock::bytes_copy ( into, &i, 4 );

			return true;

		}

		return false;

	}

	if ( row.kind == tree_kind::PICTURE ) {

		const stock::lines_token* named = stock::lines_token_at ( read, line, 1 );

		if ( named->kind != stock::lines_kind::TEXT )
			return false;

		*reinterpret_cast < stock::text* > ( into ) = stock::text ( stock::lines_letters ( read, named ), named->text_size );

		return true;

	}

	for ( int32_t i = 0; i < trees_numbers ( row ); i++ ) {

		const stock::lines_token* one = stock::lines_token_at ( read, line, i + 1 );

		if ( one->kind != stock::lines_kind::NUMBER || stock::is_nan ( one->number ) )
			return false;

		float value = stock::clamp ( static_cast < float > ( one->number ), row.least, row.most );
		int32_t whole = static_cast < int32_t > ( stock::round ( value ) );

		stock::bytes_copy ( into + i * 4, row.kind == tree_kind::WHOLE ? static_cast < const void* > ( &whole ) : &value, 4 );

	}

	return true;

}

void models::trees_field_write ( const tree_recipe& from, int32_t at, stock::lines_writer& out ) {

	tree_field field = trees_field ( at );
	const tree_row& row = *field.row;
	const uint8_t* value = reinterpret_cast < const uint8_t* > ( &from ) + field.offset;

	stock::lines_word ( out, trees_field_name ( at ).get ( ) );

	if ( row.kind == tree_kind::CHOICE )
		stock::lines_word ( out, row.choices [ *reinterpret_cast < const int32_t* > ( value ) ] );
	else if ( row.kind == tree_kind::PICTURE )
		stock::lines_text ( out, reinterpret_cast < const stock::text* > ( value )->get ( ), reinterpret_cast < const stock::text* > ( value )->size ( ) );
	else if ( row.kind == tree_kind::WHOLE )
		stock::lines_integer ( out, *reinterpret_cast < const int32_t* > ( value ) );
	else
		for ( int32_t i = 0; i < trees_numbers ( row ); i++ )
			stock::lines_number ( out, reinterpret_cast < const float* > ( value ) [ i ] );

	stock::lines_end ( out );

}

stock::text models::trees_field_value ( const tree_recipe& from, int32_t at ) {

	tree_field field = trees_field ( at );
	const uint8_t* value = reinterpret_cast < const uint8_t* > ( &from ) + field.offset;
	stock::writer out;

	if ( field.row->kind == tree_kind::CHOICE )
		return stock::text ( field.row->choices [ *reinterpret_cast < const int32_t* > ( value ) ] );

	if ( field.row->kind == tree_kind::PICTURE )
		return *reinterpret_cast < const stock::text* > ( value );

	if ( field.row->kind == tree_kind::WHOLE )
		return out.number ( *reinterpret_cast < const int32_t* > ( value ) ).take ( );

	for ( int32_t i = 0; i < trees_numbers ( *field.row ); i++ )
		out.add ( i > 0 ? " " : "" ).real ( reinterpret_cast < const float* > ( value ) [ i ] );

	return out.take ( );

}

stock::text models::trees_field_takes ( int32_t at ) {

	const tree_row& row = *trees_field ( at ).row;
	stock::writer out;

	if ( row.kind == tree_kind::CHOICE ) {

		out.add ( "one of " );

		for ( int32_t i = 0; i < trees_choices ( row ); i++ )
			out.add ( i > 0 ? ", " : "" ).add ( row.choices [ i ] );

		return out.take ( );

	}

	if ( row.kind == tree_kind::PICTURE )
		return stock::text ( "a picture in the tree's folder" );

	if ( row.kind == tree_kind::WHOLE )
		return out.add ( "a whole number from " ).number ( static_cast < int64_t > ( row.least ) ).add ( " to " ).number ( static_cast < int64_t > ( row.most ) ).take ( );

	return out.add ( row.kind == tree_kind::COLOR ? "three numbers from " : "a number from " ).real ( row.least ).add ( " to " ).real ( row.most ).take ( );

}

bool models::trees_field_put ( tree_recipe& into, const stock::text& name, const stock::text& value, stock::text& why ) {

	int32_t at = trees_field_find ( name );

	if ( at < 0 ) {

		why = stock::writer ( ).add ( name ).add ( " is not part of a tree" ).take ( );

		return false;

	}

	stock::lines_writer line;
	stock::lines_document read;

	stock::lines_word ( line, trees_field_name ( at ).get ( ) );

	if ( trees_field ( at ).row->kind == tree_kind::PICTURE )
		stock::lines_text ( line, value.get ( ), value.size ( ) );
	else
		line.out.letter ( ' ' ).add ( value );

	stock::lines_end ( line );

	if ( value.find ( "\n" ) < 0 && stock::lines_read ( line.out.get ( ), line.out.size ( ), read ) && stock::lines_count ( read ) == 1 && trees_field_read ( read, 0, at, into ) )
		return true;

	why = stock::writer ( ).add ( name ).add ( " takes " ).add ( trees_field_takes ( at ) ).take ( );

	return false;

}

void models::trees_field_copy ( const tree_recipe& from, int32_t at, tree_recipe& into ) {

	tree_field field = trees_field ( at );
	const uint8_t* source = reinterpret_cast < const uint8_t* > ( &from ) + field.offset;
	uint8_t* target = reinterpret_cast < uint8_t* > ( &into ) + field.offset;

	if ( field.row->kind == tree_kind::PICTURE )
		*reinterpret_cast < stock::text* > ( target ) = *reinterpret_cast < const stock::text* > ( source );
	else
		stock::bytes_copy ( target, source, trees_numbers ( *field.row ) * 4 );

}

bool models::trees_field_same ( const tree_recipe& a, const tree_recipe& b, int32_t at ) {

	tree_field field = trees_field ( at );
	const uint8_t* first = reinterpret_cast < const uint8_t* > ( &a ) + field.offset;
	const uint8_t* second = reinterpret_cast < const uint8_t* > ( &b ) + field.offset;

	if ( field.row->kind == tree_kind::PICTURE )
		return *reinterpret_cast < const stock::text* > ( first ) == *reinterpret_cast < const stock::text* > ( second );

	return stock::bytes_equal ( first, second, trees_numbers ( *field.row ) * 4 );

}

bool models::trees_parse ( const char* letters, int32_t size, tree_recipe& out, stock::text& why ) {

	stock::lines_document read;

	out = tree_recipe ( );

	if ( size > TREE_BYTES_MOST ) {

		why = stock::writer ( ).add ( "a tree file is at most " ).bytes ( TREE_BYTES_MOST ).take ( );

		return false;

	}

	if ( !stock::lines_read ( letters, size, read ) ) {

		why = stock::writer ( ).add ( "line " ).number ( read.line ).add ( ": " ).add ( read.problem ).take ( );

		return false;

	}

	if ( !stock::lines_heads ( read, "tree" ) || stock::lines_version ( read ) != 1 ) {

		why = stock::text ( "it does not start with lathe tree 1" );

		return false;

	}

	for ( int32_t line = 1; line < stock::lines_count ( read ); line++ ) {

		const stock::lines_token* first = stock::lines_token_at ( read, line, 0 );
		stock::text word ( stock::lines_letters ( read, first ), first->text_size );
		int32_t field = trees_field_find ( word );

		if ( field >= 0 && trees_field_read ( read, line, field, out ) )
			continue;

		stock::writer said;

		said.add ( "line " ).number ( read.lines [ line ].number ).add ( ": " ).add ( word );

		if ( field < 0 )
			said.add ( " is not part of a tree" );
		else
			said.add ( " takes " ).add ( trees_field_takes ( field ) );

		why = said.take ( );

		return false;

	}

	return true;

}

stock::text models::trees_text ( const tree_recipe& from ) {

	const tree_recipe plain;
	stock::lines_writer out;

	out.out.add ( "lathe tree 1\n" );

	for ( int32_t i = 0; i < TREE_FIELDS_ALL; i++ )
		if ( trees_field ( i ).row && !trees_field_same ( from, plain, i ) )
			trees_field_write ( from, i, out );

	return out.out.take ( );

}

bool models::trees_grower ( const stock::text& name, tree_recipe& out ) {

	stock::text why;

	for ( const tree_grower& one : tree_growers )
		if ( name == one.name )
			return trees_parse ( one.recipe, stock::text ( one.recipe ).size ( ), out, why );

	return false;

}

bool models::trees_is ( const stock::text& path ) {

	return stock::equal_folded ( stock::path_extension ( outfits_bare ( path ) ).get ( ), &TREE_ENDING [ 1 ] );

}

bool models::trees_ask ( const stock::text& words, tree_recipe& into, tree_asked& asked, stock::text& why ) {

	int32_t from = 0;

	asked = tree_asked ( );

	while ( from < words.size ( ) ) {

		stock::text rest = words.part ( from, words.size ( ) - from );
		int32_t end = rest.find ( "&" );
		stock::text word = end < 0 ? rest : rest.part ( 0, end );
		int32_t mark = word.find ( "=" );
		stock::text name = mark < 0 ? word : word.part ( 0, mark );
		stock::text value = mark < 0 ? stock::text ( ) : word.part ( mark + 1, word.size ( ) - mark - 1 );

		from += word.size ( ) + 1;

		if ( name == TREE_VARIANT || name == TREE_LEVEL ) {

			bool variant = name == TREE_VARIANT;

			if ( trees_whole ( value, 0, variant ? TREE_VARIANTS_MOST : TREE_LEVELS - 1, variant ? asked.variant : asked.level ) )
				continue;

			why = stock::writer ( ).add ( name ).add ( " takes a whole number from 0 to " ).number ( variant ? TREE_VARIANTS_MOST : TREE_LEVELS - 1 ).take ( );

			return false;

		}

		stock::writer spaced;

		for ( int32_t i = 0; i < value.size ( ); i++ )
			spaced.letter ( value.get ( ) [ i ] == ',' ? ' ' : value.get ( ) [ i ] );

		int32_t field = trees_field_find ( name );

		if ( field >= 0 && trees_field ( field ).row->kind == tree_kind::PICTURE ) {

			why = stock::writer ( ).add ( name ).add ( " is set in the tree's file, not after the ?" ).take ( );

			return false;

		}

		if ( !trees_field_put ( into, name, spaced.take ( ), why ) )
			return false;

	}

	return true;

}

bool models::trees_whole ( const stock::text& value, int32_t least, int32_t most, int32_t& out ) {

	int64_t total = 0;

	if ( value.empty ( ) || value.size ( ) > 9 )
		return false;

	for ( int32_t i = 0; i < value.size ( ); i++ ) {

		char one = value.get ( ) [ i ];

		if ( one < '0' || one > '9' )
			return false;

		total = total * 10 + ( one - '0' );

	}

	if ( total < least || total > most )
		return false;

	out = static_cast < int32_t > ( total );

	return true;

}

stock::text models::trees_path ( const stock::text& bare, const tree_recipe& own, const tree_recipe& wanted, const tree_asked& asked ) {

	stock::writer out;
	bool first = true;

	out.add ( bare );

	if ( asked.variant > 0 ) {

		out.add ( "?" TREE_VARIANT "=" ).number ( asked.variant );
		first = false;

	}

	if ( asked.level > 0 ) {

		out.letter ( first ? '?' : '&' ).add ( TREE_LEVEL "=" ).number ( asked.level );
		first = false;

	}

	for ( int32_t i = 0; i < TREE_FIELDS_ALL; i++ ) {

		tree_field field = trees_field ( i );

		if ( !field.row || field.row->kind == tree_kind::PICTURE || trees_field_same ( own, wanted, i ) )
			continue;

		stock::text value = trees_field_value ( wanted, i );

		out.letter ( first ? '?' : '&' ).add ( trees_field_name ( i ) ).letter ( '=' );
		first = false;

		for ( int32_t k = 0; k < value.size ( ); k++ )
			out.letter ( value.get ( ) [ k ] == ' ' ? ',' : value.get ( ) [ k ] );

	}

	return out.take ( );

}

void models::trees_vary ( tree_recipe& into, int32_t variant ) {

	if ( variant <= 0 )
		return;

	stock::random_state drawn = stock::random_seeded ( static_cast < uint64_t > ( into.seed ), static_cast < uint64_t > ( variant ) );
	float size = 1.0f + into.vary * stock::random_between ( drawn, -1.0f, 1.0f );

	into.seed = static_cast < int32_t > ( stock::random_below ( drawn, 1000001u ) );
	into.height *= size;
	into.width *= size * ( 1.0f + into.vary * 0.5f * stock::random_between ( drawn, -1.0f, 1.0f ) );

	for ( tree_limb& limb : into.limbs ) {

		float more = 1.0f + into.vary * stock::random_between ( drawn, -1.0f, 1.0f );

		if ( limb.count > 1 )
			limb.count = stock::max ( static_cast < int32_t > ( stock::round ( static_cast < float > ( limb.count ) * more ) ), 1 );

		limb.length *= 1.0f + into.vary * 0.5f * stock::random_between ( drawn, -1.0f, 1.0f );
		limb.angle += into.vary * 20.0f * stock::random_between ( drawn, -1.0f, 1.0f );
		limb.angle_tip += into.vary * 20.0f * stock::random_between ( drawn, -1.0f, 1.0f );
		limb.gnarl *= 1.0f + into.vary * stock::random_between ( drawn, -1.0f, 1.0f );

	}

}