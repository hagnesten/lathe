#pragma once

#include "stock/essentials/integers/integers.h"

#define LOCKS_FOREVER -1

namespace os {

	struct lock {

		void* state = nullptr;

		void take ( );

		bool try_take ( );

		void give ( );

	};

	struct lock_hold {

		lock& held;

		explicit lock_hold ( lock& which ) : held ( which ) {

			held.take ( );

		}

		~lock_hold ( ) {

			held.give ( );

		}

		lock_hold ( const lock_hold& ) = delete;

		lock_hold& operator = ( const lock_hold& ) = delete;

	};

	struct shared_lock {

		void* state = nullptr;

		void take ( );

		bool try_take ( );

		void give ( );

		void take_shared ( );

		bool try_take_shared ( );

		void give_shared ( );

	};

	struct write_hold {

		shared_lock& held;

		explicit write_hold ( shared_lock& which ) : held ( which ) {

			held.take ( );

		}

		~write_hold ( ) {

			held.give ( );

		}

		write_hold ( const write_hold& ) = delete;

		write_hold& operator = ( const write_hold& ) = delete;

	};

	struct read_hold {

		shared_lock& held;

		explicit read_hold ( shared_lock& which ) : held ( which ) {

			held.take_shared ( );

		}

		~read_hold ( ) {

			held.give_shared ( );

		}

		read_hold ( const read_hold& ) = delete;

		read_hold& operator = ( const read_hold& ) = delete;

	};

	struct signal {

		void* state = nullptr;

		bool wait ( lock& held, int64_t nanoseconds = LOCKS_FOREVER );

		void wake_one ( );

		void wake_all ( );

	};

}