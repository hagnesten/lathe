#pragma once

#include "tests/suite/suite.h"
#include "code/loader/host/host.h"

#define CODED_TESTS_FRAMES 2400
#define CODED_TESTS_SIDE 0.70710678

namespace tests {

	struct square_block {

		float pitch = 480.0f;
		float phase = 0.0f;

		void run ( lathe::sound_span& span );

	};

	struct blip_block {

		int32_t left = 128;

		void run ( lathe::sound_span& span );

	};

	struct dim_block {

		float amount = 0.5f;
		float unused = 0.0f;

		void run ( lathe::sound_span& span );

	};

	template < typename type >
	void block_glue ( void* self, lathe::sound_span& span ) {

		static_cast < type* > ( self )->run ( span );

	}

	void block_flat ( void* self, lathe::sound_span& span );

	template < typename type >
	code::module_block block_of ( const char* name ) {

		code::module_block made;
		type usual;

		made.name = stock::text ( name );
		made.defaults.add ( reinterpret_cast < const uint8_t* > ( &usual ), sizeof ( type ) );
		made.run = block_glue < type >;

		return made;

	}

	void coded_all ( stock::list < code::module_block >& into );

	void coded_blocks_play_as_sounds ( check& report );

	void coded_blocks_run_on_a_bus ( check& report );

	void coded_blocks_play_on_through_new_code ( check& report );

	void coded_blocks_are_read_from_code ( check& report );

	void coded_blocks_build_with_the_game ( check& report );

	void coded_tests ( suite& into );

}