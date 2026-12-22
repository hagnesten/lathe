#include "world/reels/reels.h"
#include "stock/codecs/deflate/deflate.h"
#include "stock/codecs/inflate/inflate.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/math/scalar/scalar.h"

void world::reel_start ( reel& of, const char* name, const world& from ) {

	of = reel ( );
	of.name = stock::text ( name );
	binary_write_types ( from, of.types );

}

bool world::reel_add ( reel& of, const world& from, int64_t tick, const stock::list < uint8_t >& beside ) {

	if ( !reel_cut ( of, tick ) )
		return false;

	reel_state now;

	binary_write_state ( from, now.bytes, &now.parts );
	now.bytes.add ( beside.data ( ), beside.count ( ) );
	now.parts.push ( { REELS_BESIDE, now.bytes.count ( ) } );

	if ( now.bytes.count ( ) > REELS_STATE_MOST || now.parts.count ( ) > REELS_PARTS_MOST )
		return false;

	if ( of.stretches.empty ( ) || of.stretches.back ( ).ticks.count ( ) == REELS_STRETCH ) {

		of.stretches.push ( reel_stretch ( ) );
		of.last = reel_state ( );

	}

	reel_stretch& into = of.stretches.back ( );
	stock::pack_writer step;

	reel_step_write ( of.last, now, step );
	into.steps.add ( step.bytes.data ( ), step.bytes.count ( ) );
	into.size = into.steps.count ( );
	into.ticks.push ( tick );
	of.last = stock::move ( now );

	return into.ticks.count ( ) < REELS_STRETCH || reel_pack ( into );

}

bool world::reel_cut ( reel& of, int64_t tick ) {

	int32_t kept = reel_find ( of, tick - 1 ) + 1;

	if ( kept == reel_count ( of ) )
		return true;

	int32_t whole = kept / REELS_STRETCH;
	int32_t steps = kept % REELS_STRETCH;
	reel_view view;

	if ( steps > 0 && !reel_seek ( of, view, kept - 1 ) )
		return false;

	while ( of.stretches.count ( ) > whole + ( steps > 0 ? 1 : 0 ) )
		of.stretches.pop ( );

	of.last = stock::move ( view.state );

	if ( steps == 0 )
		return true;

	reel_stretch& open = of.stretches.back ( );

	open.ticks.resize ( steps );
	open.steps = stock::move ( view.steps );
	open.steps.resize ( view.at );
	open.size = view.at;
	open.packed = false;

	return true;

}

void world::reel_forget ( reel& of, reel_view& view, int64_t tick ) {

	while ( of.stretches.count ( ) > 1 && of.stretches [ 0 ].ticks.back ( ) < tick ) {

		of.stretches.remove ( 0 );

		if ( view.stretch == 0 )
			view = reel_view ( );
		else if ( view.stretch > 0 )
			view.stretch--;

	}

}

int32_t world::reel_count ( const reel& of ) {

	return of.stretches.empty ( ) ? 0 : ( of.stretches.count ( ) - 1 ) * REELS_STRETCH + of.stretches.back ( ).ticks.count ( );

}

int64_t world::reel_tick ( const reel& of, int32_t index ) {

	return of.stretches [ index / REELS_STRETCH ].ticks [ index % REELS_STRETCH ];

}

int32_t world::reel_find ( const reel& of, int64_t tick ) {

	int32_t from = 0;
	int32_t to = reel_count ( of );

	while ( from < to ) {

		int32_t middle = from + ( to - from ) / 2;

		if ( reel_tick ( of, middle ) <= tick )
			from = middle + 1;
		else
			to = middle;

	}

	return from - 1;

}

bool world::reel_seek ( const reel& of, reel_view& view, int32_t index ) {

	if ( index < 0 || index >= reel_count ( of ) )
		return false;

	int32_t stretch = index / REELS_STRETCH;
	int32_t step = index % REELS_STRETCH;

	if ( view.stretch != stretch || view.step > step ) {

		const reel_stretch& from = of.stretches [ stretch ];

		view = reel_view ( );

		if ( !from.packed )
			view.steps = from.steps;
		else if ( stock::inflate ( from.steps.data ( ), from.steps.count ( ), view.steps, from.size ) != stock::inflate_error::NONE || view.steps.count ( ) != from.size )
			return false;

		view.stretch = stretch;

	}

	while ( view.step < step ) {

		stock::pack_reader reader ( view.steps.data ( ) + view.at, view.steps.count ( ) - view.at );
		reel_state next;

		if ( !reel_step_read ( reader, view.state, next ) ) {

			view = reel_view ( );

			return false;

		}

		view.at += reader.at;
		view.step++;
		view.state = stock::move ( next );

	}

	return true;

}

void world::reel_world ( const reel& of, const reel_view& view, stock::list < uint8_t >& out ) {

	int32_t beside = 0;

	reel_part ( view.state, view.state.parts.count ( ) - 1, beside );
	out = of.types;
	out.add ( view.state.bytes.data ( ), view.state.bytes.count ( ) - beside );

}

void world::reel_beside ( const reel_view& view, stock::list < uint8_t >& out ) {

	int32_t size = 0;
	const uint8_t* bytes = reel_part ( view.state, view.state.parts.count ( ) - 1, size );

	out.clear ( );
	out.add ( bytes, size );

}

bool world::reel_pack ( reel_stretch& one ) {

	stock::list < uint8_t > packed;

	if ( !stock::deflate ( one.steps.data ( ), one.steps.count ( ), packed, stock::deflate_level::FAST ) )
		return false;

	one.steps = stock::move ( packed );
	one.packed = true;

	return true;

}

void world::reel_stretch_put ( const reel_stretch& one, stock::list < uint8_t >& out ) {

	reel_stretch open;

	if ( !one.packed ) {

		open = one;
		reel_pack ( open );

	}

	const reel_stretch& packed = one.packed ? one : open;

	binary_put_u32 ( out, static_cast < uint32_t > ( one.ticks.count ( ) ) );

	for ( int64_t tick : one.ticks )
		binary_put_u64 ( out, static_cast < uint64_t > ( tick ) );

	binary_put_u32 ( out, static_cast < uint32_t > ( packed.size ) );
	binary_put_u32 ( out, static_cast < uint32_t > ( packed.steps.count ( ) ) );
	binary_put ( out, packed.steps.data ( ), packed.steps.count ( ) );

}

bool world::reel_stretch_take ( binary_reader& reader, reel_stretch& out ) {

	uint32_t ticks = binary_take_u32 ( reader );
	int64_t before = -1;

	out = reel_stretch ( );

	if ( !reader.fine || ticks == 0 || ticks > REELS_STRETCH )
		return false;

	for ( uint32_t t = 0; t < ticks; t++ ) {

		int64_t tick = static_cast < int64_t > ( binary_take_u64 ( reader ) );

		if ( !reader.fine || tick <= before )
			return false;

		out.ticks.push ( tick );
		before = tick;

	}

	uint32_t size = binary_take_u32 ( reader );
	uint32_t packed = binary_take_u32 ( reader );

	if ( !reader.fine || size > INFLATE_OUT_MOST || reader.at + packed > reader.size )
		return false;

	out.steps.add ( reader.bytes + reader.at, static_cast < int32_t > ( packed ) );
	out.size = static_cast < int32_t > ( size );
	out.packed = true;
	reader.at += packed;

	return true;

}

bool world::reel_follow ( reel& of, reel_stretch& next ) {

	if ( !of.stretches.empty ( ) && ( of.stretches.back ( ).ticks.count ( ) < REELS_STRETCH || next.ticks [ 0 ] <= of.stretches.back ( ).ticks.back ( ) ) )
		return false;

	of.stretches.push ( stock::move ( next ) );

	return true;

}

void world::reel_put ( const reel& of, stock::list < uint8_t >& out ) {

	binary_put_text ( out, of.name );
	binary_put_u32 ( out, static_cast < uint32_t > ( of.types.count ( ) ) );
	binary_put ( out, of.types.data ( ), of.types.count ( ) );
	binary_put_u32 ( out, static_cast < uint32_t > ( of.stretches.count ( ) ) );

	for ( const reel_stretch& one : of.stretches )
		reel_stretch_put ( one, out );

}

bool world::reel_take ( binary_reader& reader, reel& out ) {

	out = reel ( );
	out.name = binary_take_text ( reader );

	uint32_t types = binary_take_u32 ( reader );

	if ( !reader.fine || reader.at + types > reader.size )
		return false;

	out.types.add ( reader.bytes + reader.at, static_cast < int32_t > ( types ) );
	reader.at += types;

	uint32_t stretches = binary_take_u32 ( reader );

	for ( uint32_t s = 0; s < stretches; s++ ) {

		reel_stretch made;

		if ( !reel_stretch_take ( reader, made ) || !reel_follow ( out, made ) )
			return false;

	}

	return reader.fine;

}

void world::reel_step_write ( const reel_state& old, const reel_state& now, stock::pack_writer& out ) {

	stock::list < int32_t > sources;
	bool same = old.parts.count ( ) == now.parts.count ( );

	for ( int32_t i = 0; i < now.parts.count ( ); i++ ) {

		int32_t guess = sources.empty ( ) ? 0 : sources.back ( ) + 1;

		sources.push ( reel_source ( old, now.parts [ i ].key, guess ) );
		same = same && sources.back ( ) == i;

	}

	out.varint ( static_cast < uint64_t > ( now.parts.count ( ) ) );
	out.u8 ( same ? 1 : 0 );

	if ( !same )
		for ( int32_t source : sources )
			out.varint ( static_cast < uint64_t > ( source + 1 ) );

	int32_t unchanged = 0;

	for ( int32_t i = 0; i < now.parts.count ( ); i++ ) {

		int32_t old_size = 0;
		int32_t size = 0;
		const uint8_t* was = reel_part ( old, sources [ i ], old_size );
		const uint8_t* is = reel_part ( now, i, size );

		if ( old_size == size && ( size == 0 || stock::bytes_equal ( was, is, size ) ) ) {

			unchanged++;

			continue;

		}

		out.varint ( static_cast < uint64_t > ( unchanged ) );
		out.varint ( static_cast < uint64_t > ( size ) );
		reel_part_write ( was, old_size, is, size, out );
		unchanged = 0;

	}

	out.varint ( static_cast < uint64_t > ( unchanged ) );

}

bool world::reel_step_read ( stock::pack_reader& in, const reel_state& old, reel_state& out ) {

	uint64_t count = in.varint ( );
	bool same = in.u8 ( ) == 1;
	stock::list < int32_t > sources;

	if ( in.failed || count == 0 || count > REELS_PARTS_MOST || ( same && count != static_cast < uint64_t > ( old.parts.count ( ) ) ) )
		return false;

	for ( uint64_t i = 0; i < count && !in.failed; i++ ) {

		uint64_t source = same ? i + 1 : in.varint ( );

		if ( source > static_cast < uint64_t > ( old.parts.count ( ) ) )
			return false;

		sources.push ( static_cast < int32_t > ( source ) - 1 );

	}

	uint64_t at = 0;

	while ( !in.failed ) {

		uint64_t unchanged = in.varint ( );

		if ( in.failed || unchanged > count - at )
			return false;

		for ( uint64_t i = 0; i < unchanged; i++, at++ ) {

			int32_t size = 0;
			const uint8_t* was = reel_part ( old, sources [ static_cast < int32_t > ( at ) ], size );

			if ( size > REELS_STATE_MOST - out.bytes.count ( ) )
				return false;

			out.bytes.add ( was, size );
			out.parts.push ( { 0, out.bytes.count ( ) } );

		}

		if ( at == count )
			return true;

		uint64_t size = in.varint ( );
		int32_t old_size = 0;
		const uint8_t* was = reel_part ( old, sources [ static_cast < int32_t > ( at ) ], old_size );

		if ( in.failed || size > static_cast < uint64_t > ( REELS_STATE_MOST - out.bytes.count ( ) ) || !reel_part_read ( in, was, old_size, static_cast < int32_t > ( size ), out.bytes ) )
			return false;

		out.parts.push ( { 0, out.bytes.count ( ) } );
		at++;

	}

	return false;

}

void world::reel_part_write ( const uint8_t* old, int32_t old_size, const uint8_t* now, int32_t size, stock::pack_writer& out ) {

	int32_t shared = stock::min ( old_size, size );
	int32_t at = 0;

	while ( at < size ) {

		int32_t from = at;

		while ( at < shared && old [ at ] == now [ at ] )
			at++;

		int32_t kept = at - from;
		int32_t alike = 0;

		from = at;

		while ( at < size && alike < REELS_GAP ) {

			alike = at < shared && old [ at ] == now [ at ] ? alike + 1 : 0;
			at++;

		}

		if ( alike == REELS_GAP )
			at -= REELS_GAP;

		out.varint ( static_cast < uint64_t > ( kept ) );
		out.varint ( static_cast < uint64_t > ( at - from ) );
		out.raw ( now + from, at - from );

	}

}

bool world::reel_part_read ( stock::pack_reader& in, const uint8_t* old, int32_t old_size, int32_t size, stock::list < uint8_t >& out ) {

	int32_t at = 0;

	while ( at < size ) {

		uint64_t kept = in.varint ( );
		uint64_t fresh = in.varint ( );
		uint64_t left = static_cast < uint64_t > ( size - at );

		if ( in.failed || kept > left || fresh > left - kept || kept + fresh == 0 || ( kept > 0 && at + static_cast < int64_t > ( kept ) > old_size ) || fresh > static_cast < uint64_t > ( in.left_bytes ( ) ) )
			return false;

		if ( kept > 0 )
			out.add ( old + at, static_cast < int32_t > ( kept ) );

		out.add ( in.bytes + in.at, static_cast < int32_t > ( fresh ) );
		in.skip ( static_cast < int32_t > ( fresh ) );
		at += static_cast < int32_t > ( kept + fresh );

	}

	return true;

}

const uint8_t* world::reel_part ( const reel_state& of, int32_t index, int32_t& size ) {

	size = 0;

	if ( index < 0 || index >= of.parts.count ( ) )
		return nullptr;

	int32_t from = index > 0 ? of.parts [ index - 1 ].end : 0;

	size = of.parts [ index ].end - from;

	return of.bytes.data ( ) + from;

}

int32_t world::reel_source ( const reel_state& old, uint64_t key, int32_t guess ) {

	if ( guess < old.parts.count ( ) && old.parts [ guess ].key == key )
		return guess;

	for ( int32_t i = 0; i < old.parts.count ( ); i++ )
		if ( old.parts [ i ].key == key )
			return i;

	return -1;

}