#include "models/volumes/grids/grids.h"
#include "models/volumes/chunks/chunks.h"
#include "stock/codecs/inflate/inflate.h"
#include "stock/essentials/basics/basics.h"
#include "stock/essentials/endian/endian.h"
#include "stock/math/half/half.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

bool models::grids_open ( const uint8_t* bytes, int64_t size, grids_file& out ) {

	stock::text ignored;

	out = grids_file ( );
	out.bytes = bytes;
	out.size = size;

	if ( static_cast < uint64_t > ( grids_long ( out ) ) != GRIDS_MAGIC )
		return grids_fail ( out, "it is not an OpenVDB file" );

	uint32_t version = grids_whole ( out );

	if ( version < GRIDS_VERSION_LEAST || version > GRIDS_VERSION_MOST ) {

		out.problem = stock::writer ( ).add ( "it is written in version " ).natural ( version ).add ( " of OpenVDB's format, and Lathe reads 222 to 225" ).take ( );

		return false;

	}

	grids_take ( out, 8 );

	const uint8_t* offsets = grids_take ( out, 1 );

	if ( offsets && *offsets == 0 )
		return grids_fail ( out, "it was written as a stream, without the places of its grids" );

	grids_take ( out, GRIDS_IDENTITY );

	if ( !grids_notes ( out, ignored ) )
		return false;

	uint32_t count = grids_whole ( out );

	if ( count > GRIDS_MOST )
		return grids_fail ( out, "it has more grids than a file can hold" );

	for ( uint32_t i = 0; i < count && out.problem.empty ( ); i++ ) {

		grid_entry made;

		made.name = grids_words ( out );
		made.type = grids_words ( out );
		made.parent = grids_words ( out );
		made.at = grids_long ( out );
		made.blocks = grids_long ( out );
		made.end = grids_long ( out );

		if ( !out.problem.empty ( ) )
			break;

		if ( made.at < out.at || made.blocks < made.at || made.end < made.blocks || made.end > size )
			return grids_fail ( out, "it ends too early" );

		out.at = made.end;
		out.entries.push ( stock::move ( made ) );

	}

	return out.problem.empty ( );

}

bool models::grids_fail ( grids_file& file, const char* what ) {

	if ( file.problem.empty ( ) )
		file.problem = stock::text ( what );

	return false;

}

const uint8_t* models::grids_take ( grids_file& file, int64_t count ) {

	if ( count < 0 || count > file.size - file.at ) {

		grids_fail ( file, "it ends too early" );

		return nullptr;

	}

	const uint8_t* from = file.bytes + file.at;

	file.at += count;

	return from;

}

uint32_t models::grids_whole ( grids_file& file ) {

	const uint8_t* from = grids_take ( file, 4 );

	return from ? stock::read_le32 ( from ) : 0;

}

int64_t models::grids_long ( grids_file& file ) {

	const uint8_t* from = grids_take ( file, 8 );

	return from ? static_cast < int64_t > ( stock::read_le64 ( from ) ) : 0;

}

stock::text models::grids_words ( grids_file& file ) {

	uint32_t length = grids_whole ( file );
	const uint8_t* from = length <= GRIDS_WORDS_MOST ? grids_take ( file, length ) : nullptr;

	if ( !from ) {

		grids_fail ( file, "it holds a name that is too long" );

		return stock::text ( );

	}

	return stock::text ( reinterpret_cast < const char* > ( from ), static_cast < int32_t > ( length ) );

}

bool models::grids_notes ( grids_file& file, stock::text& kind ) {

	uint32_t count = grids_whole ( file );

	for ( uint32_t i = 0; i < count && file.problem.empty ( ); i++ ) {

		stock::text name = grids_words ( file );
		stock::text type = grids_words ( file );
		uint32_t length = grids_whole ( file );
		const uint8_t* from = grids_take ( file, length );

		if ( from && name == "class" && type == "string" && length <= GRIDS_WORDS_MOST )
			kind = stock::text ( reinterpret_cast < const char* > ( from ), static_cast < int32_t > ( length ) );

	}

	return file.problem.empty ( );

}

bool models::grids_head ( grids_file& file, int32_t entry, grid& out ) {

	const grid_entry& from = file.entries [ entry ];
	int32_t cut = from.name.find ( "\x1e" );

	out = grid ( );
	out.name = cut >= 0 ? from.name.part ( 0, cut ) : from.name;
	file.at = from.at;
	file.packing = grids_whole ( file );

	return grids_notes ( file, out.kind ) && grids_place ( file, out );

}

bool models::grids_place ( grids_file& file, grid& out ) {

	stock::text type = grids_words ( file );
	bool moved = type.starts ( "ScaleTranslate" ) || type.starts ( "UniformScaleTranslate" ) || type == "TranslationMap";
	bool sized = type.starts ( "Scale" ) || type.starts ( "UniformScale" );

	if ( type == "AffineMap" || type == "UnitaryMap" ) {

		const uint8_t* from = grids_take ( file, 128 );

		for ( int32_t i = 0; from && i < 16; i++ )
			stock::bytes_copy ( out.turning + i, from + i * 8, 8 );

	} else if ( moved || sized ) {

		const uint8_t* shift = moved ? grids_take ( file, 24 ) : nullptr;
		const uint8_t* scale = sized ? grids_take ( file, 120 ) : nullptr;

		for ( int32_t k = 0; k < 3; k++ ) {

			if ( shift )
				stock::bytes_copy ( out.turning + 12 + k, shift + k * 8, 8 );

			if ( scale )
				stock::bytes_copy ( out.turning + k * 5, scale + k * 8, 8 );

		}

	} else {

		return grids_fail ( file, "a grid is bent like the view of a camera, which Lathe does not read" );

	}

	for ( double one : out.turning )
		if ( !stock::is_finite ( one ) )
			return grids_fail ( file, "a grid has a place that is no number" );

	return file.problem.empty ( );

}

bool models::grids_read ( grids_file& file, int32_t entry, grid& out ) {

	if ( !grids_head ( file, entry, out ) )
		return false;

	int32_t from = entry;

	for ( int32_t i = 0; !file.entries [ entry ].parent.empty ( ) && i < file.entries.count ( ); i++ )
		if ( file.entries [ i ].name == file.entries [ entry ].parent && file.entries [ i ].parent.empty ( ) )
			from = i;

	if ( from == entry && !file.entries [ entry ].parent.empty ( ) )
		return grids_fail ( file, "a grid shares the values of one that is not in the file" );

	grid shared;

	if ( from != entry && !grids_head ( file, from, shared ) )
		return false;

	return grids_tree ( file, file.entries [ from ], out );

}

bool models::grids_tree ( grids_file& file, const grid_entry& entry, grid& out ) {

	bool wide = entry.type.starts ( "Tree_double_5_4_3" );

	if ( !wide && !entry.type.starts ( "Tree_float_5_4_3" ) )
		return grids_fail ( file, "a grid does not hold its numbers in the usual blocks of 8" );

	file.width = wide ? 8 : 4;
	file.halved = entry.type.ends ( "_HalfFloat" );
	file.tiles = 0;

	if ( grids_whole ( file ) != 1 )
		return grids_fail ( file, "a grid holds several values in each place" );

	if ( !grids_root ( file, out ) )
		return false;

	file.at = entry.blocks;

	for ( int32_t i = 0; i < out.blocks.count ( ); i++ ) {

		const uint8_t* mask = grids_take ( file, GRIDS_BLOCK / 8 );

		if ( !mask || !grids_values ( file, mask, GRIDS_BLOCK, out.beyond ) )
			return false;

		out.values.add ( file.numbers.data ( ), GRIDS_BLOCK );

	}

	return true;

}

bool models::grids_root ( grids_file& file, grid& out ) {

	const uint8_t* beyond = grids_take ( file, file.width );
	uint32_t tiles = grids_whole ( file );
	uint32_t children = grids_whole ( file );

	if ( !beyond || !file.problem.empty ( ) )
		return false;

	out.beyond = grids_number ( beyond, file.width );

	if ( !stock::is_finite ( out.beyond ) )
		return grids_fail ( file, "a grid has values that are no numbers" );

	for ( uint32_t i = 0; i < tiles + static_cast < uint64_t > ( children ); i++ ) {

		int32_t place [ 3 ];

		for ( int32_t& one : place )
			one = static_cast < int32_t > ( grids_whole ( file ) );

		const uint8_t* value = i < tiles ? grids_take ( file, file.width + 1 ) : nullptr;

		if ( !file.problem.empty ( ) )
			return false;

		if ( !grids_near ( place, 1 << GRIDS_ROOT_SHIFT ) )
			return grids_fail ( file, "a grid reaches too far from its middle" );

		if ( !value ) {

			if ( !grids_branch ( file, place, 5, out ) )
				return false;

			continue;

		}

		float number = grids_number ( value, file.width );

		if ( number < 0.0f )
			out.root_tiles.set ( grids_key ( place [ 0 ] >> GRIDS_ROOT_SHIFT, place [ 1 ] >> GRIDS_ROOT_SHIFT, place [ 2 ] >> GRIDS_ROOT_SHIFT ), number );

	}

	return true;

}

bool models::grids_branch ( grids_file& file, const int32_t* place, int32_t bits, grid& out ) {

	int32_t count = 1 << ( bits * 3 );
	int32_t within = ( 1 << bits ) - 1;
	int32_t shift = bits == 5 ? 7 : 3;
	const uint8_t* children = grids_take ( file, count / 8 );
	const uint8_t* mask = grids_take ( file, count / 8 );
	stock::table < uint64_t, float >& tiles = bits == 5 ? out.large_tiles : out.small_tiles;

	if ( !children || !mask || !grids_values ( file, mask, count, out.beyond ) )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( file.numbers [ i ] >= 0.0f || grids_marked ( children, i ) )
			continue;

		if ( ++file.tiles > GRIDS_TILES_MOST )
			return grids_fail ( file, "a grid has too many blocks" );

		tiles.set ( grids_key ( ( place [ 0 ] >> shift ) + ( i >> ( bits * 2 ) ), ( place [ 1 ] >> shift ) + ( i >> bits & within ), ( place [ 2 ] >> shift ) + ( i & within ) ), file.numbers [ i ] );

	}

	for ( int32_t i = 0; i < count; i++ ) {

		if ( !grids_marked ( children, i ) )
			continue;

		const int32_t inner [ 3 ] = { place [ 0 ] + ( ( i >> ( bits * 2 ) ) << shift ), place [ 1 ] + ( ( i >> bits & within ) << shift ), place [ 2 ] + ( ( i & within ) << shift ) };

		if ( !( bits == 5 ? grids_branch ( file, inner, 4, out ) : grids_leaf ( file, inner, out ) ) )
			return false;

	}

	return true;

}

bool models::grids_leaf ( grids_file& file, const int32_t* place, grid& out ) {

	uint64_t key = grids_key ( place [ 0 ] >> 3, place [ 1 ] >> 3, place [ 2 ] >> 3 );
	grid_block made;

	if ( !grids_take ( file, GRIDS_BLOCK / 8 ) )
		return false;

	if ( out.blocks.count ( ) >= GRIDS_BLOCKS_MOST )
		return grids_fail ( file, "a grid has too many blocks" );

	if ( out.block_of.has ( key ) )
		return grids_fail ( file, "a grid has two blocks in one place" );

	for ( int32_t k = 0; k < 3; k++ )
		made.place [ k ] = place [ k ] >> 3;

	out.block_of.set ( key, out.blocks.count ( ) );
	out.blocks.push ( made );

	return true;

}

bool models::grids_values ( grids_file& file, const uint8_t* mask, int32_t count, float beyond ) {

	const uint8_t* told = grids_take ( file, 1 );

	if ( !told || *told > static_cast < uint8_t > ( grid_filling::ALL ) )
		return grids_fail ( file, "a grid is damaged" );

	grid_filling filling = static_cast < grid_filling > ( *told );
	bool two = filling == grid_filling::CHOSEN_TWO_VALUES;
	bool one = two || filling == grid_filling::ONE_VALUE || filling == grid_filling::CHOSEN_ONE_VALUE;
	bool chosen = two || filling == grid_filling::CHOSEN || filling == grid_filling::CHOSEN_ONE_VALUE;
	const uint8_t* first = one ? grids_take ( file, file.width ) : nullptr;
	const uint8_t* second = two ? grids_take ( file, file.width ) : nullptr;
	const uint8_t* choice = chosen ? grids_take ( file, count / 8 ) : nullptr;
	float others [ 2 ] = { filling == grid_filling::BEYOND ? beyond : -beyond, beyond };

	if ( !file.problem.empty ( ) )
		return false;

	if ( first )
		others [ 0 ] = grids_number ( first, file.width );

	if ( second )
		others [ 1 ] = grids_number ( second, file.width );

	bool masked = ( file.packing & GRIDS_MASKED ) != 0 && filling != grid_filling::ALL;
	int32_t kept = masked ? grids_marks ( mask, count ) : count;
	int32_t width = file.halved ? 2 : file.width;

	if ( ( kept > 0 || !file.halved ) && !grids_unpack ( file, static_cast < int64_t > ( kept ) * width ) )
		return false;

	file.numbers.resize ( count );

	for ( int32_t i = 0, next = 0; i < count; i++ ) {

		float value = !masked || grids_marked ( mask, i ) ? grids_number ( file.plain.data ( ) + next++ * width, width ) : others [ choice && grids_marked ( choice, i ) ? 1 : 0 ];

		file.numbers [ i ] = stock::is_finite ( value ) ? value : beyond;

	}

	return true;

}

bool models::grids_unpack ( grids_file& file, int64_t wanted ) {

	bool packed = ( file.packing & ( GRIDS_ZIPPED | GRIDS_CHUNKED ) ) != 0;
	int64_t length = packed ? grids_long ( file ) : -wanted;
	bool plain = length <= 0;

	if ( !file.problem.empty ( ) || ( plain && length != -wanted ) )
		return grids_fail ( file, "a grid is damaged" );

	const uint8_t* from = grids_take ( file, plain ? wanted : length );

	if ( !from )
		return false;

	file.plain.clear ( );

	if ( plain )
		file.plain.add ( from, static_cast < int32_t > ( wanted ) );
	else if ( ( file.packing & GRIDS_CHUNKED ) != 0 ? !chunk_open ( from, length, wanted, file.plain ) : stock::inflate_zlib ( from, length, file.plain, wanted ) != stock::inflate_error::NONE )
		return grids_fail ( file, "a grid is damaged, or packed in a way that Lathe does not read" );

	return file.plain.count ( ) == wanted || grids_fail ( file, "a grid is damaged" );

}

float models::grids_number ( const uint8_t* at, int32_t width ) {

	float narrow = 0.0f;
	double wide = 0.0;

	if ( width == 2 )
		return stock::half_to_float ( stock::read_le16 ( at ) );

	if ( width == 4 ) {

		stock::bytes_copy ( &narrow, at, 4 );

		return narrow;

	}

	stock::bytes_copy ( &wide, at, 8 );

	return static_cast < float > ( wide );

}

bool models::grids_marked ( const uint8_t* mask, int32_t index ) {

	return ( mask [ index >> 3 ] >> ( index & 7 ) & 1 ) != 0;

}

int32_t models::grids_marks ( const uint8_t* mask, int32_t count ) {

	int32_t found = 0;

	for ( int32_t i = 0; i < count; i++ )
		found += grids_marked ( mask, i ) ? 1 : 0;

	return found;

}

bool models::grids_near ( const int32_t* place, int32_t side ) {

	for ( int32_t k = 0; k < 3; k++ )
		if ( place [ k ] < -GRIDS_FAR || place [ k ] > GRIDS_FAR - side || ( place [ k ] & ( side - 1 ) ) != 0 )
			return false;

	return true;

}

uint64_t models::grids_key ( int32_t x, int32_t y, int32_t z ) {

	uint64_t low = 0x1FFFFF;

	return ( static_cast < uint64_t > ( x ) & low ) << 42 | ( static_cast < uint64_t > ( y ) & low ) << 21 | ( static_cast < uint64_t > ( z ) & low );

}

float models::grids_filling ( const grid& in, int32_t x, int32_t y, int32_t z ) {

	const float* found = in.small_tiles.find ( grids_key ( x, y, z ) );

	if ( !found )
		found = in.large_tiles.find ( grids_key ( x >> 4, y >> 4, z >> 4 ) );

	if ( !found )
		found = in.root_tiles.find ( grids_key ( x >> 9, y >> 9, z >> 9 ) );

	return found ? *found : in.beyond;

}