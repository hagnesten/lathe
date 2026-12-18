#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/essentials/basics/basics.h"

#define STORE_BLOCK_SIZE 32736

namespace shade {

	struct slice {

		const char* letters = nullptr;
		int32_t size = 0;

	};

	struct store_block {

		store_block* next = nullptr;

	};

	struct store {

		store_block* blocks = nullptr;
		uint8_t* open = nullptr;
		int64_t left = 0;
		int64_t taken = 0;

		store ( ) = default;

		store ( const store& other ) = delete;

		store& operator = ( const store& other ) = delete;

		~store ( );

		void* take ( int64_t size );

		slice keep ( const char* letters, int32_t size );

		template < typename type >
		type* make ( ) {

			return stock::construct < type > ( take ( sizeof ( type ) ) );

		}

		template < typename type >
		type* many ( int32_t count ) {

			type* made = static_cast < type* > ( take ( static_cast < int64_t > ( sizeof ( type ) ) * count ) );

			for ( int32_t i = 0; i < count; i++ )
				stock::construct < type > ( made + i );

			return made;

		}

	};

	slice slice_of ( const char* letters );

	bool slice_same ( slice a, slice b );

	bool slice_is ( slice a, const char* b );

}