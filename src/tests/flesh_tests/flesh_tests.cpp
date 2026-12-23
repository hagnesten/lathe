#include "tests/flesh_tests/flesh_tests.h"
#include "tests/borrowing_tests/borrowing_tests.h"
#include "tests/figure_tools/figure_tools.h"
#include "tests/machining_tests/machining_tests.h"
#include "tests/shell_tests/shell_tests.h"
#include "tests/stances_tests/stances_tests.h"
#include "animation/flesh/learning/learning.h"
#include "animation/flesh/shapes/shapes.h"
#include "graphics/meshes/meshes.h"
#include "graphics/skinning/skinning.h"
#include "models/loading/loading.h"
#include "fonts/builtin/pixel/pixel.h"
#include "workshop/journal/journal.h"
#include "os/files/files/files.h"
#include "stock/strings/paths/paths.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void tests::flesh_limb ( models::model& out ) {

	models::model_node upper;
	models::model_node lower;
	models::model_skin skin;

	out = models::model ( );
	upper.name = stock::text ( "Upper" );
	lower.name = stock::text ( "Lower" );
	lower.parent = 0;
	lower.rest.position = { 0.0f, FLESH_HALF, 0.0f };
	lower.rest_world = stock::translation ( lower.rest.position );
	lower.rest_inverse = stock::translation ( -lower.rest.position );
	out.nodes.push ( upper );
	out.nodes.push ( lower );
	skin.joints.push ( 0 );
	skin.joints.push ( 1 );
	skin.inverse_binds.push ( out.nodes [ 0 ].rest_inverse );
	skin.inverse_binds.push ( out.nodes [ 1 ].rest_inverse );
	out.skins.push ( skin );

	for ( int32_t r = 0; r < FLESH_RINGS; r++ ) {

		float up = 2.0f * FLESH_HALF * static_cast < float > ( r ) / static_cast < float > ( FLESH_RINGS - 1 );
		float share = stock::clamp ( ( up - FLESH_HALF + FLESH_SOFT ) / ( 2.0f * FLESH_SOFT ), 0.0f, 1.0f );

		for ( int32_t s = 0; s < FLESH_SIDES; s++ ) {

			float angle = stock::tau_float * static_cast < float > ( s ) / static_cast < float > ( FLESH_SIDES );
			models::model_vertex vertex;
			models::model_bind bind;

			vertex.normal [ 0 ] = stock::cos ( angle );
			vertex.normal [ 1 ] = 0.0f;
			vertex.normal [ 2 ] = stock::sin ( angle );
			vertex.position [ 0 ] = vertex.normal [ 0 ] * FLESH_THICK;
			vertex.position [ 1 ] = up;
			vertex.position [ 2 ] = vertex.normal [ 2 ] * FLESH_THICK;
			bind.skin = 0;
			bind.joints [ 1 ] = 1;
			bind.weights [ 0 ] = 1.0f - share;
			bind.weights [ 1 ] = share;
			stock::bytes_copy ( bind.position, vertex.position, sizeof ( bind.position ) );
			stock::bytes_copy ( bind.normal, vertex.normal, sizeof ( bind.normal ) );
			out.vertices.push ( vertex );
			out.binds.push ( bind );

			if ( r + 1 == FLESH_RINGS )
				continue;

			uint32_t here = static_cast < uint32_t > ( r * FLESH_SIDES + s );
			uint32_t next = static_cast < uint32_t > ( r * FLESH_SIDES + ( s + 1 ) % FLESH_SIDES );
			uint32_t corners [ 6 ] = { here, here + FLESH_SIDES, next, next, here + FLESH_SIDES, next + FLESH_SIDES };

			out.indices.add ( corners, 6 );

		}

	}

	models::model_bounds ( out );

}

float tests::flesh_stretched ( const animation::settling_region& of, const stock::list < stock::vector3 >& at ) {

	float total = 0.0f;
	int32_t count = 0;

	for ( const animation::settling_edge& edge : of.edges ) {

		if ( edge.hold != SETTLING_STRETCH )
			continue;

		total += stock::abs ( stock::length ( at [ edge.b ] - at [ edge.a ] ) / edge.length - 1.0f );
		count++;

	}

	return total / static_cast < float > ( stock::max ( count, 1 ) );

}

float tests::flesh_through ( const animation::settling_region& of, stock::vector3 across, const stock::list < stock::vector3 >& at ) {

	float most = 0.0f;

	for ( int32_t i = 0; i < of.moving; i++ ) {

		float now = stock::dot ( at [ i ] - of.pivot, across );

		if ( of.shares [ i ] != 0.5f )
			most = stock::max ( most, of.shares [ i ] > 0.5f ? -now : now );

	}

	return most;

}

void tests::flesh_drawn ( const models::model& from, const models::flesh& with, stock::quaternion turn, bool corrected, stock::list < stock::vector3 >& out ) {

	stock::list < stock::transform > locals;
	stock::list < stock::matrix4 > deltas;
	stock::list < stock::matrix4 > joints;
	stock::list < models::model_morph > morphs;
	stock::list < int32_t > nodes;
	stock::list < float > weights;
	stock::list < float > points;

	for ( const models::model_node& node : from.nodes )
		locals.push ( node.rest );

	locals [ 1 ].rotation = turn;
	models::model_deltas ( from.nodes, locals, deltas );
	models::model_skin_matrices ( from.skins [ 0 ], from.nodes, deltas, joints );
	points.fill ( from.binds.count ( ) * SKINNING_POINT_FLOATS, 0.0f );

	for ( int32_t v = 0; v < from.binds.count ( ); v++ )
		stock::bytes_copy ( points.data ( ) + v * SKINNING_POINT_FLOATS, from.binds [ v ].position, 12 );

	models::flesh_joints ( with, from.nodes, nodes );
	models::flesh_weights ( with, nodes, from.nodes, locals, weights );
	models::flesh_morphs ( with, 0, morphs );

	for ( int32_t m = 0; m < morphs.count ( ) && corrected; m++ )
		graphics::skinning_morph ( morphs [ m ], weights [ m ], true, points.data ( ) );

	out.clear ( );

	for ( int32_t v = 0; v < from.binds.count ( ); v++ ) {

		models::model_bind bind = from.binds [ v ];
		models::model_vertex placed;

		stock::bytes_copy ( bind.position, points.data ( ) + v * SKINNING_POINT_FLOATS, 12 );
		models::model_skin_vertex ( bind, joints, placed );
		out.push ( stock::vector3 { placed.position [ 0 ], placed.position [ 1 ], placed.position [ 2 ] } );

	}

}

void tests::flesh_settles_to_its_length_and_volume ( check& report ) {

	models::model limb;
	animation::settling_skin skin;
	animation::settling_region region;
	stock::list < stock::vector3 > skinned;
	stock::list < stock::vector3 > settled;

	flesh_limb ( limb );
	animation::settling_open ( limb, skin );

	if ( !report.expect ( animation::settling_region_open ( limb, skin, 1, region ), "the limb has skin that its lower joint bends" ) )
		return;

	animation::settling_run ( region, stock::matrix3 ( ), SETTLING_ROUNDS, settled );

	float moved = 0.0f;

	for ( int32_t i = 0; i < region.rest.count ( ); i++ )
		moved = stock::max ( moved, stock::length ( settled [ i ] - region.rest [ i ] ) );

	report.expect ( moved < 0.0001f, "a limb at rest stays as it was modelled" );

	stock::matrix3 bends [ 2 ] = { animation::settling_turn ( region, stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, 1.6f ) ), animation::settling_turn ( region, stock::axis_angle ( { 0.0f, 1.0f, 0.0f }, 2.2f ) ) };

	for ( int32_t i = 0; i < 2; i++ ) {

		const stock::matrix3& bend = bends [ i ];

		animation::settling_bend ( region, bend, skinned );
		animation::settling_run ( region, bend, SETTLING_ROUNDS, settled );

		float before = stock::abs ( animation::settling_volume ( region, skinned ) / region.volume - 1.0f );
		float after = stock::abs ( animation::settling_volume ( region, settled ) / region.volume - 1.0f );

		report.expect ( before > 0.05f && after < before * 0.35f, "bent or twisted, it keeps most of the volume plain skinning loses" );
		float pulled = flesh_stretched ( region, skinned );
		float eased = flesh_stretched ( region, settled );

		report.expect ( i == 1 || eased < pulled * 0.9f, stock::writer ( ).add ( "bent, its skin is stretched by " ).fixed ( eased, 4 ).add ( " of its length instead of " ).fixed ( pulled, 4 ).get ( ) );

	}

}

void tests::flesh_stays_out_of_itself_at_a_crease ( check& report ) {

	models::model limb;
	animation::settling_skin skin;
	animation::settling_region region;
	stock::list < stock::vector3 > skinned;
	stock::list < stock::vector3 > settled;

	flesh_limb ( limb );
	animation::settling_open ( limb, skin );

	if ( !report.expect ( animation::settling_region_open ( limb, skin, 1, region ), "the limb has skin that its lower joint bends" ) )
		return;

	stock::matrix3 bend = animation::settling_turn ( region, stock::axis_angle ( { 1.0f, 0.0f, 0.0f }, 2.3f ) );
	stock::vector3 across = stock::normalize ( region.along + bend * region.along );

	animation::settling_bend ( region, bend, skinned );
	animation::settling_run ( region, bend, SETTLING_ROUNDS, settled );

	float before = flesh_through ( region, across, skinned );

	report.expect ( before > 0.02f && flesh_through ( region, across, settled ) < before * 0.3f, "folded tight, the two halves press together rather than pass through" );

}

void tests::flesh_shapes_are_the_ones_that_matter ( check& report ) {

	stock::list < double > square;
	stock::list < double > vectors;
	const double given [ 9 ] = { 2.0, 1.0, 0.0, 1.0, 2.0, 0.0, 0.0, 0.0, 5.0 };

	square.add ( given, 9 );
	animation::shapes_spread ( square, 3, vectors );

	double low = stock::min ( square [ 0 ], square [ 4 ] );
	double high = stock::max ( square [ 0 ], square [ 4 ] );

	report.expect ( stock::abs ( low - 1.0 ) < 1e-9 && stock::abs ( high - 3.0 ) < 1e-9 && stock::abs ( square [ 8 ] - 5.0 ) < 1e-9, "the strengths of a small matrix come out as worked by hand" );

	stock::list < stock::list < float > > moves;
	animation::shapes_found found;

	for ( int32_t i = 0; i < 12; i++ ) {

		float first = static_cast < float > ( i % 5 ) - 2.0f;
		float second = static_cast < float > ( i % 3 ) - 1.0f;
		stock::list < float > one;

		for ( int32_t c = 0; c < 30; c++ )
			one.push ( first * static_cast < float > ( c % 7 ) + second * static_cast < float > ( c % 4 - 2 ) );

		moves.push ( one );

	}

	animation::shapes_find ( moves, moves, 6, found );
	report.expect ( found.moves.count ( ) == 2, "moves made of two shapes need two" );

	float furthest = 0.0f;

	for ( int32_t i = 0; i < moves.count ( ) && found.moves.count ( ) == 2; i++ ) {

		float amounts [ 2 ] = { };

		animation::shapes_fit ( found, moves [ i ], amounts );

		for ( int32_t c = 0; c < 30; c++ )
			furthest = stock::max ( furthest, stock::abs ( moves [ i ] [ c ] - found.moves [ 0 ] [ c ] * amounts [ 0 ] - found.moves [ 1 ] [ c ] * amounts [ 1 ] ) );

	}

	report.expect ( furthest < 0.001f, "and those two give every move back" );

}

void tests::flesh_net_learns_what_it_is_shown ( check& report ) {

	animation::learning_net net;
	stock::random_state random = stock::random_seeded ( 7 );
	stock::list < float > inputs;
	stock::list < float > wanted;
	stock::list < float > slopes;
	stock::list < float > spare;

	for ( int32_t s = 0; s < 64; s++ ) {

		float x = stock::random_between ( random, -1.0f, 1.0f );
		float y = stock::random_between ( random, -1.0f, 1.0f );
		float z = stock::random_between ( random, -1.0f, 1.0f );

		inputs.push ( x );
		inputs.push ( y );
		inputs.push ( z );
		wanted.push ( x * x - 0.5f * y );
		wanted.push ( stock::abs ( z ) * 0.7f );

	}

	animation::learning_start ( net, 8, 2, 3 );

	float before = animation::learning_slopes ( net, inputs, wanted, 64, slopes );
	float worst = 0.0f;

	for ( int32_t v = 0; v < net.values.count ( ); v++ ) {

		float kept = net.values [ v ];

		net.values [ v ] = kept + 0.004f;

		float above = animation::learning_slopes ( net, inputs, wanted, 64, spare );

		net.values [ v ] = kept - 0.004f;

		float below = animation::learning_slopes ( net, inputs, wanted, 64, spare );

		net.values [ v ] = kept;
		worst = stock::max ( worst, stock::abs ( ( above - below ) / 0.008f - slopes [ v ] ) );

	}

	report.expect ( worst < 0.003f, "the slopes it learns by are the ones measured by nudging each value" );

	float after = animation::learning_run ( net, inputs, wanted, 64, LEARNING_ROUNDS );

	report.expect ( after < before * 0.02f, "and it learns bends that no straight line fits" );

	float still [ FLESH_INPUTS ] = { };
	float answer [ 2 ] = { 1.0f, 1.0f };

	models::flesh_answer ( net.values.data ( ), net.hidden, 2, still, answer );
	report.expect ( answer [ 0 ] == 0.0f && answer [ 1 ] == 0.0f, "while a joint at rest always corrects nothing" );

}

void tests::flesh_drawn_from_the_net_is_close_to_settled ( check& report ) {

	models::model limb;
	models::flesh made;
	animation::settling_skin skin;
	animation::settling_region region;
	stock::text why;

	flesh_limb ( limb );

	if ( !report.expect ( animation::growing_make ( limb, animation::growing_choice ( ), nullptr, made, why ), why.get ( ) ) )
		return;

	report.expect ( made.regions.count ( ) == 1 && made.regions [ 0 ].joint == "Lower" && made.regions [ 0 ].left < 0.35f, stock::writer ( ).add ( "poses it was not shown keep " ).fixed ( made.regions.empty ( ) ? 1.0f : made.regions [ 0 ].left, 3 ).add ( " of the error" ).get ( ) );
	animation::settling_open ( limb, skin );
	animation::settling_region_open ( limb, skin, 1, region );

	const stock::vector3 axes [ 3 ] = { { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.6f, 0.0f, 0.8f } };

	for ( const stock::vector3& axis : axes ) {

		stock::quaternion turn = stock::axis_angle ( axis, 0.9f );
		stock::list < stock::vector3 > settled;
		stock::list < stock::vector3 > plain;
		stock::list < stock::vector3 > drawn;
		float before = 0.0f;
		float after = 0.0f;

		animation::settling_run ( region, animation::settling_turn ( region, turn ), SETTLING_ROUNDS, settled );
		flesh_drawn ( limb, made, turn, false, plain );
		flesh_drawn ( limb, made, turn, true, drawn );

		for ( int32_t i = 0; i < region.moving; i++ ) {

			int32_t vertex = skin.vertex_of [ region.spots [ i ] ];

			before += stock::length_squared ( plain [ vertex ] - settled [ i ] );
			after += stock::length_squared ( drawn [ vertex ] - settled [ i ] );

		}

		report.expect ( after < before * 0.25f, stock::writer ( ).add ( "drawn through the skin, the square of how far it lies from where the skin settles is " ).fixed ( after / before, 3 ).add ( " of what it was" ).get ( ) );

	}

}

void tests::flesh_is_the_same_on_any_number_of_threads ( check& report ) {

	models::model limb;
	models::flesh alone;
	models::flesh together;
	animation::growing_choice few = { .poses = GROWING_POSES_LEAST, .rounds = 60 };
	stock::pack_writer first;
	stock::pack_writer second;
	stock::text why;
	jobs::pool on;

	flesh_limb ( limb );
	on.start ( 4 );
	animation::growing_make ( limb, few, nullptr, alone, why );
	animation::growing_make ( limb, few, &on, together, why );
	on.stop ( );
	models::flesh_write ( alone, first );
	models::flesh_write ( together, second );
	report.expect ( first.bytes.count ( ) > 1000 && first.bytes.count ( ) == second.bytes.count ( ) && stock::bytes_equal ( first.bytes.data ( ), second.bytes.data ( ), first.bytes.count ( ) ), "the same bytes from one thread and from four" );

}

void tests::flesh_files_read_write_and_refuse ( check& report ) {

	models::model limb;
	models::flesh made;
	models::flesh back;
	animation::growing_choice few = { .poses = GROWING_POSES_LEAST, .rounds = 60 };
	stock::pack_writer written;
	stock::pack_writer again;
	stock::text why;

	flesh_limb ( limb );
	animation::growing_make ( limb, few, nullptr, made, why );
	models::flesh_write ( made, written );

	int32_t size = written.bytes.count ( );
	stock::pack_reader reader ( written.bytes.data ( ), size );

	report.expect ( models::flesh_read ( reader, limb.binds.count ( ), back, why ), why.get ( ) );
	models::flesh_write ( back, again );
	report.expect ( again.bytes.count ( ) == size && stock::bytes_equal ( again.bytes.data ( ), written.bytes.data ( ), size ), "a file read and written is the same file" );

	int32_t taken = 0;

	for ( int32_t cut = 0; cut < size; cut += 1 + size / 97 ) {

		models::flesh spare;
		stock::pack_reader part ( written.bytes.data ( ), cut );

		taken += models::flesh_read ( part, limb.binds.count ( ), spare, why ) ? 1 : 0;

	}

	report.expect ( taken == 0, "a file cut short anywhere is refused" );

	models::flesh spare;
	stock::pack_reader small ( written.bytes.data ( ), size );

	report.expect ( !models::flesh_read ( small, 40, spare, why ), "as is one that moves points the model does not have" );
	limb.binds [ 5 ].weights [ 0 ] = 0.5f;
	report.expect ( models::flesh_fits ( limb ) != made.fits, "and a model skinned another way no longer fits" );

}

bool tests::flesh_bench_open ( check& report, figures_bench& made ) {

	stock::list < uint8_t > file;

	if ( !figures_bench_open ( report, made ) )
		return false;

	figure_arm ( "{ }", file );
	os::file_replace ( stock::path_join ( made.root, "arm.glb" ), file.data ( ), file.count ( ) );

	return report.expect ( workshop::journal_set ( made.bench.doc, made.hero, "model_3d.path", "\"arm.glb\"" ) && flesh_arm ( ), "an entity is given an arm with skin its elbow bends" );

}

const animation::shelf_model* tests::flesh_arm ( ) {

	return animation::shelf_model_find ( "arm.glb" );

}

void tests::flesh_actions_make_remove_and_undo ( check& report ) {

	figures_bench made;

	if ( !flesh_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	stock::text path = stock::path_join ( made.root, "arm.flesh" );
	stock::list < uint8_t > first;
	stock::list < uint8_t > second;

	auto act = [ & ] ( const char* action, const char* rest ) { return figures_act ( made, borrowing_line ( made, action, rest ).get ( ) ); };

	report.expect ( !act ( "flesh_remove", "" ).fine, "a model without flesh has none to remove" );

	workshop::action_result grown = act ( "flesh_make", "poses=32 shapes=4" );

	report.expect ( grown.fine && flesh_arm ( )->flesh.regions.count ( ) == 2 && flesh_arm ( )->flesh_problem.empty ( ), grown.message.get ( ) );
	report.expect ( os::file_load ( path, first ) == os::file_error::NONE && first.count ( ) > 100, "it is kept in a file beside the model" );

	workshop::action_result told = act ( "flesh_read", "" );

	report.expect ( told.fine && told.value.find ( "\"farthest\"" ) >= 0, told.message.get ( ) );
	report.expect ( figures_act ( made, "edit_undo" ).fine && flesh_arm ( )->flesh.regions.empty ( ) && !os::file_exists ( path ), "one undo takes the file away" );
	report.expect ( figures_act ( made, "edit_redo" ).fine && flesh_arm ( )->flesh.regions.count ( ) == 2 && os::file_load ( path, second ) == os::file_error::NONE, "and one redo brings it back" );
	report.expect ( first.count ( ) == second.count ( ) && stock::bytes_equal ( first.data ( ), second.data ( ), first.count ( ) ), "to the last byte" );
	report.expect ( act ( "flesh_remove", "" ).fine && flesh_arm ( )->flesh.regions.empty ( ) && figures_act ( made, "edit_undo" ).fine && flesh_arm ( )->flesh.regions.count ( ) == 2, "removing it is undone too" );
	os::file_replace ( path, first.data ( ), first.count ( ) / 2 );
	animation::shelf_refresh ( "arm.flesh" );
	report.expect ( flesh_arm ( ) && !flesh_arm ( )->failed && flesh_arm ( )->flesh.regions.empty ( ) && !flesh_arm ( )->flesh_problem.empty ( ), "a damaged file leaves the model as it is and says so" );
	figures_bench_close ( made );

}

void tests::flesh_is_drawn_with_the_model ( check& report ) {

	figures_bench made;

	if ( !flesh_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	graphics::mesh_model_slot slot;
	graphics::mesh_drawer drawer;
	graphics::mesh_item item;
	stock::list < float > weights;
	stock::text why;

	figures_act ( made, borrowing_line ( made, "flesh_make", "poses=32 shapes=4" ).get ( ) );
	drawer.content_root = made.root;
	slot.path = stock::name ( "arm.glb" );

	if ( report.expect ( models::model_load ( stock::path_join ( made.root, "arm.glb" ), slot.data, why ), why.get ( ) ) ) {

		int32_t own = slot.data.morphs.count ( );

		slot.nodes = slot.data.nodes;
		graphics::meshes_file_flesh ( drawer, slot );

		int32_t shapes = slot.data.morphs.count ( ) - own;

		for ( const models::model_node& node : slot.nodes )
			item.pose.push ( node.rest );

		graphics::meshes_file_weights ( slot, item, weights );

		float still = 0.0f;

		for ( int32_t s = 0; s < shapes; s++ )
			still += stock::abs ( weights [ weights.count ( ) - shapes + s ] );

		report.expect ( shapes > 0 && still == 0.0f, "a model drawn at rest has its shapes and none of them shows" );

		if ( shapes > 0 && slot.flesh_joints [ 0 ] >= 0 ) {

			float bent = 0.0f;
			stock::transform& elbow = item.pose [ slot.flesh_joints [ 0 ] ];

			elbow.rotation = elbow.rotation * stock::axis_angle ( { 0.0f, 0.0f, 1.0f }, 1.0f );
			weights.clear ( );
			graphics::meshes_file_weights ( slot, item, weights );

			for ( int32_t s = 0; s < shapes; s++ )
				bent = stock::max ( bent, stock::abs ( weights [ weights.count ( ) - shapes + s ] ) );

			report.expect ( bent > 0.1f, "with the elbow bent they do" );

		}

	}

	figures_bench_close ( made );

}

void tests::flesh_press_after ( workshop::shell& shell, const char* before, const char* words ) {

	float x = 0.0f;
	float y = 0.0f;
	bool past = false;

	machining_pointer ( shell, 0.0f, 0.0f, false, false );

	for ( const gui::node& one : shell.ui.nodes ) {

		if ( one.kind != gui::node_kind::BUTTON )
			continue;

		if ( past && one.words == words ) {

			x = one.x + one.width * 0.5f;
			y = one.y + one.height * 0.5f;

			break;

		}

		past = past || one.words == before;

	}

	machining_pointer ( shell, x, y, false, false );
	machining_pointer ( shell, x, y, true, false );
	machining_pointer ( shell, x, y, false, false );
	machining_pointer ( shell, x, y, false, false );

}

void tests::flesh_view_makes_and_removes ( check& report ) {

	figures_bench made;
	workshop::shell shell;
	stock::list < uint8_t > bytes;
	fonts::face font;

	if ( !flesh_bench_open ( report, made ) ) {

		figures_bench_close ( made );

		return;

	}

	fonts::pixel_font_open ( bytes, font );
	figures_act ( made, borrowing_line ( made, "character_create", "" ).get ( ) );
	workshop::shell_start ( shell, &made.bench.doc, made.registry, made.at, &font, true );
	shell.selected = made.hero;
	workshop::shell_act ( shell, "body_edit" );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	machining_pointer ( shell, 0.0f, 0.0f, false, false );
	report.expect ( shell_node ( shell, gui::node_kind::TEXT, "Flesh" ) && shell_node ( shell, gui::node_kind::BUTTON, "Make flesh" ) && !shell_node ( shell, gui::node_kind::BUTTON, "Make again" ), "the Body view offers to make flesh" );
	stances_press ( shell, "Make flesh" );
	report.expect ( flesh_arm ( )->flesh.regions.count ( ) == 2 && shell_node ( shell, gui::node_kind::BUTTON, "Make again" ), "Make flesh makes it" );

	stock::writer cut;
	int32_t notes = shell_audit_notes ( shell, 1920.0f, 1080.0f, cut );

	report.expect ( notes == 0, notes == 0 ? "at 1920 by 1080 nothing it shows is cut off, even in the widest font" : cut.get ( ) );
	flesh_press_after ( shell, "Make again", "Remove" );
	report.expect ( flesh_arm ( )->flesh.regions.empty ( ), "and Remove takes it away" );
	figures_bench_close ( made );

}

void tests::flesh_tests ( suite& into ) {

	into.add ( "flesh_settles_to_its_length_and_volume", flesh_settles_to_its_length_and_volume );
	into.add ( "flesh_stays_out_of_itself_at_a_crease", flesh_stays_out_of_itself_at_a_crease );
	into.add ( "flesh_shapes_are_the_ones_that_matter", flesh_shapes_are_the_ones_that_matter );
	into.add ( "flesh_net_learns_what_it_is_shown", flesh_net_learns_what_it_is_shown );
	into.add ( "flesh_drawn_from_the_net_is_close_to_settled", flesh_drawn_from_the_net_is_close_to_settled );
	into.add ( "flesh_is_the_same_on_any_number_of_threads", flesh_is_the_same_on_any_number_of_threads );
	into.add ( "flesh_actions_make_remove_and_undo", flesh_actions_make_remove_and_undo );
	into.add ( "flesh_is_drawn_with_the_model", flesh_is_drawn_with_the_model );
	into.add ( "flesh_view_makes_and_removes", flesh_view_makes_and_removes );
	into.add ( "flesh_files_read_write_and_refuse", flesh_files_read_write_and_refuse );

}