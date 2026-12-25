#include "stock/formats/hdf/hdf.h"
#include "stock/codecs/inflate/inflate.h"
#include "stock/containers/sorting/sorting.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"

uint64_t stock::hdf_cursor::take ( int32_t width ) {

	uint64_t value = 0;

	if ( bad || width < 0 || width > 8 || end - at < width ) {

		bad = true;
		return 0;

	}

	for ( int32_t i = 0; i < width; i++ )
		value |= static_cast < uint64_t > ( bytes [ at + i ] ) << ( i * 8 );

	at += width;

	return value;

}

void stock::hdf_cursor::skip ( int64_t amount ) {

	if ( bad || amount < 0 || end - at < amount )
		bad = true;
	else
		at += amount;

}

bool stock::hdf_cursor::sign ( const char* letters ) {

	bool same = !bad && end - at >= 4 && bytes_equal ( bytes + at, letters, 4 );

	skip ( 4 );
	bad = bad || !same;

	return same;

}

int64_t stock::hdf_cursor::left ( ) const {

	return bad ? 0 : end - at;

}

bool stock::hdf_is ( const uint8_t* bytes, int64_t size ) {

	return size >= 8 && bytes_equal ( bytes, "\x89HDF\r\n\x1A\n", 8 );

}

bool stock::hdf_open ( const uint8_t* bytes, int64_t size, hdf_file& out ) {

	out = hdf_file ( );
	out.bytes = bytes;
	out.size = size;

	if ( !hdf_is ( bytes, size ) )
		return hdf_fail ( out, "it is no HDF5 file" );

	hdf_cursor in = hdf_at ( out, 8, size - 8 );
	uint64_t version = in.take ( 1 );

	if ( version > 3 )
		return hdf_fail ( out, "it is of a newer HDF5 version than Lathe reads" );

	if ( version < 2 )
		in.skip ( 4 );

	out.offsets = static_cast < int32_t > ( in.take ( 1 ) );
	out.lengths = static_cast < int32_t > ( in.take ( 1 ) );

	if ( in.bad || ( out.offsets != 4 && out.offsets != 8 ) || ( out.lengths != 4 && out.lengths != 8 ) )
		return hdf_fail ( out, "its head is damaged" );

	in.skip ( version < 2 ? version == 0 ? 9 : 13 : 1 );

	uint64_t base = in.take ( out.offsets );

	in.skip ( out.offsets * ( version < 2 ? 4 : 2 ) );

	if ( in.bad || base >= static_cast < uint64_t > ( size ) )
		return hdf_fail ( out, "its head is damaged" );

	out.base = static_cast < int64_t > ( base );
	out.root = hdf_address ( out, in );

	return ( !in.bad && out.root != HDF_NOWHERE ) || hdf_fail ( out, "its head is damaged" );

}

bool stock::hdf_fail ( hdf_file& from, const char* why ) {

	if ( from.why.empty ( ) )
		from.why = text ( why );

	return false;

}

bool stock::hdf_spend ( hdf_file& from, int64_t amount ) {

	from.work += amount;

	return from.work <= HDF_WORK_MOST || hdf_fail ( from, "it holds more than Lathe takes" );

}

stock::hdf_cursor stock::hdf_at ( const hdf_file& from, int64_t at, int64_t size ) {

	hdf_cursor made;

	made.bytes = from.bytes;

	if ( at < 0 || size < 0 || at > from.size || size > from.size - at ) {

		made.bad = true;
		return made;

	}

	made.at = at;
	made.end = at + size;

	return made;

}

int64_t stock::hdf_address ( const hdf_file& from, hdf_cursor& in ) {

	uint64_t value = in.take ( from.offsets );
	uint64_t none = from.offsets == 8 ? ~0ull : 0xFFFFFFFFull;

	if ( in.bad || value == none )
		return HDF_NOWHERE;

	if ( value >= static_cast < uint64_t > ( from.size - from.base ) )
		return from.size;

	return static_cast < int64_t > ( value ) + from.base;

}

int32_t stock::hdf_width_of ( uint64_t most ) {

	int32_t width = 1;

	while ( width < 8 && most >> ( width * 8 ) )
		width++;

	return width;

}

int32_t stock::hdf_log ( int64_t value ) {

	int32_t made = 0;

	while ( value > 1 ) {

		value >>= 1;
		made++;

	}

	return made;

}

bool stock::hdf_read ( hdf_file& from, int64_t at, hdf_object& out ) {

	list < hdf_span > blocks;
	hdf_groups groups;
	hdf_cursor in = hdf_at ( from, at, stock::clamp ( from.size - at, static_cast < int64_t > ( 0 ), static_cast < int64_t > ( 64 ) ) );
	bool newer = in.left ( ) >= 4 && bytes_equal ( from.bytes + at, "OHDR", 4 );
	bool ordered = false;

	out = hdf_object ( );

	if ( newer ) {

		in.skip ( 4 );

		uint64_t version = in.take ( 1 );
		uint64_t flags = in.take ( 1 );

		in.skip ( ( flags & 0x20u ? 16 : 0 ) + ( flags & 0x10u ? 4 : 0 ) );
		ordered = ( flags & 4u ) != 0u;

		uint64_t size = in.take ( 1 << ( flags & 3u ) );

		if ( in.bad || version != 2 || size > static_cast < uint64_t > ( from.size ) )
			return hdf_fail ( from, "an object in it is damaged" );

		blocks.push ( { in.at, static_cast < int64_t > ( size ) } );

	} else {

		uint64_t version = in.take ( 1 );

		in.skip ( 7 );

		uint64_t size = in.take ( 4 );

		in.skip ( 4 );

		if ( in.bad || version != 1 )
			return hdf_fail ( from, "an object in it is damaged" );

		blocks.push ( { in.at, static_cast < int64_t > ( size ) } );

	}

	for ( int32_t i = 0; i < blocks.count ( ); i++ ) {

		hdf_span span = blocks [ i ];

		if ( !hdf_block ( from, span, newer, ordered, blocks, groups, out ) )
			return false;

	}

	if ( groups.names != HDF_NOWHERE ) {

		hdf_cursor heap = hdf_at ( from, groups.letters, 8 + from.lengths * 2 + from.offsets );

		heap.sign ( "HEAP" );
		heap.skip ( 4 );

		uint64_t size = heap.take ( from.lengths );

		heap.skip ( from.lengths );

		int64_t letters = hdf_address ( from, heap );

		if ( heap.bad || letters == HDF_NOWHERE || size > static_cast < uint64_t > ( from.size - letters ) )
			return hdf_fail ( from, "a list of names in it is damaged" );

		if ( !hdf_names ( from, groups.names, letters, static_cast < int64_t > ( size ), 0, out ) )
			return false;

	}

	if ( groups.link_heap != HDF_NOWHERE && !hdf_dense ( from, groups.link_heap, groups.link_tree, true, out ) )
		return false;

	if ( groups.value_heap != HDF_NOWHERE && !hdf_dense ( from, groups.value_heap, groups.value_tree, false, out ) )
		return false;

	sort_stable ( out.values, hdf_before_value );
	sort_stable ( out.links, hdf_before_link );

	return true;

}

bool stock::hdf_block ( hdf_file& from, const hdf_span& span, bool newer, bool ordered, list < hdf_span >& blocks, hdf_groups& groups, hdf_object& out ) {

	hdf_cursor in = hdf_at ( from, span.at, span.size );
	int32_t head = newer ? ordered ? 6 : 4 : 8;

	if ( in.bad )
		return hdf_fail ( from, "it points past its own end" );

	while ( in.left ( ) >= head ) {

		int32_t kind = static_cast < int32_t > ( in.take ( newer ? 1 : 2 ) );
		int64_t size = static_cast < int64_t > ( in.take ( 2 ) );
		uint64_t flags = in.take ( 1 );
		int64_t order = -1;

		if ( !newer )
			in.skip ( 3 );
		else if ( ordered )
			order = static_cast < int64_t > ( in.take ( 2 ) );

		hdf_cursor part = in;

		in.skip ( size );

		if ( in.bad )
			return hdf_fail ( from, "an object in it is damaged" );

		part.end = part.at + size;

		if ( !hdf_spend ( from, head + size ) || !hdf_message ( from, kind, ( flags & 2u ) != 0u, newer, order, part, blocks, groups, out ) )
			return false;

	}

	return true;

}

bool stock::hdf_message ( hdf_file& from, int32_t kind, bool shared, bool newer, int64_t order, hdf_cursor in, list < hdf_span >& blocks, hdf_groups& groups, hdf_object& out ) {

	if ( shared && ( kind == 1 || kind == 3 || kind == 11 || kind == 12 ) )
		return hdf_fail ( from, "it keeps its kinds of values in a shared place, which Lathe does not read" );

	if ( kind == 1 )
		return hdf_message_space ( from, in, out.space ) || hdf_fail ( from, "the size of a value in it is damaged" );

	if ( kind == 3 )
		return hdf_message_type ( in, out.type ) || hdf_fail ( from, "the kind of a value in it is damaged" );

	if ( kind == 6 )
		return hdf_message_link ( from, in, order, out );

	if ( kind == 8 )
		return hdf_message_layout ( from, in, out );

	if ( kind == 11 )
		return hdf_message_filters ( from, in, out );

	if ( kind == 12 )
		return hdf_message_value ( from, in, order, out );

	if ( kind == 2 || kind == 21 ) {

		in.skip ( 1 );

		uint64_t flags = in.take ( 1 );

		in.skip ( flags & 1u ? kind == 2 ? 8 : 2 : 0 );

		int64_t heap = hdf_address ( from, in );
		int64_t tree = hdf_address ( from, in );
		int64_t rising = flags & 2u ? hdf_address ( from, in ) : HDF_NOWHERE;

		if ( in.bad )
			return hdf_fail ( from, "an object in it is damaged" );

		( kind == 2 ? groups.link_heap : groups.value_heap ) = heap;
		( kind == 2 ? groups.link_tree : groups.value_tree ) = rising != HDF_NOWHERE ? rising : tree;

	}

	if ( kind == 16 ) {

		int64_t at = hdf_address ( from, in );
		uint64_t size = in.take ( from.lengths );

		if ( in.bad || at == HDF_NOWHERE || size > static_cast < uint64_t > ( from.size - at ) )
			return hdf_fail ( from, "it points past its own end" );

		hdf_span next = { at, static_cast < int64_t > ( size ) };

		if ( newer ) {

			if ( size < 8 || !bytes_equal ( from.bytes + at, "OCHK", 4 ) )
				return hdf_fail ( from, "an object in it is damaged" );

			next = { at + 4, next.size - 8 };

		}

		blocks.push ( next );

	}

	if ( kind == 17 ) {

		groups.names = hdf_address ( from, in );
		groups.letters = hdf_address ( from, in );

		if ( in.bad )
			return hdf_fail ( from, "an object in it is damaged" );

	}

	return true;

}

bool stock::hdf_message_space ( const hdf_file& from, hdf_cursor in, hdf_space& out ) {

	uint64_t version = in.take ( 1 );

	out = hdf_space ( );
	out.rank = static_cast < int32_t > ( in.take ( 1 ) );
	in.skip ( 1 );

	uint64_t kind = in.take ( 1 );

	if ( version == 1 )
		in.skip ( 4 );

	if ( in.bad || version < 1 || version > 2 || out.rank > HDF_DIMENSIONS_MOST )
		return false;

	if ( version == 2 && kind == 2 )
		return true;

	uint64_t count = 1;

	for ( int32_t i = 0; i < out.rank; i++ ) {

		uint64_t side = in.take ( from.lengths );

		if ( side > static_cast < uint64_t > ( HDF_DATA_MOST ) )
			return false;

		count *= side;

		if ( count > static_cast < uint64_t > ( HDF_DATA_MOST ) )
			return false;

	}

	out.count = static_cast < int64_t > ( count );

	return !in.bad;

}

bool stock::hdf_message_type ( hdf_cursor in, hdf_type& out ) {

	uint64_t kind = in.take ( 1 ) & 15u;
	uint64_t bits = in.take ( 3 );
	uint64_t size = in.take ( 4 );

	out = hdf_type ( );

	if ( in.bad || size == 0 || size > 0x7FFFFFFFull )
		return false;

	out.size = static_cast < int32_t > ( size );
	out.kind = kind == 0 ? hdf_kind::WHOLE : kind == 1 ? hdf_kind::REAL : kind == 3 ? hdf_kind::WORDS : hdf_kind::OTHER;
	out.swapped = kind <= 1 && ( bits & 1u ) != 0u;

	return true;

}

bool stock::hdf_message_link ( hdf_file& from, hdf_cursor in, int64_t order, hdf_object& out ) {

	hdf_link made;
	uint64_t version = in.take ( 1 );
	uint64_t flags = in.take ( 1 );
	uint64_t kind = flags & 8u ? in.take ( 1 ) : 0;

	made.order = flags & 4u ? static_cast < int64_t > ( in.take ( 8 ) & 0x7FFFFFFFFFFFFFFFull ) : order;
	in.skip ( flags & 16u ? 1 : 0 );

	uint64_t size = in.take ( 1 << ( flags & 3u ) );

	if ( in.bad || version != 1 || size > static_cast < uint64_t > ( in.left ( ) ) || size > 0xFFFFu )
		return hdf_fail ( from, "a name in it is damaged" );

	made.name = text ( reinterpret_cast < const char* > ( in.bytes + in.at ), static_cast < int32_t > ( size ) );
	in.skip ( static_cast < int64_t > ( size ) );

	if ( kind != 0 )
		return true;

	made.at = hdf_address ( from, in );

	if ( in.bad || made.at == HDF_NOWHERE )
		return hdf_fail ( from, "a name in it is damaged" );

	out.links.push ( stock::move ( made ) );

	return true;

}

bool stock::hdf_message_value ( hdf_file& from, hdf_cursor in, int64_t order, hdf_object& out ) {

	hdf_value made;
	uint64_t version = in.take ( 1 );
	uint64_t flags = in.take ( 1 );
	int64_t sizes [ 3 ] = { };
	hdf_cursor parts [ 3 ];

	for ( int64_t& one : sizes )
		one = static_cast < int64_t > ( in.take ( 2 ) );

	in.skip ( version == 3 ? 1 : 0 );

	if ( in.bad || version < 1 || version > 3 )
		return hdf_fail ( from, "a value in it is damaged" );

	if ( version > 1 && ( flags & 3u ) )
		return hdf_fail ( from, "it keeps its kinds of values in a shared place, which Lathe does not read" );

	for ( int32_t i = 0; i < 3; i++ ) {

		parts [ i ] = in;
		in.skip ( version == 1 ? ( sizes [ i ] + 7 ) & ~7ll : sizes [ i ] );

		if ( in.bad )
			return hdf_fail ( from, "a value in it is damaged" );

		parts [ i ].end = parts [ i ].at + sizes [ i ];

	}

	int64_t letters = 0;

	while ( letters < sizes [ 0 ] && in.bytes [ parts [ 0 ].at + letters ] )
		letters++;

	made.name = text ( reinterpret_cast < const char* > ( in.bytes + parts [ 0 ].at ), static_cast < int32_t > ( letters ) );
	made.order = order;
	made.at = in.at;

	if ( !hdf_message_type ( parts [ 1 ], made.type ) || !hdf_message_space ( from, parts [ 2 ], made.space ) || made.space.count > in.left ( ) / made.type.size )
		return hdf_fail ( from, "a value in it is damaged" );

	out.values.push ( stock::move ( made ) );

	return true;

}

bool stock::hdf_message_layout ( hdf_file& from, hdf_cursor in, hdf_object& out ) {

	uint64_t version = in.take ( 1 );
	uint64_t kind = in.take ( 1 );

	if ( in.bad || version < 3 || version > 4 || kind > 3 || ( version == 4 && kind > 1 ) ) {

		out.layout = hdf_layout::OTHER;
		return true;

	}

	if ( kind == 0 ) {

		out.layout = hdf_layout::INSIDE;
		out.size = static_cast < int64_t > ( in.take ( 2 ) );
		out.at = in.at;

		return out.size <= in.left ( ) || hdf_fail ( from, "a value in it is damaged" );

	}

	if ( kind == 1 ) {

		out.layout = hdf_layout::WHOLE;
		out.at = hdf_address ( from, in );

		uint64_t size = in.take ( from.lengths );

		if ( in.bad || ( out.at != HDF_NOWHERE && size > static_cast < uint64_t > ( from.size - out.at ) ) )
			return hdf_fail ( from, "it points past its own end" );

		out.size = out.at == HDF_NOWHERE ? 0 : static_cast < int64_t > ( size );

		return true;

	}

	uint64_t sides = in.take ( 1 );

	out.at = hdf_address ( from, in );
	out.chunk = static_cast < int64_t > ( in.take ( 4 ) );
	out.layout = kind == 2 && sides == 2 ? hdf_layout::CHUNKS : hdf_layout::OTHER;

	return ( !in.bad && ( out.layout == hdf_layout::OTHER || out.chunk > 0 ) ) || hdf_fail ( from, "a value in it is damaged" );

}

bool stock::hdf_message_filters ( hdf_file& from, hdf_cursor in, hdf_object& out ) {

	uint64_t version = in.take ( 1 );
	uint64_t count = in.take ( 1 );

	in.skip ( version == 1 ? 6 : 0 );

	if ( in.bad || version < 1 || version > 2 || count > HDF_FILTERS_MOST )
		return hdf_fail ( from, "how a value in it is packed is damaged" );

	for ( uint64_t i = 0; i < count; i++ ) {

		uint64_t kind = in.take ( 2 );
		int64_t letters = version == 1 || kind >= 256 ? static_cast < int64_t > ( in.take ( 2 ) ) : 0;

		in.skip ( 2 );

		int64_t numbers = static_cast < int64_t > ( in.take ( 2 ) );

		in.skip ( version == 1 ? ( letters + 7 ) & ~7ll : letters );
		in.skip ( numbers * 4 + ( version == 1 && ( numbers & 1 ) ? 4 : 0 ) );

		if ( in.bad || kind == 0 )
			return hdf_fail ( from, "how a value in it is packed is damaged" );

		if ( kind > static_cast < uint64_t > ( hdf_filter::CHECKSUM ) )
			return hdf_fail ( from, "a value in it is packed in a way Lathe does not read" );

		out.filters.push ( static_cast < hdf_filter > ( kind ) );

	}

	return true;

}

bool stock::hdf_names ( hdf_file& from, int64_t tree, int64_t letters, int64_t letters_size, int32_t depth, hdf_object& out ) {

	hdf_cursor in = hdf_at ( from, tree, 8 + from.offsets * 2 );

	in.sign ( "TREE" );

	uint64_t kind = in.take ( 1 );
	uint64_t level = in.take ( 1 );
	int64_t count = static_cast < int64_t > ( in.take ( 2 ) );

	in = in.bad ? in : hdf_at ( from, tree + 8 + from.offsets * 2, count * ( from.lengths + from.offsets ) );

	if ( in.bad || kind != 0 || depth > HDF_DEEPEST )
		return hdf_fail ( from, "a list of names in it is damaged" );

	for ( int64_t i = 0; i < count; i++ ) {

		in.skip ( from.lengths );

		int64_t child = hdf_address ( from, in );

		if ( !hdf_spend ( from, 64 ) )
			return false;

		if ( level == 0 ? !hdf_names_leaf ( from, child, letters, letters_size, out ) : !hdf_names ( from, child, letters, letters_size, depth + 1, out ) )
			return false;

	}

	return true;

}

bool stock::hdf_names_leaf ( hdf_file& from, int64_t at, int64_t letters, int64_t letters_size, hdf_object& out ) {

	hdf_cursor in = hdf_at ( from, at, 8 );

	in.sign ( "SNOD" );
	in.skip ( 2 );

	int64_t count = static_cast < int64_t > ( in.take ( 2 ) );

	in = in.bad ? in : hdf_at ( from, at + 8, count * ( from.offsets * 2 + 24 ) );

	if ( in.bad )
		return hdf_fail ( from, "a list of names in it is damaged" );

	for ( int64_t i = 0; i < count; i++ ) {

		hdf_link made;
		uint64_t name = in.take ( from.offsets );

		made.at = hdf_address ( from, in );

		uint64_t cached = in.take ( 4 );

		in.skip ( 20 );

		if ( cached == 2 )
			continue;

		if ( name >= static_cast < uint64_t > ( letters_size ) || made.at == HDF_NOWHERE )
			return hdf_fail ( from, "a name in it is damaged" );

		int64_t start = letters + static_cast < int64_t > ( name );
		int64_t end = start;

		while ( end < letters + letters_size && end - start < 0xFFFF && from.bytes [ end ] )
			end++;

		if ( !hdf_spend ( from, 32 + end - start ) )
			return false;

		made.name = text ( reinterpret_cast < const char* > ( from.bytes + start ), static_cast < int32_t > ( end - start ) );
		out.links.push ( stock::move ( made ) );

	}

	return true;

}

bool stock::hdf_dense ( hdf_file& from, int64_t heap, int64_t tree, bool links, hdf_object& out ) {

	hdf_heap shape;
	hdf_tree order;
	list < int64_t > records;

	if ( !hdf_heap_open ( from, heap, shape ) || !hdf_tree_open ( from, tree, order, records ) )
		return false;

	bool named = order.kind == 5 || order.kind == 8;

	if ( links ? order.kind != 5 && order.kind != 6 : order.kind != 8 && order.kind != 9 )
		return hdf_fail ( from, "a list of names in it is damaged" );

	for ( int64_t at : records ) {

		hdf_cursor id = hdf_at ( from, at, order.record );
		hdf_span place;

		if ( links )
			id.skip ( named ? 4 : 8 );

		hdf_cursor rest = id;
		int64_t rank = -1;

		if ( !links ) {

			rest.skip ( 8 );

			if ( rest.take ( 1 ) & 2u )
				return hdf_fail ( from, "it keeps its values in a shared place, which Lathe does not read" );

			rank = static_cast < int64_t > ( rest.take ( 4 ) );

		}

		if ( id.bad || rest.bad || !hdf_heap_find ( from, shape, id, place ) )
			return hdf_fail ( from, "a list of names in it is damaged" );

		hdf_cursor in = hdf_at ( from, place.at, place.size );

		if ( !hdf_spend ( from, 32 + place.size ) )
			return false;

		if ( in.bad )
			return hdf_fail ( from, "it points past its own end" );

		if ( links ? !hdf_message_link ( from, in, -1, out ) : !hdf_message_value ( from, in, rank, out ) )
			return false;

	}

	return true;

}

bool stock::hdf_heap_open ( hdf_file& from, int64_t at, hdf_heap& out ) {

	hdf_cursor in = hdf_at ( from, at, 22 + from.lengths * 12 + from.offsets * 3 );

	in.sign ( "FRHP" );
	in.skip ( 3 );

	uint64_t packed = in.take ( 2 );

	in.skip ( 1 );
	out.managed_most = static_cast < int64_t > ( in.take ( 4 ) );
	in.skip ( from.lengths * 10 + from.offsets * 2 );
	out.width = static_cast < int32_t > ( in.take ( 2 ) );

	uint64_t start = in.take ( from.lengths );
	uint64_t most = in.take ( from.lengths );

	out.bits = static_cast < int32_t > ( in.take ( 2 ) );
	in.skip ( 2 );
	out.root = hdf_address ( from, in );
	out.rows = static_cast < int32_t > ( in.take ( 2 ) );

	if ( packed != 0 )
		return hdf_fail ( from, "it keeps its names packed, which Lathe does not read" );

	if ( in.bad || start == 0 || ( start & ( start - 1 ) ) || most < start || ( most & ( most - 1 ) ) || most > 0x40000000ull || out.width == 0 || ( out.width & ( out.width - 1 ) ) || out.bits > 64 || out.bits == 0 || out.rows > 64 )
		return hdf_fail ( from, "a list of names in it is damaged" );

	out.start = static_cast < int64_t > ( start );
	out.direct_most = static_cast < int64_t > ( most );

	return true;

}

bool stock::hdf_heap_find ( hdf_file& from, const hdf_heap& heap, hdf_cursor id, hdf_span& out ) {

	if ( id.take ( 1 ) & 0xF0u )
		return hdf_fail ( from, "it keeps a value outside its lists, which Lathe does not read" );

	uint64_t offset = id.take ( ( heap.bits + 7 ) / 8 );
	uint64_t size = id.take ( hdf_width_of ( static_cast < uint64_t > ( stock::min ( heap.direct_most, heap.managed_most ) ) ) );
	int64_t block = heap.root;
	int64_t block_size = heap.start;
	int32_t rows = heap.rows;

	if ( id.bad || block == HDF_NOWHERE || offset > 0x3FFFFFFFFFFFFFFFull )
		return false;

	int64_t rest = static_cast < int64_t > ( offset );

	for ( int32_t depth = 0; rows > 0; depth++ ) {

		int64_t row_size = heap.start;
		int32_t row = 0;

		for ( ; row < rows && rest >= row_size * heap.width; row++ ) {

			rest -= row_size * heap.width;

			if ( row > 0 )
				row_size *= 2;

			if ( row_size > 0x4000000000ll )
				return false;

		}

		if ( row >= rows || depth > HDF_DEEPEST )
			return false;

		int64_t column = rest / row_size;
		hdf_cursor in = hdf_at ( from, block, from.size - block );

		in.sign ( "FHIB" );
		in.skip ( 1 + from.offsets + ( heap.bits + 7 ) / 8 + ( static_cast < int64_t > ( row ) * heap.width + column ) * from.offsets );
		block = hdf_address ( from, in );
		rest -= column * row_size;
		block_size = row_size;

		if ( in.bad || block == HDF_NOWHERE )
			return false;

		rows = row_size <= heap.direct_most ? 0 : hdf_log ( row_size ) - hdf_log ( heap.start ) - hdf_log ( heap.width ) + 1;

		if ( rows < 0 || ( rows == 0 && row_size > heap.direct_most ) )
			return false;

	}

	hdf_cursor in = hdf_at ( from, block, stock::min ( block_size, from.size - block ) );

	in.sign ( "FHDB" );
	in = in.bad ? in : hdf_at ( from, block, block_size );
	in.skip ( rest );

	if ( in.bad || size > static_cast < uint64_t > ( in.left ( ) ) )
		return false;

	out = { in.at, static_cast < int64_t > ( size ) };

	return true;

}

bool stock::hdf_tree_open ( hdf_file& from, int64_t at, hdf_tree& out, list < int64_t >& records ) {

	hdf_cursor in = hdf_at ( from, at, 18 + from.offsets + from.lengths );

	in.sign ( "BTHD" );
	in.skip ( 1 );
	out.kind = static_cast < int32_t > ( in.take ( 1 ) );

	uint64_t node = in.take ( 4 );

	out.record = static_cast < int32_t > ( in.take ( 2 ) );
	out.depth = static_cast < int32_t > ( in.take ( 2 ) );
	in.skip ( 2 );

	int64_t root = hdf_address ( from, in );
	int64_t count = static_cast < int64_t > ( in.take ( 2 ) );

	if ( in.bad || node < 32 || node > 0x1000000ull || out.record < 8 || out.record > 64 || out.depth > HDF_DEEPEST )
		return hdf_fail ( from, "a list of names in it is damaged" );

	out.node = static_cast < int32_t > ( node );

	for ( int32_t i = 0; i <= out.depth; i++ ) {

		int32_t pointer = i == 0 ? 0 : from.offsets + hdf_width_of ( static_cast < uint64_t > ( out.most [ 0 ] ) ) + ( i > 1 ? hdf_width_of ( static_cast < uint64_t > ( out.below [ i - 1 ] ) ) : 0 );
		int64_t most = ( out.node - 10 - pointer ) / ( out.record + pointer );

		if ( most <= 0 )
			return hdf_fail ( from, "a list of names in it is damaged" );

		out.most.push ( most );
		out.below.push ( i == 0 ? most : stock::min ( ( most + 1 ) * out.below [ i - 1 ] + most, static_cast < int64_t > ( 0x7FFFFFFFFFll ) ) );

	}

	return root == HDF_NOWHERE || hdf_tree_node ( from, out, root, count, out.depth, records );

}

bool stock::hdf_tree_node ( hdf_file& from, const hdf_tree& tree, int64_t at, int64_t count, int32_t depth, list < int64_t >& records ) {

	hdf_cursor in = hdf_at ( from, at, tree.node );

	in.sign ( depth > 0 ? "BTIN" : "BTLF" );
	in.skip ( 1 );

	if ( in.take ( 1 ) != static_cast < uint64_t > ( tree.kind ) || in.bad || count > tree.most [ depth ] )
		return hdf_fail ( from, "a list of names in it is damaged" );

	if ( !hdf_spend ( from, 256 + count * tree.record ) )
		return false;

	int64_t first = in.at;

	in.skip ( count * tree.record );

	for ( int64_t i = 0; i <= count; i++ ) {

		if ( depth > 0 ) {

			int64_t child = hdf_address ( from, in );
			int64_t inside = static_cast < int64_t > ( in.take ( hdf_width_of ( static_cast < uint64_t > ( tree.most [ 0 ] ) ) ) );

			if ( depth > 1 )
				in.skip ( hdf_width_of ( static_cast < uint64_t > ( tree.below [ depth - 1 ] ) ) );

			if ( in.bad )
				return hdf_fail ( from, "a list of names in it is damaged" );

			if ( !hdf_tree_node ( from, tree, child, inside, depth - 1, records ) )
				return false;

		}

		if ( i < count )
			records.push ( first + i * tree.record );

	}

	return true;

}

bool stock::hdf_load ( hdf_file& from, const hdf_object& in, list < uint8_t >& out ) {

	out.clear ( );

	if ( in.type.size <= 0 || in.layout == hdf_layout::NONE )
		return hdf_fail ( from, "a value in it is damaged" );

	if ( in.layout == hdf_layout::OTHER || ( in.layout == hdf_layout::CHUNKS && in.space.rank != 1 ) )
		return hdf_fail ( from, "a value in it is laid out in a way Lathe does not read" );

	if ( in.space.count == 0 )
		return true;

	if ( in.space.count > HDF_DATA_MOST / in.type.size || in.space.count * in.type.size / HDF_SHRUNK_MOST > from.size )
		return hdf_fail ( from, "it holds more than Lathe takes" );

	int64_t size = in.space.count * in.type.size;

	if ( !hdf_spend ( from, size / 4 ) )
		return false;

	if ( in.layout == hdf_layout::CHUNKS ) {

		if ( in.chunk > HDF_DATA_MOST / in.type.size )
			return hdf_fail ( from, "it holds more than Lathe takes" );

		out.fill ( static_cast < int32_t > ( size ), 0 );

		if ( in.at != HDF_NOWHERE && !hdf_load_chunks ( from, in, in.at, 0, out ) )
			return false;

	} else if ( in.at == HDF_NOWHERE )
		out.fill ( static_cast < int32_t > ( size ), 0 );
	else if ( in.size < size )
		return hdf_fail ( from, "a value in it is damaged" );
	else
		out.add ( from.bytes + in.at, static_cast < int32_t > ( size ) );

	hdf_turn ( in.type, out );

	return true;

}

bool stock::hdf_load_chunks ( hdf_file& from, const hdf_object& in, int64_t node, int32_t depth, list < uint8_t >& out ) {

	hdf_cursor at = hdf_at ( from, node, 8 + from.offsets * 2 );

	at.sign ( "TREE" );

	uint64_t kind = at.take ( 1 );
	uint64_t level = at.take ( 1 );
	int64_t count = static_cast < int64_t > ( at.take ( 2 ) );

	at = at.bad ? at : hdf_at ( from, node + 8 + from.offsets * 2, count * ( 24 + from.offsets ) );

	if ( at.bad || kind != 1 || depth > HDF_DEEPEST )
		return hdf_fail ( from, "a value in it is damaged" );

	for ( int64_t i = 0; i < count; i++ ) {

		int64_t size = static_cast < int64_t > ( at.take ( 4 ) );
		uint32_t left_out = static_cast < uint32_t > ( at.take ( 4 ) );
		uint64_t first = at.take ( 8 );

		at.skip ( 8 );

		int64_t child = hdf_address ( from, at );

		if ( !hdf_spend ( from, 64 ) )
			return false;

		if ( level > 0 ) {

			if ( !hdf_load_chunks ( from, in, child, depth + 1, out ) )
				return false;

			continue;

		}

		if ( first >= static_cast < uint64_t > ( in.space.count ) )
			continue;

		hdf_cursor packed = hdf_at ( from, child, size );
		list < uint8_t > data;

		if ( packed.bad )
			return hdf_fail ( from, "it points past its own end" );

		if ( size > 0 )
			data.add ( from.bytes + child, static_cast < int32_t > ( size ) );

		int64_t start = static_cast < int64_t > ( first ) * in.type.size;
		int64_t wanted = stock::min ( in.chunk * in.type.size, out.count ( ) - start );

		if ( !hdf_unfilter ( in, left_out, in.chunk * in.type.size, data ) || data.count ( ) < wanted )
			return hdf_fail ( from, "a packed value in it is damaged" );

		if ( !hdf_spend ( from, data.count ( ) ) )
			return false;

		bytes_copy ( out.data ( ) + start, data.data ( ), wanted );

	}

	return true;

}

bool stock::hdf_unfilter ( const hdf_object& in, uint32_t left_out, int64_t most, list < uint8_t >& data ) {

	for ( int32_t i = in.filters.count ( ) - 1; i >= 0; i-- ) {

		if ( left_out >> i & 1u )
			continue;

		list < uint8_t > made;

		if ( in.filters [ i ] == hdf_filter::CHECKSUM ) {

			if ( data.count ( ) < 4 )
				return false;

			data.cut ( data.count ( ) - 4 );

		} else if ( in.filters [ i ] == hdf_filter::DEFLATE ) {

			if ( inflate_zlib ( data.data ( ), data.count ( ), made, most + 4 ) != inflate_error::NONE )
				return false;

			data = stock::move ( made );

		} else {

			int32_t width = in.type.size;
			int32_t count = data.count ( ) / width;

			made.resize ( data.count ( ) );

			for ( int32_t k = 0; k < count; k++ )
				for ( int32_t b = 0; b < width; b++ )
					made [ k * width + b ] = data [ b * count + k ];

			for ( int32_t k = count * width; k < data.count ( ); k++ )
				made [ k ] = data [ k ];

			data = stock::move ( made );

		}

	}

	return true;

}

bool stock::hdf_value_load ( hdf_file& from, const hdf_value& in, list < uint8_t >& out ) {

	int64_t size = in.space.count * in.type.size;

	out.clear ( );

	if ( hdf_at ( from, in.at, size ).bad )
		return hdf_fail ( from, "a value in it is damaged" );

	if ( size > 0 )
		out.add ( from.bytes + in.at, static_cast < int32_t > ( size ) );

	hdf_turn ( in.type, out );

	return true;

}

void stock::hdf_turn ( const hdf_type& type, list < uint8_t >& data ) {

	if ( !type.swapped )
		return;

	for ( int32_t at = 0; at + type.size <= data.count ( ); at += type.size )
		for ( int32_t i = 0; i < type.size / 2; i++ )
			stock::swap ( data [ at + i ], data [ at + type.size - 1 - i ] );

}

int32_t stock::hdf_find_value ( const hdf_object& in, const char* name, int32_t from ) {

	for ( int32_t i = 0; i < in.values.count ( ); i++ ) {

		int32_t at = ( from + i ) % in.values.count ( );

		if ( in.values [ at ].name == name )
			return at;

	}

	return -1;

}

int32_t stock::hdf_find_link ( const hdf_object& in, const char* name, int32_t from ) {

	for ( int32_t i = 0; i < in.links.count ( ); i++ ) {

		int32_t at = ( from + i ) % in.links.count ( );

		if ( in.links [ at ].name == name )
			return at;

	}

	return -1;

}

bool stock::hdf_before_value ( const hdf_value& a, const hdf_value& b ) {

	return a.order < b.order;

}

bool stock::hdf_before_link ( const hdf_link& a, const hdf_link& b ) {

	return a.order < b.order;

}