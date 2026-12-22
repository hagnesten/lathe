#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/threading/atomic/atomic.h"

namespace stock {

	template < typename type >
	struct shared {

		struct block {

			type value;
			atomic < int32_t > holders;

		};

		block* kept = nullptr;

		shared ( ) = default;

		explicit shared ( type&& value, memory_tag tag = memory_tag::GENERAL ) {

			kept = create < block > ( tag );
			kept->value = stock::move ( value );
			kept->holders.store ( 1 );

		}

		shared ( const shared& other ) : kept ( other.kept ) {

			if ( kept )
				kept->holders.add ( 1 );

		}

		shared ( shared&& other ) : kept ( other.kept ) {

			other.kept = nullptr;

		}

		~shared ( ) {

			if ( kept && kept->holders.subtract ( 1 ) == 0 )
				destroy ( kept );

		}

		shared& operator = ( shared other ) {

			stock::swap ( kept, other.kept );

			return *this;

		}

		const type* get ( ) const {

			return kept ? &kept->value : nullptr;

		}

		int32_t holders ( ) const {

			return kept ? kept->holders.load ( ) : 0;

		}

	};

}