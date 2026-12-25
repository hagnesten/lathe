#pragma once

#include "stock/essentials/integers/integers.h"
#include "tests/suite/suite.h"
#include "tests/draping_tests/draping_tests.h"
#include "sdk/lathe/lathe.h"

#define MINGLING_SCENE_HASH 0x8776971A118E87D4ull

namespace tests {

	world::entity mingling_sheet ( world::world& game, stock::vector3d at, float size );

	int32_t mingling_inside ( const world::world& game, world::entity body, const stock::list < stock::vector3 >& points );

	stock::list < stock::vector3 > mingling_shown ( const world::world& game, world::entity body );

	stock::list < stock::vector3 > mingling_drops ( const world::world& game, world::entity liquid );

	double mingling_top ( const world::world& game, world::entity one );

	void mingling_a_sheet_lies_over_a_soft_body ( check& report );

	void mingling_two_sheets_lie_on_each_other ( check& report );

	void mingling_two_sheets_lie_over_a_soft_body ( check& report );

	void mingling_soft_bodies_stack ( check& report );

	void mingling_soft_bodies_bounce_apart ( check& report );

	void mingling_a_sheet_falls_when_what_held_it_goes ( check& report );

	int32_t mingling_sides ( const world::world& game, world::entity sheet, const stock::list < stock::vector3 >& drops, stock::list < int8_t >& sides );

	void mingling_a_sheet_carries_water ( check& report );

	void mingling_a_filled_sheet_spills_over_its_rim ( check& report );

	void mingling_soft_bodies_float_as_they_weigh ( check& report );

	void mingling_gives_the_same_bits_however_it_runs ( check& report );

	void mingling_tests ( suite& into );

}