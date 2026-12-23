#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "stock/containers/list/list.h"
#include "jobs/pool/pool.h"

namespace jobs {

	struct piece {

		int64_t index = 0;
		int64_t begin = 0;
		int64_t end = 0;

	};

	template < typename body >
	struct loop_state {

		body* run = nullptr;
		int64_t count = 0;
		int64_t grain = 1;
		int64_t pieces = 0;
		stock::atomic < int64_t > next;

	};

	int64_t piece_count ( int64_t count, int64_t grain );

	piece piece_at ( int64_t count, int64_t grain, int64_t index );

	template < typename body >
	void loop_runner ( void* given ) {

		loop_state < body >* state = static_cast < loop_state < body >* > ( given );

		for ( ;; ) {

			int64_t index = state->next.add ( 1 ) - 1;

			if ( index >= state->pieces )
				return;

			piece part = piece_at ( state->count, state->grain, index );

			( *state->run ) ( part );

		}

	}

	template < typename body >
	void parallel_for ( pool& on, int64_t count, int64_t grain, body run ) {

		loop_state < body > state;
		counter done;

		state.run = &run;
		state.count = count > 0 ? count : 0;
		state.grain = grain > 0 ? grain : 1;
		state.pieces = piece_count ( state.count, state.grain );

		if ( state.pieces == 0 )
			return;

		int64_t helpers = state.pieces - 1;

		if ( helpers > on.size ( ) - 1 )
			helpers = on.size ( ) - 1;

		for ( int64_t i = 0; i < helpers; i++ )
			on.add ( loop_runner < body >, &state, &done );

		loop_runner < body > ( &state );
		on.wait ( done );

	}

	template < typename body >
	void parallel_waves ( pool& on, int32_t across, int32_t down, int32_t lag, int64_t grain, const body& run ) {

		for ( int32_t wave = 0; wave < across + lag * ( down - 1 ); wave++ ) {

			int32_t first = wave < across ? 0 : ( wave - across ) / lag + 1;
			int32_t last = wave / lag < down ? wave / lag : down - 1;

			parallel_for ( on, last - first + 1, grain, [ & ] ( const piece& part ) {

				for ( int32_t y = first + static_cast < int32_t > ( part.begin ); y < first + part.end; y++ )
					run ( wave - y * lag, y );

			} );

		}

	}

	template < typename type, typename body, typename merge >
	type parallel_reduce ( pool& on, int64_t count, int64_t grain, const type& start, body run, merge join ) {

		stock::list < type > slots;
		int64_t pieces = piece_count ( count > 0 ? count : 0, grain > 0 ? grain : 1 );

		slots.resize ( static_cast < int32_t > ( pieces ) );
		parallel_for ( on, count, grain, [ & ] ( const piece& part ) {

			slots [ static_cast < int32_t > ( part.index ) ] = run ( part );

		} );

		type total = start;

		for ( int64_t i = 0; i < pieces; i++ )
			total = join ( total, slots [ static_cast < int32_t > ( i ) ] );

		return total;

	}

}