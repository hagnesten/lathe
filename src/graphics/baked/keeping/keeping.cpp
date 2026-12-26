#include "graphics/baked/keeping/keeping.h"
#include "gpu/formats/formats.h"
#include "graphics/baked/dotting/dotting.h"
#include "stock/codecs/deflate/deflate.h"
#include "stock/codecs/inflate/inflate.h"
#include "stock/memory/bytes/bytes.h"

bool graphics::keeping_write ( const baked_light& from, stock::list < uint8_t >& out ) {

	stock::pack_writer parts;
	stock::list < uint8_t > body;
	const uint64_t mark = KEEPING_MARK;

	keeping_body ( from, parts );

	const uint32_t size = static_cast < uint32_t > ( parts.bytes.count ( ) );

	if ( parts.bytes.count ( ) > KEEPING_PARTS_MOST )
		return false;

	body.add ( reinterpret_cast < const uint8_t* > ( &size ), 4 );
	body.add ( parts.bytes.data ( ), parts.bytes.count ( ) );
	keeping_texels ( from, body );
	out.clear ( );
	out.add ( reinterpret_cast < const uint8_t* > ( &mark ), 8 );

	return stock::deflate_append ( body.data ( ), body.count ( ), out, stock::deflate_level::FAST );

}

void graphics::keeping_texels ( const baked_light& from, stock::list < uint8_t >& out ) {

	int32_t at = out.count ( );

	out.resize ( at + from.texels.count ( ) * 4 );

	for ( const stock::vector3& one : from.texels ) {

		gpu::clear_value color;

		color.real [ 0 ] = one.x;
		color.real [ 1 ] = one.y;
		color.real [ 2 ] = one.z;
		gpu::format_encode ( gpu::format::RGB9E5_FLOAT, color, out.data ( ) + at );
		at += 4;

	}

}

void graphics::keeping_body ( const baked_light& from, stock::pack_writer& out ) {

	out.u32 ( static_cast < uint32_t > ( from.width ) );
	out.u32 ( static_cast < uint32_t > ( from.height ) );
	out.f32 ( from.fine );
	out.u32 ( static_cast < uint32_t > ( from.shapes.count ( ) ) );
	out.u32 ( static_cast < uint32_t > ( from.items.count ( ) ) );
	out.u32 ( static_cast < uint32_t > ( from.corners.count ( ) ) );

	for ( const baked_shape& one : from.shapes ) {

		stock::text file ( one.file.get ( ) );

		out.u32 ( static_cast < uint32_t > ( file.size ( ) ) );
		out.raw ( file.get ( ), file.size ( ) );
		out.u32 ( static_cast < uint32_t > ( one.shape ) );
		out.u32 ( static_cast < uint32_t > ( one.base ) );
		out.u32 ( static_cast < uint32_t > ( one.vertices ) );
		out.u32 ( static_cast < uint32_t > ( one.added.count ( ) ) );
		out.u32 ( static_cast < uint32_t > ( one.indices.count ( ) ) );

		for ( int32_t added : one.added )
			out.u32 ( static_cast < uint32_t > ( added ) );

		for ( uint32_t index : one.indices )
			out.u32 ( index );

	}

	for ( const baked_item& one : from.items ) {

		out.u64 ( one.key );
		out.u32 ( static_cast < uint32_t > ( one.shape ) );
		out.u32 ( static_cast < uint32_t > ( one.first ) );

	}

	for ( uint32_t one : from.corners )
		out.u32 ( one );

	out.u32 ( static_cast < uint32_t > ( from.lamps.count ( ) ) );

	for ( uint64_t one : from.lamps )
		out.u64 ( one );

	out.u32 ( static_cast < uint32_t > ( from.pages ) );
	out.raw ( from.leaves.data ( ), from.leaves.count ( ) );

	if ( !from.grids.empty ( ) )
		keeping_dots ( from, out );

	out.finish ( );

}

void graphics::keeping_dots ( const baked_light& from, stock::pack_writer& out ) {

	out.u32 ( static_cast < uint32_t > ( from.grids.count ( ) ) );

	for ( const baked_grid& one : from.grids ) {

		out.f64 ( one.place.x );
		out.f64 ( one.place.y );
		out.f64 ( one.place.z );
		out.f32 ( one.turned.x );
		out.f32 ( one.turned.y );
		out.f32 ( one.turned.z );
		out.f32 ( one.turned.w );
		out.f32 ( one.size.x );
		out.f32 ( one.size.y );
		out.f32 ( one.size.z );

		for ( int32_t count : one.count )
			out.u32 ( static_cast < uint32_t > ( count ) );

	}

	for ( uint32_t one : from.dots )
		out.u32 ( one );

}

bool graphics::keeping_grids ( stock::pack_reader& from, kept_light& out ) {

	uint32_t grids = from.u32 ( );
	int64_t words = 0;

	if ( from.failed || grids > DOTTING_GRIDS_MOST )
		return false;

	for ( uint32_t i = 0; i < grids; i++ ) {

		baked_grid one;

		one.place.x = from.f64 ( );
		one.place.y = from.f64 ( );
		one.place.z = from.f64 ( );
		one.turned.x = from.f32 ( );
		one.turned.y = from.f32 ( );
		one.turned.z = from.f32 ( );
		one.turned.w = from.f32 ( );
		one.size.x = from.f32 ( );
		one.size.y = from.f32 ( );
		one.size.z = from.f32 ( );

		for ( int32_t& count : one.count ) {

			uint32_t read = from.u32 ( );

			if ( from.failed || read < 1 || read > DOTTING_POINTS_MOST )
				return false;

			count = static_cast < int32_t > ( read );

		}

		if ( !( one.size.x > 0.0f && one.size.y > 0.0f && one.size.z > 0.0f ) || static_cast < int64_t > ( one.count [ 0 ] ) * one.count [ 1 ] > DOTTING_POINTS_MOST || dotting_points ( one ) > DOTTING_POINTS_MOST )
			return false;

		one.first = static_cast < int32_t > ( words );
		words += dotting_points ( one ) * DOTTING_WORDS;
		out.grids.push ( one );

	}

	return keeping_numbers ( from, words, out.dots );

}

bool graphics::keeping_read ( const uint8_t* bytes, int64_t size, kept_light& out, stock::text& why ) {

	stock::list < uint8_t > body;
	uint64_t mark = 0;

	out = { };

	if ( size > 8 )
		stock::bytes_copy ( &mark, bytes, 8 );

	if ( mark == KEEPING_MARK && stock::inflate ( bytes + 8, size - 8, body ) == stock::inflate_error::NONE ) {

		uint32_t parts = 0;

		if ( body.count ( ) > 4 )
			stock::bytes_copy ( &parts, body.data ( ), 4 );

		if ( parts > 0 && parts <= KEEPING_PARTS_MOST && static_cast < int64_t > ( parts ) + 4 <= body.count ( ) ) {

			stock::pack_reader from ( body.data ( ) + 4, static_cast < int32_t > ( parts ) );
			int32_t texels = body.count ( ) - 4 - static_cast < int32_t > ( parts );

			if ( keeping_parts ( from, out ) && from.left_bytes ( ) == 0 && static_cast < int64_t > ( out.width ) * out.height * 4 == texels && keeping_sound ( out ) ) {

				out.texels.add ( body.data ( ) + 4 + parts, texels );

				return true;

			}

		}

	}

	out = { };
	why = "the baked light is damaged";

	return false;

}

bool graphics::keeping_parts ( stock::pack_reader& from, kept_light& out ) {

	out.width = static_cast < int32_t > ( from.u32 ( ) );
	out.height = static_cast < int32_t > ( from.u32 ( ) );
	out.fine = from.f32 ( );

	uint32_t shapes = from.u32 ( );
	uint32_t items = from.u32 ( );
	uint32_t corners = from.u32 ( );

	if ( from.failed || out.width < 1 || out.height < 1 || out.width > KEEPING_WIDEST || out.height > KEEPING_WIDEST * BAKING_PAGES_MOST || shapes > KEEPING_COUNT_MOST || items > KEEPING_COUNT_MOST )
		return false;

	for ( uint32_t i = 0; i < shapes; i++ ) {

		baked_shape one;

		if ( !keeping_shape ( from, one ) )
			return false;

		out.shapes.push ( stock::move ( one ) );

	}

	if ( static_cast < int64_t > ( items ) * 16 > from.left_bytes ( ) )
		return false;

	for ( uint32_t i = 0; i < items; i++ ) {

		baked_item one;

		one.key = from.u64 ( );
		one.shape = static_cast < int32_t > ( from.u32 ( ) );
		one.first = static_cast < int32_t > ( from.u32 ( ) );
		out.items.push ( one );

	}

	if ( !keeping_numbers ( from, corners, out.corners ) )
		return false;

	uint32_t lamps = from.left_bytes ( ) > 0 ? from.u32 ( ) : 0;

	if ( from.failed || static_cast < int64_t > ( lamps ) * 8 > from.left_bytes ( ) )
		return false;

	for ( uint32_t i = 0; i < lamps; i++ )
		out.lamps.push ( from.u64 ( ) );

	out.leaves.resize ( out.corners.count ( ) );

	if ( from.left_bytes ( ) == 0 ) {

		for ( uint8_t& one : out.leaves )
			one = 0;

		return !from.failed && out.height <= KEEPING_WIDEST;

	}

	uint32_t pages = from.u32 ( );

	if ( from.failed || pages < 1 || pages > BAKING_PAGES_MOST || out.height % pages != 0 || out.height / pages > KEEPING_WIDEST || out.leaves.count ( ) > from.left_bytes ( ) )
		return false;

	out.pages = static_cast < int32_t > ( pages );
	from.raw ( out.leaves.data ( ), out.leaves.count ( ) );

	return !from.failed && ( from.left_bytes ( ) == 0 || keeping_grids ( from, out ) );

}

bool graphics::keeping_shape ( stock::pack_reader& from, baked_shape& out ) {

	uint32_t length = from.u32 ( );
	stock::list < char > name;
	stock::list < uint32_t > added;

	if ( from.failed || length > KEEPING_NAME_MOST || static_cast < int64_t > ( length ) > from.left_bytes ( ) )
		return false;

	name.resize ( static_cast < int32_t > ( length ) + 1 );
	from.raw ( name.data ( ), static_cast < int32_t > ( length ) );
	name [ static_cast < int32_t > ( length ) ] = 0;
	out.file = stock::name ( name.data ( ) );

	uint32_t shape = from.u32 ( );

	out.base = static_cast < int32_t > ( from.u32 ( ) );
	out.vertices = static_cast < int32_t > ( from.u32 ( ) );

	uint32_t more = from.u32 ( );
	uint32_t indices = from.u32 ( );

	if ( from.failed || shape >= SOLIDS_COUNT || !keeping_numbers ( from, more, added ) || !keeping_numbers ( from, indices, out.indices ) )
		return false;

	out.shape = static_cast < solid > ( shape );

	for ( uint32_t one : added )
		out.added.push ( static_cast < int32_t > ( one ) );

	return true;

}

bool graphics::keeping_numbers ( stock::pack_reader& from, int64_t count, stock::list < uint32_t >& out ) {

	if ( from.failed || count * 4 > from.left_bytes ( ) )
		return false;

	out.resize ( static_cast < int32_t > ( count ) );

	for ( uint32_t& one : out )
		one = from.u32 ( );

	return !from.failed;

}

bool graphics::keeping_sound ( const kept_light& made ) {

	for ( uint8_t one : made.leaves )
		if ( one >= made.pages )
			return false;

	for ( const baked_shape& one : made.shapes ) {

		if ( one.vertices < 0 || one.vertices > KEEPING_COUNT_MOST || one.base < 0 || one.indices.count ( ) % 3 != 0 )
			return false;

		for ( int32_t added : one.added )
			if ( added < 0 || added >= one.vertices )
				return false;

		for ( uint32_t index : one.indices )
			if ( index >= static_cast < uint32_t > ( one.vertices + one.added.count ( ) ) )
				return false;

	}

	for ( const baked_item& one : made.items ) {

		if ( one.shape < 0 || one.shape >= made.shapes.count ( ) || one.first < 0 )
			return false;

		const baked_shape& shape = made.shapes [ one.shape ];

		if ( static_cast < int64_t > ( one.first ) + shape.vertices + shape.added.count ( ) > made.corners.count ( ) )
			return false;

	}

	return true;

}