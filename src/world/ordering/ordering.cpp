#include "world/ordering/ordering.h"
#include "stock/math/scalar/scalar.h"

void world::ordering_read ( const schedule& of, const world& in, phase which, stock::list < order_row >& out ) {

	const stock::list < int32_t >& order = of.order [ static_cast < int32_t > ( which ) ];

	out.clear ( );

	if ( !of.built )
		return;

	for ( int32_t at = 0; at < order.count ( ); at++ ) {

		const system_record& one = of.systems [ order [ at ] ];
		order_row made;

		made.system = order [ at ];

		for ( int32_t before = 0; before < at; before++ ) {

			const system_record& other = of.systems [ order [ before ] ];
			int32_t had = made.waits.count ( );

			ordering_clash ( in, other, one, made.waits, order [ before ] );

			if ( made.waits.count ( ) > had )
				made.step = stock::max ( made.step, out [ before ].step + 1 );

			if ( ordering_named ( other, one ) ) {

				order_wait named;

				named.on = order [ before ];
				made.waits.push ( named );

			}

		}

		out.push ( stock::move ( made ) );

	}

}

bool world::ordering_named ( const system_record& first, const system_record& second ) {

	return first.before.has ( second.name ) || second.after.has ( first.name );

}

void world::ordering_clash ( const world& in, const system_record& first, const system_record& second, stock::list < order_wait >& out, int32_t on ) {

	stock::list < uint32_t > reads [ 2 ];
	stock::list < uint32_t > writes [ 2 ];
	stock::list < uint32_t > shared;

	schedule_touches ( in, first, reads [ 0 ], writes [ 0 ] );
	schedule_touches ( in, second, reads [ 1 ], writes [ 1 ] );
	ordering_shared ( writes [ 0 ], writes [ 1 ], shared );
	ordering_shared ( writes [ 0 ], reads [ 1 ], shared );

	int32_t written = shared.count ( );

	ordering_shared ( reads [ 0 ], writes [ 1 ], shared );

	order_wait kinds [ 2 ];

	kinds [ 0 ].why = wait_reason::WRITTEN;
	kinds [ 1 ].why = wait_reason::READ;

	for ( int32_t i = 0; i < shared.count ( ); i++ ) {

		if ( shared [ i ] < SCHEDULE_ALL ) {

			kinds [ i < written ? 0 : 1 ].types.push ( static_cast < int32_t > ( shared [ i ] ) );

			continue;

		}

		order_wait made;

		made.on = on;
		made.why = shared [ i ] == SCHEDULE_ALL ? wait_reason::ALONE : shared [ i ] == SCHEDULE_BUFFERS ? wait_reason::BUFFERS : wait_reason::OUTSIDE;
		out.push ( stock::move ( made ) );

	}

	for ( order_wait& kind : kinds ) {

		if ( kind.types.empty ( ) )
			continue;

		kind.on = on;
		out.push ( stock::move ( kind ) );

	}

}

void world::ordering_shared ( const stock::list < uint32_t >& first, const stock::list < uint32_t >& second, stock::list < uint32_t >& out ) {

	for ( uint32_t one : first )
		if ( second.has ( one ) && !out.has ( one ) )
			out.push ( one );

}

const char* world::ordering_reason ( wait_reason why ) {

	const char* words [ 6 ] = { "is named to run first", "writes what this uses", "reads what this writes", "uses stored texts and buffers too", "reaches outside the world too", "runs alone" };

	return words [ static_cast < int32_t > ( why ) ];

}