#include "net/replication/halting/halting.h"
#include "stock/math/scalar/scalar.h"

void net::halting_note ( halting& of, int64_t tick, bool still ) {

	bool open = !of.kept.empty ( ) && of.kept.back ( ).to == 0;

	if ( still == open )
		return;

	if ( still )
		halting_take ( of, { tick, 0, static_cast < int64_t > ( static_cast < double > ( tick ) - halting_ran ( of, static_cast < double > ( tick ) ) ) } );
	else
		of.kept.back ( ).to = tick;

}

void net::halting_take ( halting& of, const halt& told ) {

	if ( !of.kept.empty ( ) && told.from <= of.kept.back ( ).from ) {

		if ( told.from == of.kept.back ( ).from )
			of.kept.back ( ) = told;

		return;

	}

	if ( !of.kept.empty ( ) && of.kept.back ( ).to == 0 )
		of.kept.back ( ).to = of.kept.back ( ).from + told.before - of.kept.back ( ).before;

	if ( of.kept.count ( ) == HALTING_KEPT )
		of.kept.remove ( 0 );

	of.kept.push ( told );

}

double net::halting_ran ( const halting& of, double tick ) {

	for ( int32_t i = of.kept.count ( ) - 1; i >= 0; i-- ) {

		const halt& one = of.kept [ i ];
		double still = tick - static_cast < double > ( one.from - 1 );

		if ( still > 0.0 )
			return tick - static_cast < double > ( one.before ) - ( one.to == 0 ? still : stock::min ( still, static_cast < double > ( one.to - one.from ) ) );

	}

	return of.kept.empty ( ) ? tick : tick - static_cast < double > ( of.kept [ 0 ].before );

}

uint32_t net::halting_write ( const halting& of, const lathe::flow& now, int64_t tick, stock::pack_writer& out ) {

	int32_t at = of.kept.count ( ) - 1;

	while ( at >= 0 && of.kept [ at ].from > tick )
		at--;

	uint32_t facts = ( now.speed != 1.0f ? HALTING_SPEED : 0u ) | ( now.paused != 0 ? HALTING_PAUSED : 0u ) | ( at >= 0 ? HALTING_HALT : 0u );

	if ( now.speed != 1.0f )
		out.f32 ( now.speed );

	if ( now.paused != 0 )
		out.varint ( now.paused );

	if ( at < 0 )
		return facts;

	const halt& last = of.kept [ at ];

	out.varint ( static_cast < uint64_t > ( tick - last.from ) );
	out.varint ( static_cast < uint64_t > ( last.to > 0 && last.to <= tick ? last.to - last.from : 0 ) );
	out.varint ( static_cast < uint64_t > ( last.before ) );

	return facts;

}

bool net::halting_read ( stock::pack_reader& in, uint32_t facts, int64_t tick, lathe::flow& now, halt& last ) {

	now = lathe::flow ( );
	last = halt ( );

	if ( ( facts & HALTING_SPEED ) != 0 )
		now.speed = in.f32 ( );

	if ( ( facts & HALTING_PAUSED ) != 0 )
		now.paused = static_cast < uint32_t > ( in.varint ( ) );

	if ( ( facts & HALTING_HALT ) == 0 )
		return !in.failed;

	uint64_t back = in.varint ( );
	uint64_t length = in.varint ( );
	uint64_t before = in.varint ( );

	if ( in.failed || tick <= 0 || back >= static_cast < uint64_t > ( tick ) || length > back || before >= static_cast < uint64_t > ( tick ) - back )
		return false;

	last.from = tick - static_cast < int64_t > ( back );
	last.to = length > 0 ? last.from + static_cast < int64_t > ( length ) : 0;
	last.before = static_cast < int64_t > ( before );

	return true;

}