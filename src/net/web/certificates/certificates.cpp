#include "net/web/certificates/certificates.h"
#include "os/network/addresses/addresses.h"
#include "stock/codecs/base64/base64.h"
#include "stock/memory/bytes/bytes.h"
#include "os/network/trusted/trusted.h"

net::certificate_range net::certificate_where ( const certificate& of, const stock::der_piece& piece ) {

	return { static_cast < int32_t > ( piece.whole - of.bytes.data ( ) ), piece.whole_size };

}

bool net::certificate_same ( const certificate& a, const certificate_range& at_a, const certificate& b, const certificate_range& at_b ) {

	return at_a.size == at_b.size && stock::bytes_equal ( a.bytes.data ( ) + at_a.at, b.bytes.data ( ) + at_b.at, at_a.size );

}

bool net::certificate_read ( const uint8_t* bytes, int32_t size, certificate& out ) {

	out = certificate ( );
	out.bytes.add ( bytes, size );

	stock::der_reader outer ( out.bytes.data ( ), size );
	stock::der_piece whole;
	stock::der_piece body;
	stock::der_piece how;
	stock::der_piece again;
	stock::der_piece signature;
	stock::der_piece piece;
	const uint8_t* bits = nullptr;
	int32_t version = 0;

	if ( !outer.take ( DER_SEQUENCE, whole ) || outer.more ( ) )
		return false;

	stock::der_reader parts ( whole );

	if ( !parts.take ( DER_SEQUENCE, body ) || !parts.take ( DER_SEQUENCE, how ) || !parts.take ( DER_BITS, signature ) || parts.more ( ) )
		return false;

	if ( !stock::der_whole_bits ( signature, bits, out.signature.size ) || !certificate_signed_how ( how, out ) )
		return false;

	out.signature.at = static_cast < int32_t > ( bits - out.bytes.data ( ) );
	out.body = certificate_where ( out, body );

	stock::der_reader inside ( body );

	if ( inside.given ( DER_NESTED, piece ) ) {

		stock::der_reader numbered ( piece );

		if ( !numbered.take ( DER_INTEGER, piece ) || numbered.more ( ) || !stock::der_small ( piece, version ) || version > 2 )
			return false;

	}

	if ( !inside.take ( DER_INTEGER, piece ) || !inside.take ( DER_SEQUENCE, again ) )
		return false;

	if ( again.whole_size != how.whole_size || !stock::bytes_equal ( again.whole, how.whole, how.whole_size ) )
		return false;

	if ( !inside.take ( DER_SEQUENCE, piece ) )
		return false;

	out.issuer = certificate_where ( out, piece );

	if ( !certificate_dates ( inside, out ) || !inside.take ( DER_SEQUENCE, piece ) )
		return false;

	out.subject = certificate_where ( out, piece );

	if ( !inside.take ( DER_SEQUENCE, piece ) || !certificate_public ( piece, out ) )
		return false;

	inside.given ( DER_CHOICE | 1, piece );
	inside.given ( DER_CHOICE | 2, piece );

	if ( !inside.given ( DER_NESTED | 3, piece ) )
		return !inside.more ( );

	stock::der_reader wrapped ( piece );
	stock::der_piece extensions;

	if ( version != 2 || inside.more ( ) || !wrapped.take ( DER_SEQUENCE, extensions ) || wrapped.more ( ) )
		return false;

	stock::der_reader each ( extensions );

	while ( each.more ( ) ) {

		stock::der_piece one;
		stock::der_piece name;
		stock::der_piece critical;
		stock::der_piece value;

		if ( !each.take ( DER_SEQUENCE, one ) )
			return false;

		stock::der_reader fields ( one );

		if ( !fields.take ( DER_OBJECT, name ) )
			return false;

		bool must = fields.given ( DER_BOOLEAN, critical ) && critical.size == 1 && critical.bytes [ 0 ] != 0;

		if ( !fields.take ( DER_BYTES, value ) || fields.more ( ) || !certificate_extension ( name, must, value, out ) )
			return false;

	}

	return true;

}

bool net::certificate_dates ( stock::der_reader& body, certificate& out ) {

	stock::der_piece piece;

	if ( !body.take ( DER_SEQUENCE, piece ) )
		return false;

	stock::der_reader dates ( piece );
	stock::der_piece from;
	stock::der_piece until;

	return dates.next ( from ) && dates.next ( until ) && !dates.more ( ) && stock::der_time ( from, out.from ) && stock::der_time ( until, out.until );

}

bool net::certificate_public ( const stock::der_piece& given, certificate& out ) {

	stock::der_reader fields ( given );
	stock::der_piece how;
	stock::der_piece held;
	stock::der_piece kind;
	stock::der_piece facts;
	const uint8_t* bits = nullptr;

	if ( !fields.take ( DER_SEQUENCE, how ) || !fields.take ( DER_BITS, held ) || fields.more ( ) || !stock::der_whole_bits ( held, bits, out.key.size ) )
		return false;

	stock::der_reader inside ( how );

	if ( !inside.take ( DER_OBJECT, kind ) )
		return false;

	out.key.at = static_cast < int32_t > ( bits - out.bytes.data ( ) );

	if ( kind.is ( "1.2.840.113549.1.1.1" ) ) {

		out.key_kind = certificate_key::RSA;
		out.strong = certificate_strong ( bits, out.key.size );
		return true;

	}

	if ( !kind.is ( "1.2.840.10045.2.1" ) || !inside.take ( DER_OBJECT, facts ) )
		return false;

	out.key_kind = facts.is ( "1.3.132.0.34" ) ? certificate_key::P384 : certificate_key::P256;

	return facts.is ( "1.3.132.0.34" ) || facts.is ( "1.2.840.10045.3.1.7" );

}

bool net::certificate_strong ( const uint8_t* key, int32_t size ) {

	stock::der_reader outer ( key, size );
	stock::der_piece piece;
	const uint8_t* value = nullptr;
	int32_t bytes = 0;

	if ( !outer.take ( DER_SEQUENCE, piece ) )
		return false;

	stock::der_reader pair ( piece );

	return pair.next ( piece ) && stock::der_number ( piece, value, bytes ) && bytes * 8 >= CERTIFICATES_RSA_BITS_LEAST;

}

bool net::certificate_signed_how ( const stock::der_piece& given, certificate& out ) {

	const char* plain [ 3 ] = { "1.2.840.113549.1.1.11", "1.2.840.113549.1.1.12", "1.2.840.113549.1.1.13" };
	const char* curved [ 3 ] = { "1.2.840.10045.4.3.2", "1.2.840.10045.4.3.3", "1.2.840.10045.4.3.4" };
	const char* digests [ 3 ] = { "2.16.840.1.101.3.4.2.1", "2.16.840.1.101.3.4.2.2", "2.16.840.1.101.3.4.2.3" };
	stock::der_reader fields ( given );
	stock::der_piece name;
	stock::der_piece facts;
	stock::der_piece piece;

	if ( !fields.take ( DER_OBJECT, name ) )
		return false;

	for ( int32_t i = 0; i < 3; i++ ) {

		if ( !name.is ( plain [ i ] ) && !name.is ( curved [ i ] ) )
			continue;

		out.digest = static_cast < stock::digest_kind > ( i );
		out.signed_with = name.is ( plain [ i ] ) ? certificate_signature::RSA_PLAIN : certificate_signature::CURVE;

	}

	if ( !name.is ( "1.2.840.113549.1.1.10" ) || !fields.take ( DER_SEQUENCE, facts ) )
		return true;

	stock::der_reader inside ( facts );

	if ( !inside.given ( DER_NESTED, piece ) )
		return true;

	stock::der_reader wrapped ( piece );

	if ( !wrapped.take ( DER_SEQUENCE, piece ) )
		return false;

	stock::der_reader digest ( piece );

	if ( !digest.take ( DER_OBJECT, piece ) )
		return false;

	for ( int32_t i = 0; i < 3; i++ ) {

		if ( !piece.is ( digests [ i ] ) )
			continue;

		out.digest = static_cast < stock::digest_kind > ( i );
		out.signed_with = certificate_signature::RSA_SALTED;

	}

	return true;

}

bool net::certificate_extension ( const stock::der_piece& name, bool critical, const stock::der_piece& value, certificate& out ) {

	stock::der_reader outer ( value );
	stock::der_piece piece;

	if ( name.is ( "2.5.29.17" ) )
		return certificate_names ( value, out );

	if ( name.is ( "2.5.29.30" ) )
		return certificate_limits ( value, out );

	if ( name.is ( "2.5.29.15" ) ) {

		if ( !outer.take ( DER_BITS, piece ) || piece.size < 2 )
			return false;

		out.uses = piece.bytes [ 1 ];
		return true;

	}

	if ( name.is ( "2.5.29.19" ) ) {

		if ( !outer.take ( DER_SEQUENCE, piece ) )
			return false;

		stock::der_reader fields ( piece );

		out.authority = fields.given ( DER_BOOLEAN, piece ) && piece.size == 1 && piece.bytes [ 0 ] != 0;

		return !fields.more ( ) || ( fields.take ( DER_INTEGER, piece ) && stock::der_small ( piece, out.below_most ) );

	}

	if ( name.is ( "2.5.29.37" ) ) {

		if ( !outer.take ( DER_SEQUENCE, piece ) )
			return false;

		stock::der_reader each ( piece );

		out.for_servers = false;

		while ( each.more ( ) ) {

			if ( !each.take ( DER_OBJECT, piece ) )
				return false;

			out.for_servers = out.for_servers || piece.is ( "1.3.6.1.5.5.7.3.1" ) || piece.is ( "2.5.29.37.0" );

		}

		return true;

	}

	return !critical || name.is ( "2.5.29.32" );

}

bool net::certificate_name_take ( const stock::der_piece& from, stock::list < stock::text >& out ) {

	for ( int32_t i = 0; i < from.size; i++ )
		if ( from.bytes [ i ] <= ' ' || from.bytes [ i ] > '~' )
			return false;

	out.push ( stock::text ( reinterpret_cast < const char* > ( from.bytes ), from.size ) );

	return true;

}

bool net::certificate_names ( const stock::der_piece& value, certificate& out ) {

	stock::der_reader outer ( value );
	stock::der_piece piece;

	if ( !outer.take ( DER_SEQUENCE, piece ) )
		return false;

	stock::der_reader each ( piece );

	while ( each.more ( ) ) {

		if ( !each.next ( piece ) || out.names.count ( ) + out.addresses.count ( ) == CERTIFICATES_NAMES_MOST )
			return false;

		if ( piece.tag == ( DER_CHOICE | 2 ) && !certificate_name_take ( piece, out.names ) )
			return false;

		if ( piece.tag != ( DER_CHOICE | 7 ) || ( piece.size != 4 && piece.size != 16 ) )
			continue;

		os::net_address address;

		address.family = piece.size == 4 ? os::address_family::V4 : os::address_family::V6;
		stock::bytes_copy ( address.bytes, piece.bytes, piece.size );
		out.addresses.push ( os::address_print ( address ) );

	}

	return true;

}

bool net::certificate_limits ( const stock::der_piece& value, certificate& out ) {

	stock::der_reader outer ( value );
	stock::der_piece piece;

	if ( !outer.take ( DER_SEQUENCE, piece ) )
		return false;

	stock::der_reader both ( piece );

	out.limited = true;

	while ( both.more ( ) ) {

		stock::der_piece side;

		if ( !both.next ( side ) )
			return false;

		stock::der_reader each ( side );

		while ( each.more ( ) ) {

			if ( !each.take ( DER_SEQUENCE, piece ) )
				return false;

			stock::der_reader inside ( piece );

			if ( !inside.next ( piece ) || out.only_under.count ( ) + out.never_under.count ( ) == CERTIFICATES_NAMES_MOST )
				return false;

			if ( piece.tag == ( DER_CHOICE | 2 ) && !certificate_name_take ( piece, side.tag == DER_NESTED ? out.only_under : out.never_under ) )
				return false;

		}

	}

	return true;

}

bool net::certificate_verify ( const certificate& by, certificate_signature how, stock::digest_kind kind, const uint8_t* message, int64_t message_size, const uint8_t* signature, int32_t size ) {

	const uint8_t* key = by.bytes.data ( ) + by.key.at;
	uint8_t digest [ SHA512_SIZE ] = { };
	const uint8_t* first = nullptr;
	const uint8_t* second = nullptr;
	int32_t first_size = 0;
	int32_t second_size = 0;
	bool curved = how == certificate_signature::CURVE;
	stock::der_reader outer ( curved ? signature : key, curved ? size : by.key.size );
	stock::der_piece piece;

	if ( how == certificate_signature::UNKNOWN || curved != ( by.key_kind != certificate_key::RSA ) )
		return false;

	if ( !outer.take ( DER_SEQUENCE, piece ) || outer.more ( ) )
		return false;

	stock::der_reader pair ( piece );

	if ( !pair.next ( piece ) || !stock::der_number ( piece, first, first_size ) || !pair.next ( piece ) || !stock::der_number ( piece, second, second_size ) || pair.more ( ) )
		return false;

	stock::signing_digest ( kind, message, message_size, digest );

	if ( !curved ) {

		stock::rsa_key with;

		if ( !stock::signing_key ( first, first_size, second, second_size, with ) )
			return false;

		return how == certificate_signature::RSA_PLAIN ? stock::signing_plain ( with, kind, digest, signature, size ) : stock::signing_salted ( with, kind, digest, signature, size );

	}

	stock::curve on;
	stock::curve_point point;
	stock::modular_number r;
	stock::modular_number s;

	stock::curves_make ( by.key_kind == certificate_key::P256 ? stock::curve_kind::P256 : stock::curve_kind::P384, on );

	return stock::curves_read ( on, key, by.key.size, point ) && stock::modular_load ( first, first_size, r ) && stock::modular_load ( second, second_size, s ) && stock::curves_verify ( on, point, digest, stock::signing_digest_size ( kind ), r, s );

}

bool net::certificate_name_fits ( const stock::text& pattern, const stock::text& name ) {

	int32_t dot = name.find ( "." );

	if ( stock::equal_folded ( pattern.get ( ), name.get ( ) ) )
		return true;

	return pattern.starts ( "*." ) && pattern.find ( ".", 2 ) > 2 && dot > 0 && stock::equal_folded ( pattern.get ( ) + 1, name.get ( ) + dot );

}

bool net::certificate_name_under ( const stock::text& name, const stock::text& above ) {

	int32_t before = name.size ( ) - above.size ( );

	if ( before < 0 || !stock::equal_folded ( name.get ( ) + before, above.get ( ) ) )
		return false;

	return before == 0 || above.empty ( ) || above [ 0 ] == '.' || name [ before - 1 ] == '.';

}

bool net::certificate_serves ( const certificate& of, const stock::text& name ) {

	os::net_address address;

	if ( os::address_parse ( name.get ( ), address ) ) {

		stock::text wanted = os::address_print ( address );

		for ( const stock::text& one : of.addresses )
			if ( one == wanted )
				return true;

		return false;

	}

	for ( const stock::text& one : of.names )
		if ( certificate_name_fits ( one, name ) )
			return true;

	return false;

}

bool net::certificate_allows ( const certificate& authority, const certificate& leaf ) {

	if ( authority.limited && !leaf.addresses.empty ( ) )
		return false;

	for ( const stock::text& name : leaf.names ) {

		bool under = authority.only_under.empty ( );

		for ( const stock::text& one : authority.only_under )
			under = under || certificate_name_under ( name, one );

		for ( const stock::text& one : authority.never_under )
			under = under && !certificate_name_under ( name, one );

		if ( !under )
			return false;

	}

	return true;

}

bool net::certificate_signs ( const certificate& authority, const certificate& below, int32_t between, int64_t now ) {

	if ( !certificate_same ( authority, authority.subject, below, below.issuer ) || !authority.authority || ( authority.uses & CERTIFICATES_USE_SIGNS_CERTIFICATES ) == 0 || !authority.for_servers || !authority.strong )
		return false;

	if ( ( authority.below_most >= 0 && between > authority.below_most ) || now < authority.from || now > authority.until )
		return false;

	return certificate_verify ( authority, below.signed_with, below.digest, below.bytes.data ( ) + below.body.at, below.body.size, below.bytes.data ( ) + below.signature.at, below.signature.size );

}

bool net::certificate_climb ( const stock::list < certificate >& chain, const stock::list < certificate >& roots, int32_t at, int32_t depth, uint32_t used, int64_t now, int32_t& checks ) {

	const certificate& here = chain [ at ];

	for ( const certificate& root : roots ) {

		if ( !certificate_same ( root, root.subject, here, here.issuer ) || !certificate_allows ( root, chain [ 0 ] ) )
			continue;

		if ( ++checks > CERTIFICATES_CHECKS_MOST )
			return false;

		if ( certificate_signs ( root, here, depth, now ) )
			return true;

	}

	for ( int32_t i = 1; i < chain.count ( ) && depth < CERTIFICATES_CHAIN_MOST; i++ ) {

		if ( ( used >> i & 1 ) != 0 || !certificate_same ( chain [ i ], chain [ i ].subject, here, here.issuer ) || !certificate_allows ( chain [ i ], chain [ 0 ] ) )
			continue;

		if ( ++checks > CERTIFICATES_CHECKS_MOST )
			return false;

		if ( certificate_signs ( chain [ i ], here, depth, now ) && certificate_climb ( chain, roots, i, depth + 1, used | ( 1u << i ), now, checks ) )
			return true;

	}

	return false;

}

net::certificate_fault net::certificate_chain ( const stock::list < certificate >& chain, const stock::list < certificate >& roots, const stock::text& name, int64_t now ) {

	int32_t checks = 0;

	if ( chain.empty ( ) || chain.count ( ) > CERTIFICATES_CHAIN_MOST )
		return certificate_fault::DAMAGED;

	const certificate& leaf = chain [ 0 ];

	if ( !certificate_serves ( leaf, name ) )
		return certificate_fault::OTHER_NAME;

	if ( now > leaf.until )
		return certificate_fault::EXPIRED;

	if ( now < leaf.from )
		return certificate_fault::EARLY;

	if ( !leaf.for_servers )
		return certificate_fault::OTHER_USE;

	if ( !leaf.strong )
		return certificate_fault::WEAK;

	for ( const certificate& root : roots )
		if ( root.bytes.count ( ) == leaf.bytes.count ( ) && stock::bytes_equal ( root.bytes.data ( ), leaf.bytes.data ( ), leaf.bytes.count ( ) ) )
			return certificate_fault::NONE;

	return certificate_climb ( chain, roots, 0, 0, 1, now, checks ) ? certificate_fault::NONE : certificate_fault::UNTRUSTED;

}

const char* net::certificate_fault_name ( certificate_fault fault ) {

	switch ( fault ) {

		case certificate_fault::NONE:
			return "";

		case certificate_fault::DAMAGED:
			return "its certificate is damaged";

		case certificate_fault::EXPIRED:
			return "its certificate has expired";

		case certificate_fault::EARLY:
			return "its certificate is not valid yet";

		case certificate_fault::OTHER_NAME:
			return "its certificate is for another name";

		case certificate_fault::OTHER_USE:
			return "its certificate is not for servers";

		case certificate_fault::WEAK:
			return "the key of its certificate is too short to be safe";

		case certificate_fault::UNTRUSTED:
			return "nobody this computer trusts has signed its certificate";

	}

	return "";

}

void net::certificate_trusted ( const stock::list < certificate >& chain, stock::list < certificate >& out ) {

	stock::list < os::trusted_piece > pieces;
	stock::list < uint8_t > letters;

	for ( const certificate& one : chain ) {

		os::trusted_piece& piece = pieces.emplace ( );

		piece.bytes = one.bytes.data ( );
		piece.size = one.bytes.count ( );

	}

	if ( os::trusted_for ( pieces.data ( ), pieces.count ( ), letters ) )
		certificate_roots ( reinterpret_cast < const char* > ( letters.data ( ) ), letters.count ( ), out );

}

int32_t net::certificate_roots ( const char* letters, int32_t size, stock::list < certificate >& out ) {

	const stock::text all ( letters, size );
	const char* begins = "-----BEGIN CERTIFICATE-----";
	const char* ends = "-----END CERTIFICATE-----";
	int32_t found = 0;

	for ( int32_t at = all.find ( begins ); at >= 0; at = all.find ( begins, at ) ) {

		int32_t from = at + stock::length ( begins );
		int32_t until = all.find ( ends, from );
		stock::list < char > bare;
		stock::list < uint8_t > bytes;
		certificate made;

		if ( until < 0 )
			break;

		for ( int32_t i = from; i < until; i++ )
			if ( letters [ i ] > ' ' )
				bare.push ( letters [ i ] );

		at = until;

		if ( !stock::base64_read ( bare.data ( ), bare.count ( ), bytes ) || !certificate_read ( bytes.data ( ), bytes.count ( ), made ) )
			continue;

		out.push ( stock::move ( made ) );
		found++;

	}

	return found;

}