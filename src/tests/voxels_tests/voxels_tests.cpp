#include "tests/voxels_tests/voxels_tests.h"
#include "sim/voxels/filling/filling.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool tests::voxels_start ( voxels_bench& bench, int32_t across, int32_t up, int32_t deep ) {

	return sim::chunks_clear ( bench.bytes, across, up, deep, 0 ) && sim::chunks_open ( bench.bytes.data ( ), bench.bytes.count ( ), bench.grid );

}

bool tests::voxels_box ( voxels_bench& bench, sim::chunk_place low, sim::chunk_place high, uint32_t kind ) {

	if ( !sim::chunks_grow ( bench.bytes, sim::chunks_need ( bench.grid, low, high ) ) || !sim::chunks_open ( bench.bytes.data ( ), bench.bytes.count ( ), bench.grid ) )
		return false;

	for ( int32_t y = low.y; y <= high.y; y++ )
		for ( int32_t z = low.z; z <= high.z; z++ )
			for ( int32_t x = low.x; x <= high.x; x++ )
				if ( !sim::chunks_set ( bench.grid, x, y, z, kind ) )
					return false;

	return true;

}

sim::chunk_place tests::voxels_cells ( const voxels_bench& bench ) {

	return { bench.grid.head->across * CHUNKS_SIDE, bench.grid.head->up * CHUNKS_SIDE, bench.grid.head->deep * CHUNKS_SIDE };

}

int32_t tests::voxels_count ( const voxels_bench& bench ) {

	const sim::chunk_head& head = *bench.grid.head;
	int32_t count = 0;

	for ( int32_t y = 0; y < head.up * CHUNKS_SIDE; y++ )
		for ( int32_t z = 0; z < head.deep * CHUNKS_SIDE; z++ )
			for ( int32_t x = 0; x < head.across * CHUNKS_SIDE; x++ )
				count += sim::chunks_kind ( bench.grid, x, y, z ) ? 1 : 0;

	return count;

}

bool tests::voxels_sound ( const voxels_bench& bench ) {

	int32_t total = 0;

	for ( int32_t slot = 0; slot < sim::chunks_count ( bench.grid ); slot++ ) {

		const sim::chunk* held = sim::chunks_stored ( bench.grid, slot );
		int32_t solid = 0;

		total += sim::chunks_solid ( bench.grid, slot );

		for ( int32_t cell = 0; held && cell < CHUNKS_CELLS; cell++ ) {

			bool bit = held->rows [ cell / CHUNKS_SIDE ] & 1u << cell % CHUNKS_SIDE;

			if ( bit != ( held->kinds [ cell ] != 0 ) )
				return false;

			solid += bit ? 1 : 0;

		}

		if ( held && solid != held->solid )
			return false;

	}

	return total == bench.grid.head->solid && total == voxels_count ( bench );

}

void tests::voxels_keep_what_is_set ( check& report ) {

	voxels_bench bench;

	if ( !report.expect ( voxels_start ( bench, 3, 2, 2 ), "an empty volume opens" ) )
		return;

	report.expect ( !sim::chunks_set ( bench.grid, 5, 5, 5, 3 ), "without room nothing is set" );
	report.expect ( voxels_box ( bench, { 0, 0, 0 }, { 15, 15, 15 }, 7 ), "a whole chunk is filled cell by cell" );
	report.same ( sim::chunks_need ( bench.grid, { 0, 0, 0 }, { 15, 15, 15 } ), 1, "and then takes no room, being of one kind" );
	report.same ( bench.grid.head->solid, CHUNKS_CELLS, "every cell counted" );
	report.expect ( voxels_box ( bench, { 14, 3, 14 }, { 33, 20, 17 }, 9 ), "a box across chunks" );
	report.same ( sim::chunks_kind ( bench.grid, 33, 20, 17 ), 9u, "its last cell is there" );
	report.same ( sim::chunks_kind ( bench.grid, 34, 20, 17 ), 0u, "the one past it is not" );
	report.same ( sim::chunks_kind ( bench.grid, 0, 0, 0 ), 7u, "what was there before stays" );
	report.same ( sim::chunks_kind ( bench.grid, -1, 0, 0 ), 0u, "outside is empty" );
	report.expect ( voxels_sound ( bench ), "bits, kinds and counts agree" );
	report.expect ( voxels_box ( bench, { 0, 0, 0 }, { 47, 31, 31 }, 0 ), "all is taken out" );
	report.same ( bench.grid.head->solid, 0, "nothing is left" );
	report.same ( sim::chunks_left ( bench.grid ), bench.grid.head->room, "and every chunk is free again" );

}

void tests::voxels_ball ( stock::vector3 middle, float radius, stock::list < stock::vector3 >& points, stock::list < int32_t >& corners ) {

	const int32_t round = 24;
	const int32_t rings = 12;

	for ( int32_t ring = 0; ring <= rings; ring++ ) {

		for ( int32_t i = 0; i < round; i++ ) {

			float down = stock::pi_float * static_cast < float > ( ring ) / rings;
			float turn = 2.0f * stock::pi_float * static_cast < float > ( i ) / round;
			float wide = ring == 0 || ring == rings ? 0.0f : stock::sin ( down );

			points.push ( middle + stock::vector3 { wide * stock::cos ( turn ), stock::cos ( down ), wide * stock::sin ( turn ) } * radius );

		}

	}

	for ( int32_t ring = 0; ring < rings; ring++ ) {

		for ( int32_t i = 0; i < round; i++ ) {

			int32_t a = ring * round + i;
			int32_t b = ring * round + ( i + 1 ) % round;
			const int32_t made [ 6 ] = { a, b, a + round, b, b + round, a + round };

			for ( int32_t corner : made )
				corners.push ( corner );

		}

	}

}

void tests::voxels_take_the_shape_of_a_model ( check& report ) {

	stock::list < stock::vector3 > points;
	stock::list < int32_t > corners;
	stock::list < uint8_t > kinds;
	stock::list < uint8_t > whole;
	sim::fill_model from;
	sim::chunk_grid ball;
	const sim::chunk_place cells = { 40, 37, 34 };
	const stock::vector3 middle = { 19.7f, 18.2f, 17.1f };
	int32_t open = -1;
	int32_t wrong = 0;
	int32_t inside = 0;

	voxels_ball ( middle, 16.3f, points, corners );

	for ( int32_t i = 0; i < corners.count ( ); i += 3 )
		kinds.push ( points [ corners [ i ] ].x < middle.x ? 2 : 3 );

	from.points = points.data ( );
	from.corners = corners.data ( );
	from.kinds = kinds.data ( );
	from.faces = kinds.count ( );
	from.cell = 1.0f;

	if ( !report.expect ( sim::filling_build ( from, cells, whole, open ) && sim::chunks_open ( whole.data ( ), whole.count ( ), ball ), "a ball of triangles is filled" ) )
		return;

	for ( int32_t y = 0; y < cells.y; y++ ) {

		for ( int32_t z = 0; z < cells.z; z++ ) {

			for ( int32_t x = 0; x < cells.x; x++ ) {

				stock::vector3 at = stock::vector3 { x + 0.5f, y + 0.5f, z + 0.5f };
				float out = -1000.0f;

				for ( int32_t i = 0; i < corners.count ( ); i += 3 ) {

					stock::vector3 a = points [ corners [ i ] ];
					stock::vector3 normal = stock::cross ( points [ corners [ i + 1 ] ] - a, points [ corners [ i + 2 ] ] - a );
					float size = stock::length ( normal );

					if ( size > 0.001f )
						out = stock::max ( out, stock::abs ( stock::dot ( a - middle, normal ) ) == 0.0f ? out : stock::dot ( at - a, normal ) / size * ( stock::dot ( a - middle, normal ) > 0.0f ? 1.0f : -1.0f ) );

				}

				uint32_t kind = sim::chunks_kind ( ball, x, y, z );

				if ( stock::abs ( out ) > 0.001f && ( out < 0.0f ) != ( kind != 0 ) )
					wrong++;

				if ( kind != 0 )
					inside++;

			}

		}

	}

	report.same ( open, 0, "every row through it is closed" );
	report.same ( wrong, 0, "and exactly the cells with their middle inside are filled" );
	report.same ( ball.head->solid, inside, "as the head counts them" );
	report.expect ( sim::chunks_kind ( ball, 6, 18, 17 ) == 2 && sim::chunks_kind ( ball, 33, 18, 17 ) == 3, "each cell takes the kind of the nearest side" );

	stock::list < uint8_t > torn;
	sim::chunk_grid hole;
	int32_t leaks = 0;

	from.faces -= 100;
	report.expect ( sim::filling_build ( from, cells, torn, open ) && sim::chunks_open ( torn.data ( ), torn.count ( ), hole ) && open > 0, "a ball with a hole has open rows" );

	for ( int32_t y = 0; y < cells.y; y++ )
		for ( int32_t z = 0; z < cells.z; z++ )
			for ( int32_t x = 0; x < cells.x; x++ )
				if ( sim::chunks_kind ( hole, x, y, z ) != 0 && sim::chunks_kind ( ball, x, y, z ) == 0 )
					leaks++;

	report.expect ( leaks == 0 && hole.head->solid > 0 && hole.head->solid < ball.head->solid, "which stay empty instead of running out of it" );

	const stock::vector3 box [ 8 ] = { { 0.0f, 0.0f, 0.0f }, { 20.0f, 0.0f, 0.0f }, { 20.0f, 20.0f, 0.0f }, { 0.0f, 20.0f, 0.0f }, { 0.0f, 0.0f, 20.0f }, { 20.0f, 0.0f, 20.0f }, { 20.0f, 20.0f, 20.0f }, { 0.0f, 20.0f, 20.0f } };
	const int32_t sides [ 36 ] = { 0, 2, 1, 0, 3, 2, 4, 5, 6, 4, 6, 7, 0, 1, 5, 0, 5, 4, 3, 6, 2, 3, 7, 6, 0, 4, 7, 0, 7, 3, 1, 2, 6, 1, 6, 5 };
	const uint8_t one [ 12 ] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };

	from.points = box;
	from.corners = sides;
	from.kinds = one;
	from.faces = 12;
	report.expect ( sim::filling_build ( from, { 20, 20, 20 }, torn, open ) && sim::chunks_open ( torn.data ( ), torn.count ( ), hole ), "a box is filled" );
	report.expect ( open == 0 && hole.head->solid == 8000, "with every cell, also those behind the line where two triangles of a side meet" );

}

void tests::voxels_start_as_a_block ( check& report ) {

	voxels_bench bench;
	voxels_bench slow;
	sim::part_work work;
	int32_t counts [ CHUNKS_STORED ] = { };
	const sim::chunk_place cells = { 40, 33, 16 };

	if ( !report.expect ( sim::carving_block ( bench.bytes, cells, 3 ) && sim::chunks_open ( bench.bytes.data ( ), bench.bytes.count ( ), bench.grid ), "a block of 40 by 33 by 16 cells" ) )
		return;

	voxels_start ( slow, 3, 3, 1 );
	voxels_box ( slow, { 0, 0, 0 }, { 39, 32, 15 }, 3 );
	sim::chunks_tally ( bench.grid, counts );
	report.expect ( sim::chunks_hash ( bench.grid ) == sim::chunks_hash ( slow.grid ), "is what filling it cell by cell gives" );
	report.same ( counts [ 3 ], 40 * 33 * 16, "with every cell counted by its kind" );
	report.expect ( voxels_sound ( bench ), "and is sound" );
	report.same ( sim::chunks_left ( bench.grid ), 0, "in no more room than it needs" );
	sim::parting_find ( bench.grid, PARTING_TOP, cells, work );
	report.expect ( work.pieces.count ( ) == 1 && work.pieces [ 0 ].held, "it can be held at a top that is not the end of a chunk" );
	voxels_box ( bench, { 0, 32, 0 }, { 39, 32, 15 }, 0 );
	sim::parting_find ( bench.grid, PARTING_TOP, cells, work );
	report.expect ( work.pieces.count ( ) == 1 && !work.pieces [ 0 ].held, "and comes loose without its top layer" );

	sim::carve_tally filled;

	sim::carving_block ( bench.bytes, cells, 0 );
	sim::carving_grow ( bench.bytes, sim::carving_ball ( { 38.0f, 30.0f, 8.0f }, 12.0f ) );
	sim::chunks_open ( bench.bytes.data ( ), bench.bytes.count ( ), bench.grid );
	sim::carving_fill ( bench.grid, sim::carving_ball ( { 38.0f, 30.0f, 8.0f }, 12.0f ), 2, cells, filled );
	report.expect ( filled.count > 1000 && sim::carving_within ( bench.grid, cells ), "a filling stays inside the volume" );

	const sim::chunk_place sizes [ 2 ] = { { 35, 60, 9 }, { 40, 33, 16 } };

	for ( sim::chunk_place size : sizes ) {

		int32_t expected = 0;

		for ( int32_t i = 0; i < size.x * size.y * size.z; i++ )
			expected += sim::chunks_kind ( bench.grid, i % size.x, i / size.x / size.z, i / size.x % size.z ) ? 1 : 0;

		report.expect ( sim::carving_fit ( bench.bytes, size ) && sim::chunks_open ( bench.bytes.data ( ), bench.bytes.count ( ), bench.grid ), "a volume can be made another size" );
		report.same ( voxels_count ( bench ), expected, "it keeps the cells that still fit" );
		report.expect ( voxels_sound ( bench ) && sim::carving_within ( bench.grid, size ), "and is sound" );

	}

	report.expect ( !sim::carving_block ( bench.bytes, { 1025, 1, 1 }, 1 ), "more than 1024 cells along a side are refused" );

}

void tests::voxels_pack_and_unpack ( check& report ) {

	voxels_bench bench;
	voxels_bench again;
	stock::list < uint8_t > runs;

	if ( !report.expect ( voxels_start ( bench, 4, 3, 2 ) && voxels_box ( bench, { 0, 0, 0 }, { 63, 15, 31 }, 1 ) && voxels_box ( bench, { 10, 10, 3 }, { 40, 40, 20 }, 2 ), "a volume is built" ) )
		return;

	sim::chunks_write ( bench.grid, runs );

	if ( !report.expect ( sim::chunks_read ( runs.data ( ), runs.count ( ), again.bytes ) && sim::chunks_open ( again.bytes.data ( ), again.bytes.count ( ), again.grid ), "it reads back" ) )
		return;

	report.expect ( sim::chunks_hash ( bench.grid ) == sim::chunks_hash ( again.grid ), "with the same cells" );
	report.expect ( voxels_sound ( again ), "and sound counts" );
	report.same ( sim::chunks_left ( again.grid ), 0, "in no more room than it needs" );
	report.expect ( runs.count ( ) < bench.bytes.count ( ) / 4, stock::writer ( ).number ( runs.count ( ) ).add ( " bytes as runs, " ).number ( bench.bytes.count ( ) ).add ( " in memory" ).get ( ) );

}

void tests::voxels_refuse_broken_files ( check& report ) {

	voxels_bench bench;
	voxels_bench again;
	stock::list < uint8_t > runs;
	int32_t taken = 0;

	if ( !report.expect ( voxels_start ( bench, 2, 2, 1 ) && voxels_box ( bench, { 3, 3, 3 }, { 20, 9, 9 }, 5 ), "a volume is built" ) )
		return;

	sim::chunks_write ( bench.grid, runs );

	for ( int32_t size = 0; size < runs.count ( ); size++ )
		taken += sim::chunks_read ( runs.data ( ), size, again.bytes ) ? 1 : 0;

	report.same ( taken, 0, "no file that was cut short is taken" );
	runs.push ( 1 );
	runs.push ( 1 );
	report.expect ( !sim::chunks_read ( runs.data ( ), runs.count ( ), again.bytes ), "nor one with cells to spare" );
	runs.resize ( runs.count ( ) - 2 );
	runs [ 1 ] = 0xFF;
	report.expect ( !sim::chunks_read ( runs.data ( ), runs.count ( ), again.bytes ), "nor one of a size that is too large" );

	const uint8_t endless [ 18 ] = { 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 4, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

	report.expect ( !sim::chunks_read ( endless, 18, again.bytes ), "nor a count without an end" );

}

void tests::voxels_are_cut_exactly ( check& report ) {

	voxels_bench bench;
	const uint32_t strengths [ CHUNKS_STORED ] = { };

	if ( !report.expect ( voxels_start ( bench, 4, 4, 4 ) && voxels_box ( bench, { 0, 0, 0 }, { 63, 63, 63 }, 1 ), "a solid block" ) )
		return;

	auto cut = [ & ] ( const sim::carve_shape& with, sim::carve_tally& gone ) {

		return sim::carving_grow ( bench.bytes, with ) && sim::chunks_open ( bench.bytes.data ( ), bench.bytes.count ( ), bench.grid ) && sim::carving_cut ( bench.grid, with, strengths, gone );

	};

	sim::carve_tally ball;
	sim::carve_tally again;
	sim::carve_tally box;
	sim::carve_tally rod;
	int32_t inside = 0;

	for ( int32_t i = 0; i < 64 * 64 * 64; i++ ) {

		int32_t x = 2 * ( i % 64 ) + 1 - 40;
		int32_t y = 2 * ( i / 64 % 64 ) + 1 - 40;
		int32_t z = 2 * ( i / 4096 ) + 1 - 40;

		inside += x * x + y * y + z * z <= 20 * 20 ? 1 : 0;

	}

	report.expect ( cut ( sim::carving_ball ( { 20.0f, 20.0f, 20.0f }, 10.0f ), ball ), "a ball is cut" );
	report.same ( ball.count, inside, "it takes the cells whose middles are inside, and no other" );
	report.same ( ball.gone [ 1 ], inside, "all of the kind that was there" );
	report.same ( ball.sum [ 0 ] * 2 + ball.count, static_cast < int64_t > ( ball.count ) * 40, "evenly about its middle" );
	report.same ( ball.slots.count ( ), 8, "eight chunks changed" );
	report.expect ( cut ( sim::carving_ball ( { 20.0f, 20.0f, 20.0f }, 10.0f ), again ) && again.count == 0 && again.slots.empty ( ), "cutting there again changes nothing" );

	const float half_root = 0.70710678f;
	const stock::vector3 straight [ 3 ] = { { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } };
	const stock::vector3 turned [ 3 ] = { { half_root, 0.0f, half_root }, { 0.0f, 1.0f, 0.0f }, { -half_root, 0.0f, half_root } };

	report.expect ( cut ( sim::carving_box ( { 48.0f, 48.0f, 48.0f }, straight, { 4.0f, 3.0f, 2.0f } ), box ), "a box is cut" );
	report.same ( box.count, 8 * 6 * 4, "it takes exactly its cells" );
	box = sim::carve_tally ( );
	report.expect ( cut ( sim::carving_box ( { 48.0f, 16.0f, 48.0f }, turned, { 8.0f, 2.0f, 8.0f } ), box ), "a turned box is cut" );
	report.expect ( stock::abs ( box.count - 16 * 4 * 16 ) <= 48, stock::writer ( ).number ( box.count ).add ( " cells, where its volume is 1024" ).get ( ) );
	report.expect ( cut ( sim::carving_capsule ( { 8.0f, 50.0f, 8.0f }, { 40.0f, 50.0f, 8.0f }, 3.0f ), rod ), "a capsule is cut" );
	report.same ( rod.count, 32 * 32 + 136, "it takes the 32 cells of each slice and the 136 of the ball its ends make" );
	report.expect ( voxels_sound ( bench ), "bits, kinds and counts agree after it all" );

	sim::carve_tally out;

	report.expect ( cut ( sim::carving_ball ( { -50.0f, 0.0f, 0.0f }, 10.0f ), out ) && out.count == 0, "a cut beside the volume takes nothing" );

}

void tests::voxels_hold_against_weak_blows ( check& report ) {

	voxels_bench bench;
	uint32_t strengths [ CHUNKS_STORED ] = { };
	sim::carve_tally weak;
	sim::carve_tally fair;

	strengths [ 1 ] = 100;
	strengths [ 2 ] = 1000;

	if ( !report.expect ( voxels_start ( bench, 2, 2, 2 ) && voxels_box ( bench, { 0, 0, 0 }, { 15, 31, 31 }, 1 ) && voxels_box ( bench, { 16, 0, 0 }, { 31, 31, 31 }, 2 ), "half of it soft and half hard" ) )
		return;

	sim::carve_shape blow = sim::carving_ball ( { 16.0f, 16.0f, 16.0f }, 8.0f, 90 );

	sim::carving_grow ( bench.bytes, blow );
	sim::chunks_open ( bench.bytes.data ( ), bench.bytes.count ( ), bench.grid );
	report.expect ( sim::carving_cut ( bench.grid, blow, strengths, weak ) && weak.count == 0, "a blow weaker than both does nothing" );
	blow.power = 400;
	report.expect ( sim::carving_cut ( bench.grid, blow, strengths, fair ), "a stronger one cuts" );
	report.expect ( fair.gone [ 1 ] > 0 && fair.gone [ 2 ] == 0, "only the soft half" );
	report.expect ( sim::chunks_kind ( bench.grid, 8, 16, 16 ) == 1 && sim::chunks_kind ( bench.grid, 9, 16, 16 ) == 0, "as far out as a quarter of its power is left" );

}

void tests::voxels_come_loose_when_cut_off ( check& report ) {

	voxels_bench bench;
	voxels_bench loose;
	sim::part_work work;
	sim::chunk_place corner;

	if ( !report.expect ( voxels_start ( bench, 3, 3, 1 ), "a volume" ) )
		return;

	voxels_box ( bench, { 4, 0, 4 }, { 7, 30, 7 }, 1 );
	voxels_box ( bench, { 36, 0, 4 }, { 39, 30, 7 }, 1 );
	voxels_box ( bench, { 0, 31, 0 }, { 47, 34, 15 }, 2 );
	sim::parting_find ( bench.grid, PARTING_BOTTOM, voxels_cells ( bench ), work );
	report.expect ( work.pieces.count ( ) == 1 && work.pieces [ 0 ].held && work.pieces [ 0 ].count == bench.grid.head->solid, "a table on two legs is one piece and held" );

	voxels_box ( bench, { 4, 20, 4 }, { 7, 20, 7 }, 0 );
	sim::parting_find ( bench.grid, PARTING_BOTTOM, voxels_cells ( bench ), work );
	report.expect ( work.pieces.count ( ) == 2 && work.pieces [ 0 ].held && work.pieces [ 1 ].held, "with one leg cut the stump and the rest are both held" );

	voxels_box ( bench, { 36, 10, 4 }, { 39, 10, 7 }, 0 );
	sim::parting_find ( bench.grid, PARTING_BOTTOM, voxels_cells ( bench ), work );

	int32_t free = -1;

	for ( int32_t i = 0; i < work.pieces.count ( ); i++ )
		if ( !work.pieces [ i ].held )
			free = i;

	if ( !report.expect ( work.pieces.count ( ) == 3 && free >= 0, "with both cut the top is loose" ) )
		return;

	sim::part_piece piece = work.pieces [ free ];
	int32_t before = bench.grid.head->solid;

	report.same ( piece.count, 48 * 4 * 16 + 10 * 16 + 20 * 16, "with what is left of its legs" );
	report.expect ( piece.low.x == 0 && piece.low.y == 11 && piece.low.z == 0 && piece.high.x == 47 && piece.high.y == 34 && piece.high.z == 15, "and its bounds are exact" );

	if ( !report.expect ( sim::parting_take ( bench.grid, work, piece, loose.bytes, corner ) && sim::chunks_open ( loose.bytes.data ( ), loose.bytes.count ( ), loose.grid ), "it is lifted out" ) )
		return;

	report.same ( loose.grid.head->solid + bench.grid.head->solid, before, "no cell is lost or made" );
	report.same ( loose.grid.head->solid, piece.count, "the piece has all of its own" );
	report.same ( sim::chunks_kind ( loose.grid, 47, 34 - corner.y, 15 ), 2u, "its cells keep their kinds and places" );
	report.same ( sim::chunks_kind ( bench.grid, 47, 34, 15 ), 0u, "and are gone from where they were" );
	report.expect ( voxels_sound ( bench ) && voxels_sound ( loose ), "both are sound" );

	voxels_box ( bench, { 20, 40, 5 }, { 20, 40, 5 }, 3 );
	voxels_box ( bench, { 21, 41, 5 }, { 21, 41, 5 }, 3 );
	sim::parting_find ( bench.grid, PARTING_BOTTOM, voxels_cells ( bench ), work );
	report.same ( work.pieces.count ( ), 4, "cells that meet only at an edge do not hold each other" );

}

void tests::voxels_are_covered_with_boxes ( check& report ) {

	voxels_bench bench;
	const uint32_t strengths [ CHUNKS_STORED ] = { };
	stock::list < sim::cover_box > boxes;
	stock::list < uint8_t > times;
	sim::carve_shape ball = sim::carving_ball ( { 16.0f, 16.0f, 16.0f }, 7.0f );
	sim::carve_tally gone;
	int32_t wrong = 0;

	if ( !report.expect ( voxels_start ( bench, 2, 2, 2 ) && voxels_box ( bench, { 0, 0, 0 }, { 31, 31, 31 }, 1 ), "a solid block" ) )
		return;

	for ( int32_t slot = 0; slot < 8; slot++ )
		sim::covering_chunk ( bench.grid, slot, boxes );

	report.same ( boxes.count ( ), 8, "takes one box for each chunk" );
	sim::carving_grow ( bench.bytes, ball );
	sim::chunks_open ( bench.bytes.data ( ), bench.bytes.count ( ), bench.grid );
	sim::carving_cut ( bench.grid, ball, strengths, gone );
	boxes.clear ( );

	for ( int32_t slot = 0; slot < 8; slot++ )
		sim::covering_chunk ( bench.grid, slot, boxes );

	times.resize ( 32 * 32 * 32 );
	stock::bytes_zero ( times.data ( ), times.count ( ) );

	for ( const sim::cover_box& box : boxes )
		for ( int32_t y = box.low.y; y <= box.high.y; y++ )
			for ( int32_t z = box.low.z; z <= box.high.z; z++ )
				for ( int32_t x = box.low.x; x <= box.high.x; x++ )
					times [ ( y * 32 + z ) * 32 + x ]++;

	for ( int32_t i = 0; i < times.count ( ); i++ )
		wrong += times [ i ] != ( sim::chunks_kind ( bench.grid, i % 32, i / 1024, i / 32 % 32 ) ? 1 : 0 ) ? 1 : 0;

	report.expect ( gone.count > 0, "a ball is cut out of its middle" );
	report.same ( wrong, 0, "every solid cell is in one box and no empty one in any" );
	report.expect ( boxes.count ( ) < bench.grid.head->solid / 50, stock::writer ( ).number ( boxes.count ( ) ).add ( " boxes for " ).number ( bench.grid.head->solid ).add ( " cells" ).get ( ) );

}

void tests::voxels_answer_rays ( check& report ) {

	voxels_bench bench;
	sim::seek_hit hit;
	uint32_t random = 777;
	int32_t hits = 0;
	int32_t missed = 0;
	int32_t early = 0;
	int32_t inside = 0;
	int32_t started = 0;
	int32_t outside = 0;

	if ( !report.expect ( voxels_start ( bench, 3, 3, 3 ) && voxels_box ( bench, { 20, 0, 0 }, { 22, 47, 47 }, 4 ), "a wall" ) )
		return;

	report.expect ( sim::seeking_ray ( bench.grid, { -10.0f, 5.5f, 7.5f }, { 1.0f, 0.0f, 0.0f }, 100.0f, hit ), "a ray from outside meets it" );
	report.expect ( hit.cell.x == 20 && hit.cell.y == 5 && hit.cell.z == 7 && hit.kind == 4, "in the right cell, of the right kind" );
	report.close ( hit.distance, 30.0, 0.0001, "at the right distance" );
	report.expect ( hit.axis == 0 && hit.side == -1, "on the side it came from" );
	report.expect ( sim::seeking_ray ( bench.grid, { 60.0f, 5.5f, 7.5f }, { -1.0f, 0.0f, 0.0f }, 100.0f, hit ) && hit.cell.x == 22 && hit.side == 1, "and from the other side" );
	report.expect ( !sim::seeking_ray ( bench.grid, { -10.0f, 5.5f, 7.5f }, { 1.0f, 0.0f, 0.0f }, 29.0f, hit ), "one that is too short does not" );
	report.expect ( !sim::seeking_ray ( bench.grid, { 5.0f, 5.5f, 7.5f }, { 0.0f, 1.0f, 0.0f }, 100.0f, hit ), "nor one that runs beside it" );
	report.expect ( sim::seeking_ray ( bench.grid, { 21.5f, 5.5f, 7.5f }, { 0.0f, 1.0f, 0.0f }, 100.0f, hit ) && hit.distance == 0.0f && hit.axis == -1, "one that starts inside is there at once" );

	auto next = [ & ] ( float most ) {

		random = random * 1664525u + 1013904223u;

		return static_cast < float > ( random >> 16 ) * most / 65536.0f;

	};

	voxels_box ( bench, { 0, 0, 0 }, { 47, 47, 47 }, 0 );

	for ( int32_t i = 0; i < 40; i++ ) {

		int32_t x = static_cast < int32_t > ( next ( 44.0f ) );
		int32_t y = static_cast < int32_t > ( next ( 44.0f ) );
		int32_t z = static_cast < int32_t > ( next ( 44.0f ) );

		voxels_box ( bench, { x, y, z }, { x + 3, y + 3, z + 3 }, 1 );

	}

	for ( int32_t i = 0; i < 2000; i++ ) {

		float fx = next ( 80.0f ) - 16.0f;
		float fy = next ( 80.0f ) - 16.0f;
		float fz = next ( 80.0f ) - 16.0f;
		float tx = next ( 48.0f );
		float ty = next ( 48.0f );
		float tz = next ( 48.0f );
		stock::vector3 from = { fx, fy, fz };
		stock::vector3 way = { tx - fx, ty - fy, tz - fz };
		bool met = sim::seeking_ray ( bench.grid, from, way, 1.0f, hit );
		float until = met ? hit.distance : 1.0f;

		hits += met ? 1 : 0;

		if ( met ) {

			float px = fx + way.x * hit.distance - static_cast < float > ( hit.cell.x );
			float py = fy + way.y * hit.distance - static_cast < float > ( hit.cell.y );
			float pz = fz + way.z * hit.distance - static_cast < float > ( hit.cell.z );

			outside += px < -0.001f || py < -0.001f || pz < -0.001f || px > 1.001f || py > 1.001f || pz > 1.001f ? 1 : 0;
			early += sim::chunks_kind ( bench.grid, hit.cell.x, hit.cell.y, hit.cell.z ) ? 0 : 1;

		}

		if ( met && hit.axis < 0 ) {

			inside += hit.distance == 0.0f ? 1 : 0;
			started += sim::chunks_kind ( bench.grid, static_cast < int32_t > ( stock::floor ( fx ) ), static_cast < int32_t > ( stock::floor ( fy ) ), static_cast < int32_t > ( stock::floor ( fz ) ) ) ? 1 : 0;

			continue;

		}

		for ( int32_t k = 0; k < 400; k++ ) {

			float at = until * static_cast < float > ( k ) / 400.0f;
			float x = fx + way.x * at;
			float y = fy + way.y * at;
			float z = fz + way.z * at;
			int32_t cx = static_cast < int32_t > ( stock::floor ( x ) );
			int32_t cy = static_cast < int32_t > ( stock::floor ( y ) );
			int32_t cz = static_cast < int32_t > ( stock::floor ( z ) );
			float edge = stock::min ( stock::min ( stock::min ( x - static_cast < float > ( cx ), static_cast < float > ( cx + 1 ) - x ), stock::min ( y - static_cast < float > ( cy ), static_cast < float > ( cy + 1 ) - y ) ), stock::min ( z - static_cast < float > ( cz ), static_cast < float > ( cz + 1 ) - z ) );

			missed += edge > 0.001f && sim::chunks_kind ( bench.grid, cx, cy, cz ) ? 1 : 0;

		}

	}

	report.expect ( hits > 300 && hits < 1950, stock::writer ( ).number ( hits ).add ( " of 2000 rays meet something among 40 blocks" ).get ( ) );
	report.expect ( inside > 0 && inside == started, stock::writer ( ).number ( inside ).add ( " start in a solid cell and are told so at once" ).get ( ) );
	report.same ( missed, 0, "none passes through a solid cell on its way" );
	report.same ( early, 0, "none stops in an empty one" );
	report.same ( outside, 0, "and each point told lies on its cell" );

}

void tests::voxels_are_skinned_without_gaps ( check& report ) {

	voxels_bench bench;
	const uint32_t strengths [ CHUNKS_STORED ] = { };
	sim::carve_shape ball = sim::carving_ball ( { 16.0f, 30.0f, 17.0f }, 9.0f );
	sim::carve_tally gone;
	sim::skin_mesh skin;
	physics::mesh made;
	stock::text why;
	int32_t shown = 0;
	int32_t open = 0;
	double area = 0.0;
	double volume = 0.0;

	if ( !report.expect ( voxels_start ( bench, 2, 2, 2 ) && voxels_box ( bench, { 0, 0, 0 }, { 31, 27, 31 }, 1 ) && voxels_box ( bench, { 5, 20, 3 }, { 21, 27, 26 }, 2 ), "a block of two kinds" ) )
		return;

	sim::carving_grow ( bench.bytes, ball );
	sim::chunks_open ( bench.bytes.data ( ), bench.bytes.count ( ), bench.grid );
	sim::carving_cut ( bench.grid, ball, strengths, gone );
	sim::skinning_build ( bench.grid, 1.0f, skin );

	for ( int32_t i = 0; i < 32 * 32 * 32 * 6; i++ ) {

		int32_t cell [ 3 ] = { i / 6 % 32, i / 6 / 1024, i / 6 / 32 % 32 };

		shown += sim::skinning_shown ( bench.grid, cell, i % 6 / 2, i % 2 ? 1 : -1 ) ? 1 : 0;

	}

	if ( !report.expect ( physics::meshes_build ( skin.points.data ( ), skin.points.count ( ), skin.corners.data ( ), skin.corners.count ( ) / 3, made, why ), why.get ( ) ) )
		return;

	for ( const physics::mesh_face& face : made.faces ) {

		stock::vector3 a = made.points [ face.corners [ 0 ] ];
		stock::vector3 b = made.points [ face.corners [ 1 ] ];
		stock::vector3 c = made.points [ face.corners [ 2 ] ];

		area += static_cast < double > ( stock::length ( stock::cross ( b - a, c - a ) ) ) * 0.5;
		volume += static_cast < double > ( stock::dot ( a, stock::cross ( b, c ) ) ) / 6.0;

		for ( physics::mesh_edge edge : face.edges )
			open += edge == physics::mesh_edge::OPEN ? 1 : 0;

	}

	report.expect ( gone.count > 0, "with a bowl cut out of its top" );
	report.same ( skin.kinds.count ( ), skin.corners.count ( ) / 3, "every triangle knows its kind" );
	report.same ( made.faces.count ( ), skin.kinds.count ( ), "and none is flat to a line" );
	report.close ( area, static_cast < double > ( shown ), 0.05, "it covers each bare side of a cell once" );
	report.close ( volume, static_cast < double > ( bench.grid.head->solid ), 0.5, "and holds exactly the solid cells" );
	report.same ( open, 0, "no edge is left without its neighbor" );
	report.expect ( skin.kinds.count ( ) < shown, stock::writer ( ).number ( skin.kinds.count ( ) ).add ( " triangles for " ).number ( shown ).add ( " bare sides" ).get ( ) );

}

void tests::voxels_let_a_ball_roll_smoothly ( check& report ) {

	voxels_bench bench;
	sim::skin_mesh skin;
	physics::space world;
	physics::body_definition ground;
	physics::body_definition ball;
	stock::text why;
	float lowest = 100.0f;
	float highest = -100.0f;
	float aside = 0.0f;

	if ( !report.expect ( voxels_start ( bench, 6, 1, 2 ) && voxels_box ( bench, { 0, 0, 0 }, { 95, 7, 31 }, 1 ), "a floor" ) )
		return;

	for ( int32_t i = 0; i < 40; i++ )
		voxels_box ( bench, { i * 7 % 90, 4, i * 5 % 27 }, { i * 7 % 90 + 1 + i % 5, 7, i * 5 % 27 + 1 + i % 4 }, static_cast < uint32_t > ( 2 + i % 3 ) );

	sim::skinning_build ( bench.grid, 0.1f, skin );
	physics::space_start ( world, physics::space_settings ( ) );
	ground.kind = physics::body_kind::STATIC;

	if ( !report.expect ( physics::space_shape_mesh ( world, skin.points.data ( ), skin.points.count ( ), skin.corners.data ( ), skin.corners.count ( ) / 3, ground.collider, why ), why.get ( ) ) )
		return;

	ball.collider.kind = physics::shape_kind::SPHERE;
	ball.collider.radius = 0.25f;
	ball.position = { 0.6f, 1.05f, 1.63f };
	ball.velocity = { 3.0f, 0.0f, 0.0f };
	ball.angular_velocity = { 0.0f, 0.0f, -12.0f };
	physics::space_add_body ( world, ground );

	int32_t rolling = physics::space_add_body ( world, ball );

	for ( int32_t i = 0; i < 150; i++ ) {

		physics::space_step ( world, 1.0f / 60.0f );

		const physics::body& now = *physics::space_body ( world, rolling );

		if ( i < 20 )
			continue;

		lowest = stock::min ( lowest, now.center.y );
		highest = stock::max ( highest, now.center.y );
		aside = stock::max ( aside, stock::abs ( now.center.z - 1.63f ) );

	}

	const physics::body& last = *physics::space_body ( world, rolling );

	report.expect ( last.center.x > 7.0f, stock::writer ( ).add ( "it rolls " ).fixed ( static_cast < double > ( last.center.x ) - 0.6, 3 ).add ( " m" ).get ( ) );
	report.expect ( highest - lowest < 0.001f, stock::writer ( ).add ( "and rises and falls by " ).fixed ( static_cast < double > ( highest - lowest ) * 1000.0, 4 ).add ( " mm over the seams" ).get ( ) );
	report.expect ( aside < 0.001f, stock::writer ( ).add ( "straying " ).fixed ( static_cast < double > ( aside ) * 1000.0, 4 ).add ( " mm to the side" ).get ( ) );
	report.close ( static_cast < double > ( lowest ), 1.05, 0.01, "on top of the cells" );

}

void tests::voxels_read_their_kinds ( check& report ) {

	const char* wrong [ 7 ] = {

		"",
		"lathe grains 1\nkind \"a\"\n",
		"lathe cells 1\n",
		"lathe cells 1\nrough 0.5\n",
		"lathe cells 1\nkind \"a\"\nkind \"a\"\n",
		"lathe cells 1\nkind \"a\"\nweight 0\n",
		"lathe cells 1\nkind \"a\"\ncolor \"#ffffff #000000\"\n"

	};

	sim::matter_kit kit;
	stock::text why;
	uint32_t strengths [ CHUNKS_STORED ] = { };

	if ( !report.expect ( sim::matter_parse ( sim::matter_starter, stock::length ( sim::matter_starter ), kit, why ), why.get ( ) ) )
		return;

	int32_t steel = sim::matter_find ( kit, "steel" );
	int32_t earth = sim::matter_find ( kit, "earth" );

	report.same ( kit.kinds.count ( ), 6, "the engine's own five kinds, after empty" );
	report.expect ( sim::matter_find ( kit, "concrete" ) == 1 && sim::matter_find ( kit, "glue" ) == MATTER_NONE, "found by name" );

	if ( !report.expect ( steel > 0 && earth > 0, "steel and earth are among them" ) )
		return;

	sim::matter_strengths ( kit, strengths );
	report.expect ( kit.kinds [ steel ].metal == 1.0f && kit.kinds [ steel ].weight == 7850.0f, "with the numbers of the file" );
	report.expect ( strengths [ steel ] == 60000 && strengths [ earth ] == 400 && strengths [ 0 ] == 0, "and strengths in thousandths of a newton second" );

	for ( const char* one : wrong ) {

		why = stock::text ( );
		report.expect ( !sim::matter_parse ( one, stock::length ( one ), kit, why ) && !why.empty ( ), stock::writer ( ).add ( "refused: " ).add ( why ).get ( ) );

	}

}

void tests::voxels_end_in_fixed_bits ( check& report ) {

	voxels_bench bench;
	uint32_t strengths [ CHUNKS_STORED ] = { };
	sim::part_work work;
	uint32_t random = 12345;
	uint64_t made = 0;

	auto next = [ & ] ( float most ) {

		random = random * 1664525u + 1013904223u;

		return static_cast < float > ( random >> 16 ) * most / 65536.0f;

	};

	strengths [ 1 ] = 200;
	strengths [ 2 ] = 500;

	if ( !report.expect ( voxels_start ( bench, 4, 4, 4 ) && voxels_box ( bench, { 0, 0, 0 }, { 63, 40, 63 }, 1 ) && voxels_box ( bench, { 8, 8, 8 }, { 50, 63, 50 }, 2 ), "a block with a harder one in it" ) )
		return;

	for ( int32_t i = 0; i < 60; i++ ) {

		float x = next ( 64.0f );
		float y = next ( 64.0f );
		float z = next ( 64.0f );
		float round = 2.0f + next ( 9.0f );
		float power = 300.0f + next ( 3000.0f );
		sim::carve_shape with = sim::carving_ball ( { x, y, z }, round, static_cast < uint32_t > ( power ) );
		sim::carve_tally gone;

		if ( i % 3 == 1 )
			with = sim::carving_capsule ( { x, y, z }, { y, z, x }, round * 0.4f, static_cast < uint32_t > ( power ) );

		sim::carving_grow ( bench.bytes, with );
		sim::chunks_open ( bench.bytes.data ( ), bench.bytes.count ( ), bench.grid );
		sim::carving_cut ( bench.grid, with, strengths, gone );
		sim::parting_find ( bench.grid, PARTING_BOTTOM, voxels_cells ( bench ), work );

		for ( const sim::part_piece& piece : work.pieces ) {

			voxels_bench loose;
			sim::chunk_place corner;

			if ( piece.held || !sim::parting_take ( bench.grid, work, piece, loose.bytes, corner ) || !sim::chunks_open ( loose.bytes.data ( ), loose.bytes.count ( ), loose.grid ) )
				continue;

			made = made * 31 + sim::chunks_hash ( loose.grid );

		}

	}

	report.expect ( voxels_sound ( bench ), "the volume is sound after 60 cuts" );
	report.same ( made * 31 + sim::chunks_hash ( bench.grid ), 301731022920256509, "the volume and all its pieces end in the same bits everywhere" );

}

void tests::voxels_tests ( suite& into ) {

	into.add ( "voxels_keep_what_is_set", voxels_keep_what_is_set );
	into.add ( "voxels_start_as_a_block", voxels_start_as_a_block );
	into.add ( "voxels_pack_and_unpack", voxels_pack_and_unpack );
	into.add ( "voxels_refuse_broken_files", voxels_refuse_broken_files );
	into.add ( "voxels_are_cut_exactly", voxels_are_cut_exactly );
	into.add ( "voxels_hold_against_weak_blows", voxels_hold_against_weak_blows );
	into.add ( "voxels_come_loose_when_cut_off", voxels_come_loose_when_cut_off );
	into.add ( "voxels_are_covered_with_boxes", voxels_are_covered_with_boxes );
	into.add ( "voxels_answer_rays", voxels_answer_rays );
	into.add ( "voxels_are_skinned_without_gaps", voxels_are_skinned_without_gaps );
	into.add ( "voxels_let_a_ball_roll_smoothly", voxels_let_a_ball_roll_smoothly );
	into.add ( "voxels_read_their_kinds", voxels_read_their_kinds );
	into.add ( "voxels_take_the_shape_of_a_model", voxels_take_the_shape_of_a_model );
	into.add ( "voxels_end_in_fixed_bits", voxels_end_in_fixed_bits );

}