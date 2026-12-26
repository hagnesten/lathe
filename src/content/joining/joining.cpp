#include "content/joining/joining.h"
#include "content/cooking/cache/cache.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/codecs/hex/hex.h"
#include "stock/codecs/sha/sha.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

stock::text content::joining_place ( const stock::text& root, const stock::text& path ) {

	stock::text relative;

	if ( root.empty ( ) || !stock::path_within ( path, stock::path_normalize ( root ), relative ) )
		return stock::text ( );

	return stock::path_join ( stock::path_join ( root, JOINING_FOLDER ), relative );

}

bool content::joining_reads ( const stock::text& path ) {

	stock::text ending = stock::path_extension ( path );

	return ending == "scene" || ending == "material";

}

bool content::joining_scene ( const stock::list < uint8_t >& bytes ) {

	int32_t size = stock::length ( JOINING_SCENE );

	return bytes.count ( ) > size && stock::bytes_equal ( bytes.data ( ), JOINING_SCENE, size );

}

stock::text content::joining_sum ( const stock::list < uint8_t >& bytes ) {

	uint8_t sum [ 32 ] = { };

	stock::sha256_of ( bytes.data ( ), bytes.count ( ), sum );

	return stock::hex_write ( sum, 32 );

}

content::parcel_state content::joining_judge ( const import_site& site, const stock::text& path, const stock::list < uint8_t >& mine, const stock::list < uint8_t >& theirs, joined_outcome& out ) {

	stock::text place = joining_place ( site.root, path );
	stock::list < uint8_t > base;
	stock::text plain [ 3 ];
	stock::text joined;

	if ( place.empty ( ) )
		return parcel_state::DIFFERENT;

	if ( !joining_reads ( path ) ) {

		if ( os::file_load ( stock::writer ( ).add ( place ).add ( JOINING_SUM ).take ( ), base ) != os::file_error::NONE )
			return parcel_state::DIFFERENT;

		stock::text known ( reinterpret_cast < const char* > ( base.data ( ) ), base.count ( ) );

		return known == joining_sum ( mine ) ? parcel_state::NEWER : known == joining_sum ( theirs ) ? parcel_state::OWN : parcel_state::DIFFERENT;

	}

	if ( os::file_load ( place, base ) != os::file_error::NONE )
		return parcel_state::DIFFERENT;

	if ( base.count ( ) == mine.count ( ) && stock::bytes_equal ( base.data ( ), mine.data ( ), mine.count ( ) ) )
		return parcel_state::NEWER;

	if ( base.count ( ) == theirs.count ( ) && stock::bytes_equal ( base.data ( ), theirs.data ( ), theirs.count ( ) ) )
		return parcel_state::OWN;

	if ( !joining_plain ( site, base, plain [ 0 ] ) || !joining_plain ( site, mine, plain [ 1 ] ) || !joining_plain ( site, theirs, plain [ 2 ] ) )
		return parcel_state::DIFFERENT;

	out.kept = joining_texts ( plain [ 0 ], plain [ 1 ], plain [ 2 ], site.clash == import_clash::TAKE, joined );
	out.bytes.clear ( );
	out.bytes.add ( reinterpret_cast < const uint8_t* > ( joined.get ( ) ), joined.size ( ) );

	if ( !joining_plain ( site, out.bytes, plain [ 0 ] ) )
		return parcel_state::DIFFERENT;

	out.joined = true;
	out.bytes.clear ( );
	out.bytes.add ( reinterpret_cast < const uint8_t* > ( plain [ 0 ].get ( ) ), plain [ 0 ].size ( ) );

	return plain [ 0 ] == plain [ 1 ] ? parcel_state::OWN : parcel_state::JOINED;

}

void content::joining_keep ( const import_site& site, const stock::text& path, const stock::list < uint8_t >& theirs ) {

	stock::text place = joining_place ( site.root, path );

	if ( place.empty ( ) || theirs.count ( ) > JOINING_BYTES_MOST )
		return;

	cache_ignore ( stock::path_join ( site.root, JOINING_FOLDER ) );

	if ( !os::folder_ready ( stock::path_parent ( place ) ) )
		return;

	if ( joining_reads ( path ) ) {

		os::file_replace ( place, theirs.data ( ), theirs.count ( ), false );

		return;

	}

	stock::text sum = joining_sum ( theirs );

	os::file_replace ( stock::writer ( ).add ( place ).add ( JOINING_SUM ).take ( ), sum.get ( ), sum.size ( ), false );

}

bool content::joining_plain ( const import_site& site, const stock::list < uint8_t >& from, stock::text& out ) {

	stock::text text ( reinterpret_cast < const char* > ( from.data ( ) ), from.count ( ) );

	if ( !text.starts ( JOINING_LINES ) )
		return false;

	if ( joining_scene ( from ) && site.plain )
		return site.plain ( site.plain_given, text, out );

	out = text;

	return true;

}

void content::joining_split ( const stock::text& from, bool scene, joint_text& out ) {

	int32_t start = 0;

	while ( start < from.size ( ) ) {

		int32_t end = start;

		while ( end < from.size ( ) && from [ end ] != '\n' )
			end++;

		int32_t stop = end > start && from [ end - 1 ] == '\r' ? end - 1 : end;

		if ( stop > start )
			joining_line ( from.part ( start, stop - start ), scene, out );

		start = end + 1;

	}

}

void content::joining_line ( const stock::text& line, bool scene, joint_text& out ) {

	int32_t first = 0;

	while ( first < line.size ( ) && line [ first ] != ' ' )
		first++;

	int32_t second = first + 1;

	while ( second < line.size ( ) && line [ second ] != ' ' )
		second++;

	stock::text name;
	stock::text part;
	stock::text key;

	if ( scene ) {

		if ( line [ 0 ] != '@' || first >= line.size ( ) ) {

			out.loose.push ( line );

			return;

		}

		int32_t dot = first + 1;

		while ( dot < second && line [ dot ] != '.' )
			dot++;

		name = line.part ( 0, first );
		part = line.part ( first + 1, dot - first - 1 );
		key = line.part ( first + 1, stock::min ( second, line.size ( ) ) - first - 1 );

	} else {

		key = line.part ( 0, line.starts ( "set " ) || line.starts ( "setting " ) || line.starts ( "note " ) ? stock::min ( second, line.size ( ) ) : first );

	}

	const int32_t* known = out.places.find ( name );
	int32_t place = known ? *known : out.entities.count ( );

	if ( !known ) {

		out.places.set ( name, place );
		out.entities.emplace ( ).name = name;

	}

	joint_entity& one = out.entities [ place ];
	int32_t at = 0;

	while ( at < one.parts.count ( ) && !( one.parts [ at ].name == part ) )
		at++;

	if ( at == one.parts.count ( ) )
		one.parts.emplace ( ).name = part;

	stock::list < joint_field >& fields = one.parts [ at ].fields;

	if ( key == "parent.entity" && second < line.size ( ) )
		one.parent = line.part ( second + 1, line.size ( ) - second - 1 );

	for ( joint_field& field : fields ) {

		if ( !( field.key == key ) )
			continue;

		field.line = stock::writer ( ).add ( field.line ).letter ( '\n' ).add ( line ).take ( );

		return;

	}

	fields.push ( { key, line } );

}

const content::joint_entity* content::joining_find ( const joint_text& in, const stock::text& name ) {

	const int32_t* place = in.places.find ( name );

	return place ? &in.entities [ *place ] : nullptr;

}

const content::joint_part* content::joining_part ( const joint_entity* in, const stock::text& name ) {

	for ( int32_t i = 0; in && i < in->parts.count ( ); i++ )
		if ( in->parts [ i ].name == name )
			return &in->parts [ i ];

	return nullptr;

}

const content::joint_field* content::joining_field ( const joint_part* in, const stock::text& key ) {

	for ( int32_t i = 0; in && i < in->fields.count ( ); i++ )
		if ( in->fields [ i ].key == key )
			return &in->fields [ i ];

	return nullptr;

}

bool content::joining_equal ( const joint_part& one, const joint_part& two ) {

	if ( one.fields.count ( ) != two.fields.count ( ) )
		return false;

	for ( const joint_field& field : one.fields ) {

		const joint_field* other = joining_field ( &two, field.key );

		if ( !other || !( other->line == field.line ) )
			return false;

	}

	return true;

}

void content::joining_leaving ( const joint_text& base, const joint_text& mine, const joint_text& theirs, stock::list < uint8_t >& out ) {

	stock::list < int32_t > staying;

	out.fill ( mine.entities.count ( ), 0 );

	for ( int32_t i = 0; i < mine.entities.count ( ); i++ ) {

		const joint_entity& one = mine.entities [ i ];
		const joint_entity* before = joining_find ( base, one.name );
		bool leaves = before && !joining_find ( theirs, one.name ) && before->parts.count ( ) == one.parts.count ( );

		for ( int32_t p = 0; leaves && p < one.parts.count ( ); p++ ) {

			const joint_part* other = joining_part ( before, one.parts [ p ].name );

			leaves = other && joining_equal ( one.parts [ p ], *other );

		}

		out [ i ] = leaves ? 1 : 0;

		if ( !leaves )
			staying.push ( i );

	}

	while ( !staying.empty ( ) ) {

		const int32_t* above = mine.places.find ( mine.entities [ staying.back ( ) ].parent );

		staying.pop ( );

		if ( !above || !out [ *above ] )
			continue;

		out [ *above ] = 0;
		staying.push ( *above );

	}

}

int32_t content::joining_fields ( const joint_part* base, const joint_part& mine, const joint_part& theirs, bool take, stock::list < stock::text >& out ) {

	int32_t kept = 0;

	for ( const joint_field& field : mine.fields ) {

		const joint_field* before = joining_field ( base, field.key );
		const joint_field* after = joining_field ( &theirs, field.key );
		bool still = before && before->line == field.line;

		if ( !after ) {

			if ( !still )
				out.push ( field.line );

			continue;

		}

		bool changed = !before || !( before->line == after->line );
		bool clashes = changed && !still && !( after->line == field.line );

		out.push ( changed && ( still || ( clashes && take ) ) ? after->line : field.line );
		kept += clashes && !take ? 1 : 0;

	}

	for ( const joint_field& field : theirs.fields )
		if ( !joining_field ( &mine, field.key ) && !joining_field ( base, field.key ) )
			out.push ( field.line );

	return kept;

}

int32_t content::joining_entity ( const joint_entity* base, const joint_entity& mine, const joint_entity& theirs, bool take, stock::list < stock::text >& out ) {

	int32_t kept = 0;

	for ( const joint_part& part : mine.parts ) {

		const joint_part* before = joining_part ( base, part.name );
		const joint_part* after = joining_part ( &theirs, part.name );

		if ( after ) {

			kept += joining_fields ( before, part, *after, take, out );

			continue;

		}

		if ( before && ( take || joining_equal ( part, *before ) ) )
			continue;

		kept += before ? 1 : 0;

		for ( const joint_field& field : part.fields )
			out.push ( field.line );

	}

	for ( const joint_part& part : theirs.parts ) {

		const joint_part* before = joining_part ( base, part.name );

		if ( joining_part ( &mine, part.name ) )
			continue;

		if ( before && !( take && !joining_equal ( part, *before ) ) ) {

			kept += joining_equal ( part, *before ) ? 0 : 1;

			continue;

		}

		for ( const joint_field& field : part.fields )
			out.push ( field.line );

	}

	return kept;

}

void content::joining_whole ( const joint_entity& from, stock::list < stock::text >& out ) {

	for ( const joint_part& part : from.parts )
		for ( const joint_field& field : part.fields )
			out.push ( field.line );

}

int32_t content::joining_texts ( const stock::text& base, const stock::text& mine, const stock::text& theirs, bool take, stock::text& out ) {

	bool scene = theirs.starts ( JOINING_SCENE );
	joint_text sides [ 3 ];
	stock::group < stock::text > known;
	stock::group < stock::text > there;
	stock::list < stock::text > lines;
	stock::list < uint8_t > leaving;
	stock::list < int32_t > fresh;
	stock::writer made;
	int32_t kept = 0;
	bool moved = true;

	joining_split ( base, scene, sides [ 0 ] );
	joining_split ( mine, scene, sides [ 1 ] );
	joining_split ( theirs, scene, sides [ 2 ] );
	joining_leaving ( sides [ 0 ], sides [ 1 ], sides [ 2 ], leaving );

	for ( const stock::text& line : sides [ 1 ].loose ) {

		known.add ( line );
		lines.push ( line );

	}

	for ( const stock::text& line : sides [ 0 ].loose )
		known.add ( line );

	for ( const stock::text& line : sides [ 2 ].loose )
		if ( known.add ( line ) )
			lines.push ( line );

	for ( int32_t i = 0; i < sides [ 1 ].entities.count ( ); i++ ) {

		const joint_entity& one = sides [ 1 ].entities [ i ];
		const joint_entity* before = joining_find ( sides [ 0 ], one.name );
		const joint_entity* after = joining_find ( sides [ 2 ], one.name );

		if ( leaving [ i ] )
			continue;

		there.add ( one.name );

		if ( after ) {

			kept += joining_entity ( before, one, *after, take, lines );

			continue;

		}

		kept += before ? 1 : 0;
		joining_whole ( one, lines );

	}

	for ( int32_t i = 0; i < sides [ 2 ].entities.count ( ); i++ )
		if ( !joining_find ( sides [ 1 ], sides [ 2 ].entities [ i ].name ) && !joining_find ( sides [ 0 ], sides [ 2 ].entities [ i ].name ) )
			fresh.push ( i );

	while ( moved && !fresh.empty ( ) ) {

		stock::list < int32_t > waiting;

		moved = false;

		for ( int32_t i : fresh ) {

			const joint_entity& one = sides [ 2 ].entities [ i ];

			if ( !one.parent.empty ( ) && !there.has ( one.parent ) ) {

				waiting.push ( i );

				continue;

			}

			joining_whole ( one, lines );
			there.add ( one.name );
			moved = true;

		}

		fresh = stock::move ( waiting );

	}

	kept += fresh.count ( );

	for ( const stock::text& line : lines )
		made.add ( line ).letter ( '\n' );

	out = made.take ( );

	return kept;

}