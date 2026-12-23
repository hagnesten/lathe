#include "net/sessions/causes/causes.h"

net::cause* net::causes_add ( cause_log& of, cause_kind kind, int32_t slot ) {

	if ( !of.on )
		return nullptr;

	of.now.push ( cause ( ) );
	of.now.back ( ).kind = kind;
	of.now.back ( ).slot = slot;

	return &of.now.back ( );

}

void net::causes_end ( cause_log& of, int64_t tick ) {

	if ( !of.on )
		return;

	of.kept.push ( { tick, stock::move ( of.now ) } );
	of.now = stock::list < cause > ( );

}

const lathe::input* net::causes_before ( const stock::list < cause_tick >& of, int32_t at, int32_t count, int32_t slot ) {

	for ( int32_t t = at; t >= 0; t-- ) {

		const stock::list < cause >& causes = of [ t ].causes;

		for ( int32_t i = ( t == at ? count : causes.count ( ) ) - 1; i >= 0; i-- )
			if ( causes [ i ].slot == slot && causes [ i ].kind == cause_kind::INPUT )
				return &causes [ i ].command.given;

	}

	return nullptr;

}

void net::causes_write ( const stock::list < cause_tick >& of, stock::list < uint8_t >& out ) {

	stock::pack_writer made;

	made.varint ( static_cast < uint64_t > ( of.count ( ) ) );

	for ( int32_t t = 0; t < of.count ( ); t++ ) {

		const cause_tick& now = of [ t ];

		made.varint ( static_cast < uint64_t > ( now.tick ) );
		made.varint ( static_cast < uint64_t > ( now.causes.count ( ) ) );

		for ( int32_t i = 0; i < now.causes.count ( ); i++ ) {

			const cause& one = now.causes [ i ];

			made.bits ( static_cast < uint32_t > ( one.kind ), CAUSES_KIND_BITS );
			made.varint ( static_cast < uint64_t > ( one.slot ) );

			if ( one.kind == cause_kind::SAT ) {

				made.flag ( one.host );

			} else if ( one.kind == cause_kind::INPUT ) {

				made.varint ( static_cast < uint64_t > ( one.command.tick - now.tick ) );
				made.signed_varint ( one.command.jumped );
				inputs_pack ( made, one.command.given, causes_before ( of, t, i, one.slot ) );
				made.varint ( static_cast < uint64_t > ( one.command.tick - one.command.view_tick ) );
				made.u16 ( one.command.view_fraction );

			} else if ( one.kind == cause_kind::LATE ) {

				made.varint ( static_cast < uint64_t > ( one.command.tick - one.command.jumped ) );
				inputs_pack ( made, one.command.given, nullptr );
				made.varint ( static_cast < uint64_t > ( stock::max ( one.command.view_tick, 0ll ) ) );
				made.u16 ( one.command.view_fraction );

			} else if ( one.kind == cause_kind::REQUEST || one.kind == cause_kind::LENT ) {

				made.varint ( static_cast < uint64_t > ( one.bytes.count ( ) ) );
				made.raw ( one.bytes.data ( ), one.bytes.count ( ) );

			}

		}

	}

	made.finish ( );
	out = stock::move ( made.bytes );

}

bool net::causes_read ( const stock::list < uint8_t >& bytes, stock::list < cause_tick >& out ) {

	stock::pack_reader in ( bytes.data ( ), bytes.count ( ) );
	uint64_t ticks = in.varint ( );

	out.clear ( );

	if ( in.failed || ticks > CAUSES_TICKS_MOST )
		return false;

	for ( uint64_t t = 0; t < ticks; t++ ) {

		uint64_t tick = in.varint ( );
		uint64_t count = in.varint ( );

		if ( in.failed || tick == 0 || tick > CAUSES_TICK_MOST || count > CAUSES_EACH_MOST )
			return false;

		if ( !out.empty ( ) && static_cast < int64_t > ( tick ) != out.back ( ).tick + 1 )
			return false;

		out.push ( { static_cast < int64_t > ( tick ), { } } );

		for ( uint64_t i = 0; i < count; i++ )
			if ( !causes_take ( in, out ) )
				return false;

	}

	return !in.failed;

}

bool net::causes_take ( stock::pack_reader& in, stock::list < cause_tick >& out ) {

	cause_tick& now = out.back ( );
	uint32_t kind = in.bits ( CAUSES_KIND_BITS );
	uint64_t slot = in.varint ( );
	cause one;

	if ( in.failed || kind > static_cast < uint32_t > ( cause_kind::LATE ) || slot > CAUSES_SLOT_MOST )
		return false;

	one.kind = static_cast < cause_kind > ( kind );
	one.slot = static_cast < int32_t > ( slot );

	if ( one.kind == cause_kind::SAT ) {

		one.host = in.flag ( );

	} else if ( one.kind == cause_kind::INPUT ) {

		uint64_t ahead = in.varint ( );
		int64_t jumped = in.signed_varint ( );
		int64_t tick = now.tick + static_cast < int64_t > ( ahead );

		if ( in.failed || ahead > INPUTS_RING / 2 || !inputs_serial_fits ( tick, jumped ) || !inputs_unpack ( in, causes_before ( out, out.count ( ) - 1, now.causes.count ( ), one.slot ), one.command.given ) )
			return false;

		uint64_t back = in.varint ( );

		if ( back > INPUTS_VIEW_MOST )
			return false;

		one.command.tick = tick;
		one.command.jumped = jumped;
		one.command.view_tick = one.command.tick - static_cast < int64_t > ( back );
		one.command.view_fraction = in.u16 ( );
		one.command.used = true;

	} else if ( one.kind == cause_kind::LATE ) {

		uint64_t serial = in.varint ( );

		if ( serial > static_cast < uint64_t > ( INPUTS_TICK_MOST ) || !inputs_unpack ( in, nullptr, one.command.given ) )
			return false;

		uint64_t seen = in.varint ( );

		if ( seen > static_cast < uint64_t > ( INPUTS_TICK_MOST ) )
			return false;

		one.command.tick = static_cast < int64_t > ( serial );
		one.command.view_tick = static_cast < int64_t > ( seen );
		one.command.view_fraction = in.u16 ( );

	} else if ( one.kind == cause_kind::REQUEST || one.kind == cause_kind::LENT ) {

		uint64_t size = in.varint ( );

		if ( in.failed || size == 0 || size > static_cast < uint64_t > ( in.left_bytes ( ) ) )
			return false;

		one.bytes.resize ( static_cast < int32_t > ( size ) );
		in.raw ( one.bytes.data ( ), one.bytes.count ( ) );

	}

	now.causes.push ( stock::move ( one ) );

	return !in.failed;

}