#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/threading/atomic/atomic.h"
#include "stock/containers/list/list.h"
#include "jobs/pool/pool.h"

#define GANG_MOST 8
#define GANG_SPINS 2000

namespace jobs {

	struct gang_stage {

		int32_t blocks = 0;
		stock::atomic < int32_t > claimed;
		stock::atomic < int32_t > finished;

	};

	struct gang {

		stock::list < gang_stage > stages;
		stock::atomic < int32_t > joined;

	};

	template < typename body >
	struct gang_state {

		gang* of = nullptr;
		body* run = nullptr;

	};

	void gang_clear ( gang& of );

	void gang_add ( gang& to, int32_t count, int32_t grain );

	int32_t gang_size ( const gang& of, const pool* on );

	void gang_wait ( const gang_stage& stage );

	template < typename body >
	void gang_work ( void* given ) {

		gang_state < body >* state = static_cast < gang_state < body >* > ( given );
		int32_t who = state->of->joined.add ( 1 ) - 1;

		for ( int32_t s = 0; s < state->of->stages.count ( ); s++ ) {

			gang_stage& stage = state->of->stages [ s ];

			while ( stage.claimed.load_relaxed ( ) < stage.blocks ) {

				int32_t block = stage.claimed.add ( 1 ) - 1;

				if ( block >= stage.blocks )
					break;

				( *state->run ) ( s, block, who );
				stage.finished.add ( 1 );

			}

			gang_wait ( stage );

		}

	}

	template < typename body >
	void gang_run ( gang& of, pool* on, body run ) {

		int32_t size = gang_size ( of, on );

		if ( size == 1 ) {

			for ( int32_t s = 0; s < of.stages.count ( ); s++ )
				for ( int32_t block = 0; block < of.stages [ s ].blocks; block++ )
					run ( s, block, 0 );

			return;

		}

		gang_state < body > state;
		counter done;

		state.of = &of;
		state.run = &run;
		of.joined.store ( 0 );

		for ( int32_t i = 1; i < size; i++ )
			on->add ( gang_work < body >, &state, &done );

		gang_work < body > ( &state );
		on->wait ( done );

	}

}