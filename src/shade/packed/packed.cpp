#include "shade/packed/packed.h"
#include "stock/essentials/basics/basics.h"

void shade::packed_text ( stock::pack_writer& out, const stock::text& from ) {

	out.varint ( static_cast < uint64_t > ( from.size ( ) ) );
	out.raw ( from.get ( ), from.size ( ) );

}

bool shade::packed_count_read ( stock::pack_reader& from, int32_t most, int32_t& out ) {

	uint64_t count = from.varint ( );

	out = 0;

	if ( from.failed || count > static_cast < uint64_t > ( most ) || count > static_cast < uint64_t > ( from.left_bytes ( ) ) )
		return false;

	out = static_cast < int32_t > ( count );

	return true;

}

bool shade::packed_text_read ( stock::pack_reader& from, stock::text& out ) {

	int32_t size = 0;

	if ( !packed_count_read ( from, PACKED_TEXT_MOST, size ) )
		return false;

	stock::list < char > letters;

	letters.resize ( size );

	if ( size > 0 && !from.raw ( letters.data ( ), size ) )
		return false;

	out = stock::text ( letters.data ( ), size );

	return true;

}

void shade::packed_numeric ( stock::pack_writer& out, const numeric& from ) {

	out.signed_varint ( static_cast < int32_t > ( from.of ) );
	out.signed_varint ( from.rows );
	out.signed_varint ( from.columns );

}

void shade::packed_numeric_read ( stock::pack_reader& from, numeric& out ) {

	out.of = static_cast < scalar > ( from.signed_varint ( ) );
	out.rows = static_cast < int32_t > ( from.signed_varint ( ) );
	out.columns = static_cast < int32_t > ( from.signed_varint ( ) );

}

void shade::packed_values ( stock::pack_writer& out, const stock::list < stage_value >& from ) {

	out.varint ( static_cast < uint64_t > ( from.count ( ) ) );

	for ( const stage_value& one : from ) {

		packed_text ( out, one.name );
		packed_numeric ( out, one.type );
		out.signed_varint ( one.location );
		out.signed_varint ( static_cast < int32_t > ( one.built ) );

	}

}

bool shade::packed_values_read ( stock::pack_reader& from, stock::list < stage_value >& out ) {

	int32_t count = 0;

	if ( !packed_count_read ( from, PACKED_LIST_MOST, count ) )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		stage_value one;

		if ( !packed_text_read ( from, one.name ) )
			return false;

		packed_numeric_read ( from, one.type );
		one.location = static_cast < int32_t > ( from.signed_varint ( ) );
		one.built = static_cast < built_in > ( from.signed_varint ( ) );
		out.push ( stock::move ( one ) );

	}

	return !from.failed;

}

void shade::packed_members ( stock::pack_writer& out, const stock::list < member >& from ) {

	out.varint ( static_cast < uint64_t > ( from.count ( ) ) );

	for ( const member& one : from ) {

		packed_text ( out, one.name );
		packed_text ( out, one.type_name );
		packed_numeric ( out, one.type );
		out.signed_varint ( one.offset );
		out.signed_varint ( one.size );
		out.signed_varint ( one.count );
		out.signed_varint ( one.stride );
		out.signed_varint ( one.matrix_stride );
		out.u8 ( one.by_rows ? 1 : 0 );
		packed_members ( out, one.members );

	}

}

bool shade::packed_members_read ( stock::pack_reader& from, int32_t depth, stock::list < member >& out ) {

	int32_t count = 0;

	if ( depth > PACKED_DEPTH_MOST || !packed_count_read ( from, PACKED_LIST_MOST, count ) )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		member one;

		if ( !packed_text_read ( from, one.name ) || !packed_text_read ( from, one.type_name ) )
			return false;

		packed_numeric_read ( from, one.type );
		one.offset = static_cast < int32_t > ( from.signed_varint ( ) );
		one.size = static_cast < int32_t > ( from.signed_varint ( ) );
		one.count = static_cast < int32_t > ( from.signed_varint ( ) );
		one.stride = static_cast < int32_t > ( from.signed_varint ( ) );
		one.matrix_stride = static_cast < int32_t > ( from.signed_varint ( ) );
		one.by_rows = from.u8 ( ) != 0;

		if ( !packed_members_read ( from, depth + 1, one.members ) )
			return false;

		out.push ( stock::move ( one ) );

	}

	return !from.failed;

}

void shade::packed_resources ( stock::pack_writer& out, const stock::list < resource >& from ) {

	out.varint ( static_cast < uint64_t > ( from.count ( ) ) );

	for ( const resource& one : from ) {

		packed_text ( out, one.name );
		out.signed_varint ( static_cast < int32_t > ( one.kind ) );
		out.signed_varint ( one.set );
		out.signed_varint ( one.binding );
		out.u8 ( one.used ? 1 : 0 );
		out.signed_varint ( static_cast < int32_t > ( one.shape ) );
		out.signed_varint ( static_cast < int32_t > ( one.sampled ) );
		out.signed_varint ( static_cast < int32_t > ( one.format ) );
		out.signed_varint ( one.count );
		out.signed_varint ( one.size );
		packed_text ( out, one.element_name );
		packed_numeric ( out, one.element );
		packed_members ( out, one.members );

	}

}

bool shade::packed_resources_read ( stock::pack_reader& from, stock::list < resource >& out ) {

	int32_t count = 0;

	if ( !packed_count_read ( from, PACKED_LIST_MOST, count ) )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		resource one;

		if ( !packed_text_read ( from, one.name ) )
			return false;

		int64_t kind = from.signed_varint ( );

		if ( kind < 0 || kind >= static_cast < int64_t > ( resource_kind::COUNT ) )
			return false;

		one.kind = static_cast < resource_kind > ( kind );
		one.set = static_cast < int32_t > ( from.signed_varint ( ) );
		one.binding = static_cast < int32_t > ( from.signed_varint ( ) );
		one.used = from.u8 ( ) != 0;
		one.shape = static_cast < texture_shape > ( from.signed_varint ( ) );
		one.sampled = static_cast < scalar > ( from.signed_varint ( ) );
		one.format = static_cast < image_format > ( from.signed_varint ( ) );
		one.count = static_cast < int32_t > ( from.signed_varint ( ) );
		one.size = static_cast < int32_t > ( from.signed_varint ( ) );

		if ( !packed_text_read ( from, one.element_name ) )
			return false;

		packed_numeric_read ( from, one.element );

		if ( !packed_members_read ( from, 0, one.members ) )
			return false;

		out.push ( stock::move ( one ) );

	}

	return !from.failed;

}

void shade::packed_write ( const result& from, stock::list < uint8_t >& out ) {

	stock::pack_writer made;
	const reflection& seen = from.reflect;

	made.u8 ( static_cast < uint8_t > ( seen.of ) );
	packed_text ( made, seen.entry );
	packed_values ( made, seen.inputs );
	packed_values ( made, seen.outputs );
	packed_resources ( made, seen.resources );
	made.varint ( static_cast < uint64_t > ( seen.options.count ( ) ) );

	for ( const option& one : seen.options ) {

		packed_text ( made, one.name );
		made.signed_varint ( static_cast < int32_t > ( one.type ) );
		made.signed_varint ( one.value );

	}

	for ( int32_t size : seen.group )
		made.signed_varint ( size );

	made.varint ( static_cast < uint64_t > ( from.words.count ( ) ) );
	made.raw ( from.words.data ( ), from.words.count ( ) * 4 );
	made.finish ( );
	out = stock::move ( made.bytes );

}

bool shade::packed_read ( const uint8_t* bytes, int32_t size, result& out ) {

	stock::pack_reader from ( bytes, size );
	reflection& seen = out.reflect;
	uint8_t of = from.u8 ( );
	int32_t count = 0;

	if ( from.failed || of >= static_cast < uint8_t > ( stage::COUNT ) )
		return false;

	seen.of = static_cast < stage > ( of );

	if ( !packed_text_read ( from, seen.entry ) || !packed_values_read ( from, seen.inputs ) || !packed_values_read ( from, seen.outputs ) || !packed_resources_read ( from, seen.resources ) || !packed_count_read ( from, PACKED_LIST_MOST, count ) )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		option one;

		if ( !packed_text_read ( from, one.name ) )
			return false;

		one.type = static_cast < scalar > ( from.signed_varint ( ) );
		one.value = static_cast < int32_t > ( from.signed_varint ( ) );
		seen.options.push ( stock::move ( one ) );

	}

	for ( int32_t& each : seen.group )
		each = static_cast < int32_t > ( from.signed_varint ( ) );

	if ( !packed_count_read ( from, PACKED_WORDS_MOST, count ) || count == 0 || from.left_bytes ( ) != count * 4 )
		return false;

	out.words.resize ( count );

	return from.raw ( out.words.data ( ), count * 4 );

}