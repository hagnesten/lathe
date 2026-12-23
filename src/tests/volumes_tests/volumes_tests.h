#pragma once

#include "tests/suite/suite.h"
#include "stock/containers/list/list.h"
#include "models/model/model.h"

#define VOLUMES_TESTS_ROUNDS 2500
#define VOLUMES_TESTS_RADIUS 10.0
#define VOLUMES_TESTS_BAND 3.0

namespace tests {

	struct volumes_recipe {

		uint32_t version = 224;
		uint32_t packing = 0;
		bool halved = false;
		bool wide = false;
		bool affine = false;
		double size = 0.1;
		const char* kind = "level set";

	};

	struct volumes_packer {

		volumes_recipe how;
		stock::list < uint8_t > bytes;

	};

	void volumes_put ( volumes_packer& into, uint64_t value, int32_t size );

	void volumes_words ( volumes_packer& into, const char* words );

	void volumes_real ( stock::list < uint8_t >& into, double value );

	void volumes_number ( const volumes_recipe& how, bool stored, double value, stock::list < uint8_t >& into );

	void volumes_packed ( volumes_packer& into, const stock::list < uint8_t >& plain );

	double volumes_away ( int32_t x, int32_t y, int32_t z );

	void volumes_tree ( volumes_packer& into );

	void volumes_leaf ( volumes_packer& into, int32_t x, int32_t y, int32_t z, bool values );

	void volumes_file ( const volumes_recipe& how, volumes_packer& into );

	void volumes_check_ball ( check& report, const models::model& made, double size, const char* what );

	void volumes_become_models ( check& report );

	void volumes_are_read_in_every_packing ( check& report );

	void volumes_say_what_they_hold ( check& report );

	void volumes_survive_damage ( check& report );

	void volumes_tests ( suite& into );

}