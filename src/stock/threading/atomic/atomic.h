#pragma once

#include "stock/essentials/integers/integers.h"

#define SPIN_TRIES 256

namespace stock {

	inline void cpu_rest ( ) {

#if defined ( __x86_64__ )
		__builtin_ia32_pause ( );
#else
		__asm__ volatile ( "yield" );
#endif

	}

	template < typename type >
	struct atomic {

		type held = type ( );

		type load ( ) const {

			return __atomic_load_n ( &held, __ATOMIC_SEQ_CST );

		}

		void store ( type value ) {

			__atomic_store_n ( &held, value, __ATOMIC_SEQ_CST );

		}

		type exchange ( type value ) {

			return __atomic_exchange_n ( &held, value, __ATOMIC_SEQ_CST );

		}

		bool swap_if ( type& expected, type wanted ) {

			return __atomic_compare_exchange_n ( &held, &expected, wanted, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST );

		}

		type add ( type amount ) {

			return __atomic_add_fetch ( &held, amount, __ATOMIC_SEQ_CST );

		}

		type subtract ( type amount ) {

			return __atomic_sub_fetch ( &held, amount, __ATOMIC_SEQ_CST );

		}

		type bits_set ( type bits ) {

			return __atomic_fetch_or ( &held, bits, __ATOMIC_SEQ_CST );

		}

		type bits_clear ( type bits ) {

			return __atomic_fetch_and ( &held, static_cast < type > ( ~bits ), __ATOMIC_SEQ_CST );

		}

		type load_relaxed ( ) const {

			return __atomic_load_n ( &held, __ATOMIC_RELAXED );

		}

		void store_relaxed ( type value ) {

			__atomic_store_n ( &held, value, __ATOMIC_RELAXED );

		}

		type load_acquire ( ) const {

			return __atomic_load_n ( &held, __ATOMIC_ACQUIRE );

		}

		void store_release ( type value ) {

			__atomic_store_n ( &held, value, __ATOMIC_RELEASE );

		}

	};

	bool spin_pause ( int32_t& tries );

	struct spin {

		atomic < int32_t > taken;

		void lock ( ) {

			int32_t tries = 0;

			for ( ;; ) {

				int32_t open = 0;

				if ( taken.swap_if ( open, 1 ) )
					return;

				while ( taken.load ( ) != 0 )
					spin_pause ( tries );

			}

		}

		bool try_lock ( ) {

			int32_t open = 0;

			return taken.swap_if ( open, 1 );

		}

		void unlock ( ) {

			taken.store ( 0 );

		}

	};

	struct spin_hold {

		spin& held;

		explicit spin_hold ( spin& which ) : held ( which ) {

			held.lock ( );

		}

		~spin_hold ( ) {

			held.unlock ( );

		}

		spin_hold ( const spin_hold& ) = delete;

		spin_hold& operator = ( const spin_hold& ) = delete;

	};

}