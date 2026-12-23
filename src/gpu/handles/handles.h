#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"

#define HANDLES_INDEX_BITS 20
#define HANDLES_INDEX_MASK 0xFFFFFu
#define HANDLES_GENERATION_MOST 0xFFFu

namespace gpu {

	struct device {

		uint32_t value = 0;

	};

	struct buffer {

		uint32_t value = 0;

	};

	struct texture {

		uint32_t value = 0;

	};

	struct view {

		uint32_t value = 0;

	};

	struct sampler {

		uint32_t value = 0;

	};

	struct ray_mesh {

		uint32_t value = 0;

	};

	struct ray_scene {

		uint32_t value = 0;

	};

	struct commands {

		uint32_t value = 0;

	};

	template < typename record >
	struct slots {

		stock::list < record > records;
		stock::list < uint32_t > generations;
		stock::list < uint32_t > free;
		int32_t live = 0;

		uint32_t add ( const record& made ) {

			uint32_t index = 0;

			if ( !free.empty ( ) ) {

				index = free.back ( );
				free.pop ( );
				records [ static_cast < int32_t > ( index ) ] = made;

			} else {

				if ( records.count ( ) > static_cast < int32_t > ( HANDLES_INDEX_MASK ) )
					return 0;

				index = static_cast < uint32_t > ( records.count ( ) );
				records.push ( made );
				generations.push ( 1 );

			}

			live++;

			return ( generations [ static_cast < int32_t > ( index ) ] << HANDLES_INDEX_BITS ) | index;

		}

		record* find ( uint32_t value ) {

			uint32_t index = value & HANDLES_INDEX_MASK;
			uint32_t generation = value >> HANDLES_INDEX_BITS;

			if ( value == 0 || index >= static_cast < uint32_t > ( records.count ( ) ) || generations [ static_cast < int32_t > ( index ) ] != generation )
				return nullptr;

			return &records [ static_cast < int32_t > ( index ) ];

		}

		bool remove ( uint32_t value ) {

			if ( !find ( value ) )
				return false;

			int32_t index = static_cast < int32_t > ( value & HANDLES_INDEX_MASK );

			generations [ index ] = generations [ index ] % HANDLES_GENERATION_MOST + 1;
			records [ index ] = record ( );
			free.push ( static_cast < uint32_t > ( index ) );
			live--;

			return true;

		}

		template < typename visit >
		void each ( visit run ) {

			for ( int32_t i = 0; i < records.count ( ); i++ )
				if ( free.find ( static_cast < uint32_t > ( i ) ) < 0 )
					run ( ( generations [ i ] << HANDLES_INDEX_BITS ) | static_cast < uint32_t > ( i ), records [ i ] );

		}

	};

}