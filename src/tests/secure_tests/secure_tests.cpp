#include "tests/secure_tests/secure_tests.h"
#include "stock/codecs/hex/hex.h"
#include "stock/essentials/endian/endian.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"
#include "stock/strings/writer/writer.h"

void tests::secure_piece ( uint8_t tag, const stock::list < uint8_t >& inside, stock::list < uint8_t >& out ) {

	int32_t size = inside.count ( );

	out.push ( tag );

	if ( size >= 256 )
		net::secure_number ( 0x820000u | static_cast < uint32_t > ( size ), 3, out );
	else if ( size >= 128 )
		net::secure_number ( 0x8100u | static_cast < uint32_t > ( size ), 2, out );
	else
		net::secure_number ( static_cast < uint32_t > ( size ), 1, out );

	out.add ( inside.data ( ), size );

}

void tests::secure_text_piece ( uint8_t tag, const char* letters, stock::list < uint8_t >& out ) {

	stock::list < uint8_t > inside;

	inside.add ( reinterpret_cast < const uint8_t* > ( letters ), stock::length ( letters ) );
	secure_piece ( tag, inside, out );

}

void tests::secure_hex ( const char* hex, stock::list < uint8_t >& out ) {

	stock::list < uint8_t > read;

	stock::hex_read ( hex, stock::length ( hex ), read );
	out.add ( read.data ( ), read.count ( ) );

}

void tests::secure_called ( const char* name, stock::list < uint8_t >& out ) {

	stock::list < uint8_t > pair;
	stock::list < uint8_t > inside;
	stock::list < uint8_t > set;

	secure_hex ( "0603550403", inside );
	secure_text_piece ( 0x0C, name, inside );
	secure_piece ( DER_SEQUENCE, inside, pair );
	secure_piece ( DER_SET, pair, set );
	secure_piece ( DER_SEQUENCE, set, out );

}

void tests::secure_extra ( const char* object, bool critical, const stock::list < uint8_t >& value, stock::list < uint8_t >& out ) {

	stock::list < uint8_t > inside;

	secure_hex ( object, inside );

	if ( critical )
		secure_hex ( "0101ff", inside );

	secure_piece ( DER_BYTES, value, inside );
	secure_piece ( DER_SEQUENCE, inside, out );

}

void tests::secure_extras ( const secure_paper& paper, stock::list < uint8_t >& out ) {

	stock::list < uint8_t > facts;
	stock::list < uint8_t > value;

	if ( paper.authority )
		secure_hex ( "0101ff", facts );

	if ( paper.below_most >= 0 ) {

		facts.push ( DER_INTEGER );
		facts.push ( 1 );
		facts.push ( static_cast < uint8_t > ( paper.below_most ) );

	}

	secure_piece ( DER_SEQUENCE, facts, value );
	secure_extra ( "0603551d13", true, value, out );
	value.clear ( );
	secure_hex ( paper.authority ? "03020106" : "03020780", value );
	secure_extra ( "0603551d0f", true, value, out );

	if ( paper.name ) {

		facts.clear ( );
		value.clear ( );
		secure_text_piece ( DER_CHOICE | 2, paper.name, facts );
		secure_hex ( "87047f000001", facts );
		secure_piece ( DER_SEQUENCE, facts, value );
		secure_extra ( "0603551d11", false, value, out );

	}

	if ( paper.only_under ) {

		stock::list < uint8_t > subtree;
		stock::list < uint8_t > permitted;

		facts.clear ( );
		value.clear ( );
		secure_text_piece ( DER_CHOICE | 2, paper.only_under, facts );
		secure_piece ( DER_SEQUENCE, facts, subtree );
		secure_piece ( DER_NESTED, subtree, permitted );
		secure_piece ( DER_SEQUENCE, permitted, value );
		secure_extra ( "0603551d1e", true, value, out );

	}

	if ( paper.for_clients ) {

		value.clear ( );
		secure_hex ( "300a06082b06010505070302", value );
		secure_extra ( "0603551d25", false, value, out );

	}

	if ( paper.strange ) {

		value.clear ( );
		secure_hex ( "0500", value );
		secure_extra ( "06032a0304", true, value, out );

	}

}

void tests::secure_signer::start ( uint64_t seed ) {

	stock::random_state random = stock::random_seeded ( seed );
	stock::curve_point point;
	stock::modular_number x;
	stock::modular_number y;

	stock::curves_make ( stock::curve_kind::P256, on );
	secret = stock::modular_number ( );

	for ( int32_t i = 0; i < 3; i++ )
		secret.limbs [ i ] = stock::random_next ( random );

	stock::curves_multiply ( on, on.base, secret, point );
	stock::curves_plain ( on, point, x, y );
	open [ 0 ] = 4;
	on.field.write ( x, open + 1 );
	on.field.write ( y, open + 33 );

}

void tests::secure_signer::sign ( const void* message, int64_t size, stock::list < uint8_t >& out ) {

	uint8_t digest [ SHA256_SIZE ] = { };
	stock::curve_point point;
	stock::modular_number once;
	stock::modular_number hashed;
	stock::modular_number r;
	stock::modular_number s;
	stock::modular_number inverse;
	stock::modular_number y;
	stock::list < uint8_t > pair;

	stock::sha256_of ( message, size, digest );
	stock::curves_digest ( on, digest, SHA256_SIZE, hashed );
	once = hashed;
	once.limbs [ 3 ] = 0;
	once.limbs [ 0 ] ^= secret.limbs [ 1 ] | 1;
	stock::curves_multiply ( on, on.base, once, point );
	stock::curves_plain ( on, point, r, y );

	if ( !on.order.less ( r ) )
		stock::modular_take ( r.limbs, on.order.value.limbs, on.order.limbs );

	on.order.enter ( secret, s );
	on.order.multiply ( s, r, s );
	on.order.add ( s, hashed, s );
	on.order.enter ( once, inverse );
	on.order.invert ( inverse, inverse );
	on.order.multiply ( s, inverse, s );

	const stock::modular_number* both [ 2 ] = { &r, &s };

	for ( const stock::modular_number* one : both ) {

		uint8_t bytes [ 33 ] = { };
		int32_t from = 0;

		on.order.write ( *one, bytes + 1 );

		while ( from < 32 && bytes [ from ] == 0 && ( bytes [ from + 1 ] & 0x80 ) == 0 )
			from++;

		stock::list < uint8_t > number;

		number.add ( bytes + from, 33 - from );
		secure_piece ( DER_INTEGER, number, pair );

	}

	secure_piece ( DER_SEQUENCE, pair, out );

}

void tests::secure_certificate ( const secure_paper& paper, const secure_signer& holder, secure_signer& by, stock::list < net::certificate >& out ) {

	const char* how = "300a06082a8648ce3d040302";
	stock::list < uint8_t > body;
	stock::list < uint8_t > dates;
	stock::list < uint8_t > key;
	stock::list < uint8_t > bits;
	stock::list < uint8_t > extras;
	stock::list < uint8_t > wrapped;
	stock::list < uint8_t > signature;
	stock::list < uint8_t > whole;
	stock::list < uint8_t > bytes;

	secure_hex ( "a003020102020107", body );
	secure_hex ( how, body );
	secure_called ( paper.issuer, body );
	secure_text_piece ( DER_UTC_TIME, paper.from, dates );
	secure_text_piece ( DER_UTC_TIME, paper.until, dates );
	secure_piece ( DER_SEQUENCE, dates, body );
	secure_called ( paper.subject, body );
	secure_hex ( "301306072a8648ce3d020106082a8648ce3d030107", key );
	bits.push ( 0 );
	bits.add ( holder.open, 65 );
	secure_piece ( DER_BITS, bits, key );
	secure_piece ( DER_SEQUENCE, key, body );
	secure_extras ( paper, extras );
	secure_piece ( DER_SEQUENCE, extras, wrapped );
	secure_piece ( DER_NESTED | 3, wrapped, body );
	secure_piece ( DER_SEQUENCE, body, whole );
	by.sign ( whole.data ( ), whole.count ( ), signature );
	secure_hex ( how, whole );
	bits.clear ( );
	bits.push ( 0 );
	bits.add ( signature.data ( ), signature.count ( ) );
	secure_piece ( DER_BITS, bits, whole );
	secure_piece ( DER_SEQUENCE, whole, bytes );
	out.push ( net::certificate ( ) );
	net::certificate_read ( bytes.data ( ), bytes.count ( ), out.back ( ) );

}

void tests::secure_party ( secure_host& host, stock::list < net::certificate >& roots ) {

	secure_signer root;
	secure_paper paper;
	secure_paper top;

	root.start ( 1 );
	host.key.start ( 2 );
	top.subject = "Test root";
	top.authority = true;
	paper.name = "game.test";
	secure_certificate ( top, root, root, roots );
	secure_certificate ( paper, host.key, root, host.chain );

}

void tests::secure_host::say ( net::secure_message kind, const stock::list < uint8_t >& body ) {

	stock::list < uint8_t > message;

	net::secure_number ( ( static_cast < uint32_t > ( kind ) << 24 ) | static_cast < uint32_t > ( body.count ( ) ), 4, message );
	message.add ( body.data ( ), body.count ( ) );
	said.add ( message.data ( ), message.count ( ) );

	if ( outward.on )
		return outward.close ( net::record_kind::HANDSHAKE, message.data ( ), message.count ( ), outgoing );

	net::secrets_header ( net::record_kind::HANDSHAKE, message.count ( ), outgoing );
	outgoing.add ( message.data ( ), message.count ( ) );

}

void tests::secure_host::greet ( const uint8_t* hello, int32_t size ) {

	const stock::sha256 nothing;
	uint8_t secret [ 32 ] = { };
	uint8_t open_key [ 32 ] = { };
	uint8_t shared [ 32 ] = { };
	uint8_t early [ 32 ] = { };
	uint8_t derived [ 32 ] = { };
	uint8_t handshake [ 32 ] = { };
	uint8_t theirs [ 32 ] = { };
	uint8_t ours [ 32 ] = { };
	uint8_t proof [ 64 + 34 + 32 ] = { };
	stock::list < uint8_t > body;

	stock::bytes_fill ( secret, 77, 32 );
	stock::curve25519_public ( secret, open_key );
	stock::curve25519_shared ( secret, hello + size - 32, shared );
	said.add ( hello, size );
	net::secure_number ( 0x0303, 2, body );
	body.add ( open_key, 32 );
	body.add ( hello + 38, 33 );
	net::secure_number ( static_cast < uint32_t > ( suite ), 2, body );
	net::secure_number ( 0, 1, body );
	secure_hex ( "002e002b0002030400330024001d0020", body );
	body.add ( open_key, 32 );
	say ( net::secure_message::SERVER_HELLO, body );
	net::secrets_header ( net::record_kind::CHANGE, 1, outgoing );
	outgoing.push ( 1 );
	net::secrets_extract ( nullptr, nullptr, early );
	net::secrets_derive ( early, "derived", nothing, derived );
	net::secrets_extract ( derived, shared, handshake );
	net::secrets_derive ( handshake, "c hs traffic", said, theirs );
	net::secrets_derive ( handshake, "s hs traffic", said, ours );
	net::secrets_derive ( handshake, "derived", nothing, derived );
	net::secrets_extract ( derived, nullptr, master );
	inward.start ( suite, theirs );
	outward.start ( suite, ours );
	body.clear ( );
	secure_hex ( "000400000000", body );
	say ( net::secure_message::EXTENSIONS, body );

	if ( asks ) {

		body.clear ( );
		secure_hex ( "030102030008000d000400020403", body );
		say ( net::secure_message::CERTIFICATE_ASKED, body );

	}

	body.clear ( );
	net::secure_number ( 0, 4, body );

	for ( const net::certificate& one : chain ) {

		net::secure_number ( static_cast < uint32_t > ( one.bytes.count ( ) ), 3, body );
		body.add ( one.bytes.data ( ), one.bytes.count ( ) );
		net::secure_number ( 0, 2, body );

	}

	net::secure_length ( body, 4, 3 );
	say ( net::secure_message::CERTIFICATE, body );
	stock::bytes_fill ( proof, ' ', 64 );
	stock::bytes_copy ( proof + 64, "TLS 1.3, server CertificateVerify", 33 );

	stock::sha256 so_far = said;
	stock::list < uint8_t > signature;

	so_far.finish ( proof + 98 );
	key.sign ( proof, sizeof ( proof ), signature );
	body.clear ( );
	net::secure_number ( 0x0403, 2, body );
	net::secure_number ( static_cast < uint32_t > ( signature.count ( ) ), 2, body );
	body.add ( signature.data ( ), signature.count ( ) );
	say ( net::secure_message::CERTIFICATE_PROOF, body );
	body.clear ( );
	body.resize ( 32 );
	net::secrets_finished ( outward.secret, said, body.data ( ) );
	say ( net::secure_message::FINISHED, body );
	net::secrets_derive ( master, "c ap traffic", said, next_in );
	net::secrets_derive ( master, "s ap traffic", said, ours );
	outward.start ( suite, ours );

}

void tests::secure_host::feed ( const uint8_t* bytes, int32_t size ) {

	received.add ( bytes, size );

	while ( received.count ( ) >= SECRETS_HEADER_BYTES ) {

		uint8_t* header = received.data ( );
		int32_t length = stock::read_be16 ( header + 3 );
		int32_t whole = SECRETS_HEADER_BYTES + length;
		net::record_kind kind = static_cast < net::record_kind > ( header [ 0 ] );

		if ( received.count ( ) < whole )
			return;

		if ( kind == net::record_kind::HANDSHAKE )
			greet ( header + SECRETS_HEADER_BYTES, length );
		else if ( kind == net::record_kind::DATA && inward.open ( header, header + SECRETS_HEADER_BYTES, length, kind ) )
			take ( kind, header + SECRETS_HEADER_BYTES, length );
		else
			odd += kind == net::record_kind::CHANGE ? 0 : 1;

		net::secure_drop ( received, whole );

	}

}

void tests::secure_host::take ( net::record_kind kind, const uint8_t* bytes, int32_t size ) {

	uint8_t wanted [ 32 ] = { };

	if ( kind == net::record_kind::DATA )
		return plain.add ( bytes, size );

	if ( kind != net::record_kind::HANDSHAKE )
		return;

	if ( bytes [ 0 ] == static_cast < uint8_t > ( net::secure_message::KEY_UPDATE ) )
		return inward.update ( );

	if ( bytes [ 0 ] == static_cast < uint8_t > ( net::secure_message::CERTIFICATE ) )
		return said.add ( bytes, size );

	net::secrets_finished ( inward.secret, said, wanted );
	open = size == 36 && stock::bytes_equal ( bytes + 4, wanted, 32 );
	inward.start ( suite, next_in );

}

void tests::secure_host::send ( const char* letters ) {

	outward.close ( net::record_kind::DATA, reinterpret_cast < const uint8_t* > ( letters ), stock::length ( letters ), outgoing );

}

void tests::secure_talk ( net::secure_client& client, secure_host& host ) {

	for ( int32_t i = 0; i < 8; i++ ) {

		stock::list < uint8_t > up = stock::move ( client.outgoing );
		stock::list < uint8_t > down;

		client.outgoing = stock::list < uint8_t > ( );
		host.feed ( up.data ( ), up.count ( ) );
		down = stock::move ( host.outgoing );
		host.outgoing = stock::list < uint8_t > ( );

		for ( int32_t at = 0; at < down.count ( ); at += 100 )
			net::secure_feed ( client, down.data ( ) + at, stock::min ( 100, down.count ( ) - at ) );

	}

}

void tests::a_handshake_matches_the_rfc_8448_trace ( check& report ) {

	const char* hello = "010000c00303cb34ecb1e78163ba1c38c6dacb196a6dffa21a8d9912ec18a2ef6283024dece7000006130113031302010000910000000b0009000006736572766572ff01000100000a00140012001d0017001800190100010101020103010400230000003300260024001d002099381de560e4bd43d23d8e435a7dbafeb3c06e51c13cae4d5413691e529aaf2c002b0003020304000d0020001e040305030603020308040805080604010501060102010402050206020202002d00020101001c00024001";
	const char* answer = "020000560303a6af06a4121860dc5e6e60249cd34c95930c8ac5cb1434dac155772ed3e2692800130100002e00330024001d0020c9828876112095fe66762bdbf7c672e156d6cc253b833df1dd69b1b04e751f0f002b00020304";
	const char* record = "17030302a2d1ff334a56f5bff6594a07cc87b580233f500f45e489e7f33af35edf7869fcf40aa40aa2b8ea73f848a7ca07612ef9f945cb960b4068905123ea78b111b429ba9191cd05d2a389280f526134aadc7fc78c4b729df828b5ecf7b13bd9aefb0e57f271585b8ea9bb355c7c79020716cfb9b1183ef3ab20e37d57a6b9d7477609aee6e122a4cf51427325250c7d0e509289444c9b3a648f1d71035d2ed65b0e3cdd0cbae8bf2d0b227812cbb360987255cc744110c453baa4fcd610928d809810e4b7ed1a8fd991f06aa6248204797e36a6a73b70a2559c09ead686945ba246ab66e5edd8044b4c6de3fcf2a89441ac66272fd8fb330ef8190579b3684596c960bd596eea520a56a8d650f563aad27409960dca63d3e688611ea5e22f4415cf9538d51a200c27034272968a264ed6540c84838d89f72c24461aad6d26f59ecaba9acbbb317b66d902f4f292a36ac1b639c637ce343117b659622245317b49eeda0c6258f100d7d961ffb138647e92ea330faeea6dfa31c7a84dc3bd7e1b7a6c7178af36879018e3f252107f243d243dc7339d5684c8b0378bf30244da8c87c843f5e56eb4c5e8280a2b48052cf93b16499a66db7cca71e4599426f7d461e66f99882bd89fc50800becca62d6c74116dbd2972fda1fa80f85df881edbe5a37668936b335583b599186dc5c6918a396fa48a181d6b6fa4f9d62d513afbb992f2b992f67f8afe67f76913fa388cb5630c8ca01e0c65d11c66a1e2ac4c85977b7c7a6999bbf10dc35ae69f5515614636c0b9b68c19ed2e31c0b3b66763038ebba42f3b38edc0399f3a9f23faa63978c317fc9fa66a73f60f0504de93b5b845e275592c12335ee340bbc4fddd502784016e4b3be7ef04dda49f4b440a30cb5d2af939828fd4ae3794e44f94df5a631ede42c1719bfdabf0253fe5175be898e750edc53370d2b";
	const char* finished = "170303003575ec4dc238cce60b298044a71e219c56cc77b0517fe9b93c7a4bfc44d87f38f80338ac98fc46deb384bd1caeacab6867d726c40546";
	const char* down = "17030300432e937e11ef4ac740e538ad36005fc4a46932fc3225d05f82aa1b36e30efaf97d90e6dffc602dcb501a59a8fcc49c4bf2e5f0a21c0047c2abf332540dd032e167c2955d";
	const stock::list < net::certificate > nobody;
	net::secure_client client;
	stock::list < uint8_t > secret;
	stock::list < uint8_t > said;
	stock::list < uint8_t > bytes;
	stock::list < uint8_t > made;
	uint8_t proof [ 36 ] = { 20, 0, 0, 32 };

	secure_hex ( "49af42ba7f7994852d713ef2784bcbcaa7911de26adc5642cb634540e7ea5005", secret );
	secure_hex ( hello, said );
	client.name = stock::text ( "server" );
	client.roots = &nobody;
	client.today = SECURE_TEST_TODAY;
	stock::bytes_copy ( client.secret, secret.data ( ), 32 );
	client.said.add ( said.data ( ), said.count ( ) );
	client.state = net::secure_state::GREETED;
	secure_hex ( "160303005a", bytes );
	secure_hex ( answer, bytes );
	report.expect ( net::secure_feed ( client, bytes.data ( ), bytes.count ( ) ) && client.state == net::secure_state::ANSWERED, "the server's answer is taken" );
	report.same ( stock::hex_write ( client.inward.secret, 32 ), "b67b7d690cc16c4e75e54213cb2d37b4e9c912bcded9105d42befd59d391ad38", "the server's handshake secret" );
	report.same ( stock::hex_write ( client.outward.secret, 32 ), "b3eddb126e067f35a780b3abf45e2d8f3b1a950738f52e9600746a0e27a55a21", "and the client's" );
	bytes.clear ( );
	secure_hex ( record, bytes );

	uint8_t* inside = bytes.data ( ) + SECRETS_HEADER_BYTES;
	int32_t length = bytes.count ( ) - SECRETS_HEADER_BYTES;
	net::record_kind held = net::record_kind::ALERT;

	if ( !report.expect ( client.inward.open ( bytes.data ( ), inside, length, held ) && held == net::record_kind::HANDSHAKE && inside [ 0 ] == static_cast < uint8_t > ( net::secure_message::EXTENSIONS ), "its record opens" ) )
		return;

	int32_t skipped = 4 + stock::read_be16 ( inside + 2 );

	client.said.add ( inside, skipped );
	client.state = net::secure_state::FACTS;
	net::secure_record ( client, held, inside + skipped, length - skipped );

	if ( !report.expect ( client.chain.count ( ) == 1 && client.chain [ 0 ].key_kind == net::certificate_key::RSA, stock::writer ( ).add ( "it holds an RSA certificate, whose signature over the handshake holds " ).add ( client.problem ).get ( ) ) )
		return;

	report.same ( client.problem, "its certificate is for another name", "every step is right up to the certificate, which names nobody (the trace asks for a record size this client does not, so that one answer is passed over)" );
	report.same ( stock::hex_write ( client.inward.secret, 32 ), "a11af9f05531f856ad47116b45a950328204b4f44bfb6b3a4b4f1f3fcb631643", "the server's secret for the game's own data" );

	const net::certificate& own = client.chain [ 0 ];

	report.expect ( net::certificate_verify ( own, own.signed_with, own.digest, own.bytes.data ( ) + own.body.at, own.body.size, own.bytes.data ( ) + own.signature.at, own.signature.size ), "the certificate is signed with its own key, the older way" );
	net::secrets_finished ( client.outward.secret, client.said, proof + 4 );
	client.outward.close ( net::record_kind::HANDSHAKE, proof, sizeof ( proof ), made );
	report.same ( stock::hex_write ( made.data ( ), made.count ( ) ), finished, "the client's last message is the same, byte for byte" );
	bytes.clear ( );
	secure_hex ( down, bytes );

	int32_t size = 67;
	net::record_kind kind = net::record_kind::ALERT;

	client.inward.records = 1;
	report.expect ( client.inward.open ( bytes.data ( ), bytes.data ( ) + SECRETS_HEADER_BYTES, size, kind ) && kind == net::record_kind::DATA && size == 50 && bytes [ SECRETS_HEADER_BYTES + 49 ] == 49, "and the server's data opens" );

}

void tests::a_client_and_a_server_agree_and_talk ( check& report ) {

	for ( int32_t way = 0; way < 4; way++ ) {

		secure_host host;
		net::secure_client client;
		stock::list < net::certificate > roots;
		stock::list < uint8_t > large;

		host.suite = way % 2 == 0 ? net::secure_suite::CHACHA_20 : net::secure_suite::AES_128;
		host.asks = way >= 2;
		secure_party ( host, roots );
		net::secure_start ( client, stock::text ( way == 0 ? "127.0.0.1" : "game.test" ), &roots, SECURE_TEST_TODAY );
		secure_talk ( client, host );

		if ( !report.expect ( client.state == net::secure_state::OPEN && host.open && host.odd == 0, client.problem.empty ( ) ? "both sides agree, with either cipher, asked for a certificate or not" : client.problem.get ( ) ) )
			return;

		for ( int32_t i = 0; i < 40000; i++ )
			large.push ( static_cast < uint8_t > ( i * 7 ) );

		client.outward.records = SECURE_RECORDS_A_KEY - 1;
		host.inward.records = SECURE_RECORDS_A_KEY - 1;
		net::secure_send ( client, large.data ( ), large.count ( ) );
		host.send ( "hello" );
		host.outward.close ( net::record_kind::HANDSHAKE, reinterpret_cast < const uint8_t* > ( "\x18\0\0\1\1" ), 5, host.outgoing );
		host.outward.update ( );
		host.send ( " again" );
		secure_talk ( client, host );
		net::secure_send ( client, large.data ( ), 5 );
		secure_talk ( client, host );
		report.expect ( host.plain.count ( ) == 40005 && stock::bytes_equal ( host.plain.data ( ), large.data ( ), 40000 ) && host.odd == 0, "40000 bytes arrive, over a change of key after 8 million records and one the server asked for" );
		report.expect ( client.plain.count ( ) == 11 && stock::bytes_equal ( client.plain.data ( ), "hello again", 11 ), "and so does the answer, over the server's own change of key" );
		host.outward.close ( net::record_kind::ALERT, reinterpret_cast < const uint8_t* > ( "\1\0" ), 2, host.outgoing );
		secure_talk ( client, host );
		report.expect ( client.state == net::secure_state::ENDED && client.problem.empty ( ), "the server says goodbye" );

	}

}

net::certificate_fault tests::secure_judged ( const secure_paper* papers, int32_t count, const char* name ) {

	secure_signer root;
	secure_signer holders [ 4 ];
	secure_paper top;
	stock::list < net::certificate > roots;
	stock::list < net::certificate > chain;

	root.start ( 5 );
	top.subject = "Test root";
	top.authority = true;
	secure_certificate ( top, root, root, roots );

	for ( int32_t i = 0; i < count; i++ )
		holders [ i ].start ( 10 + static_cast < uint64_t > ( i ) );

	for ( int32_t i = 0; i < count; i++ )
		secure_certificate ( papers [ i ], holders [ i ], i + 1 < count ? holders [ i + 1 ] : root, chain );

	return net::certificate_chain ( chain, roots, stock::text ( name ), SECURE_TEST_TODAY );

}

void tests::certificates_are_refused_for_every_reason ( check& report ) {

	secure_paper papers [ 3 ];
	secure_paper good;
	secure_paper middle;

	good.name = "*.game.test";
	middle.subject = "Middle";
	middle.authority = true;
	papers [ 0 ] = good;
	report.expect ( secure_judged ( papers, 1, "eu.game.test" ) == net::certificate_fault::NONE && secure_judged ( papers, 1, "EU.Game.Test" ) == net::certificate_fault::NONE, "a certificate for *.game.test serves eu.game.test in any letters" );
	report.expect ( secure_judged ( papers, 1, "game.test" ) == net::certificate_fault::OTHER_NAME && secure_judged ( papers, 1, "a.b.game.test" ) == net::certificate_fault::OTHER_NAME && secure_judged ( papers, 1, "eu.game.test.evil" ) == net::certificate_fault::OTHER_NAME, "and no other depth or ending" );
	report.expect ( secure_judged ( papers, 1, "127.0.0.1" ) == net::certificate_fault::NONE && secure_judged ( papers, 1, "127.0.0.2" ) == net::certificate_fault::OTHER_NAME, "an address is served when the certificate has it" );
	papers [ 0 ].name = "*.test";
	report.expect ( secure_judged ( papers, 1, "game.test" ) == net::certificate_fault::OTHER_NAME, "nobody serves everything under a top name" );
	papers [ 0 ] = good;
	papers [ 0 ].until = "251221000000Z";
	report.expect ( secure_judged ( papers, 1, "eu.game.test" ) == net::certificate_fault::EXPIRED, "one that ended yesterday has expired" );
	papers [ 0 ] = good;
	papers [ 0 ].from = "251223000000Z";
	report.expect ( secure_judged ( papers, 1, "eu.game.test" ) == net::certificate_fault::EARLY, "one that begins tomorrow is not valid yet" );
	papers [ 0 ] = good;
	papers [ 0 ].for_clients = true;
	report.expect ( secure_judged ( papers, 1, "eu.game.test" ) == net::certificate_fault::OTHER_USE, "one for clients is not for servers" );
	papers [ 0 ] = good;
	papers [ 0 ].issuer = "Nobody";
	report.expect ( secure_judged ( papers, 1, "eu.game.test" ) == net::certificate_fault::UNTRUSTED, "one from somebody unknown is not trusted" );
	papers [ 0 ] = good;
	papers [ 0 ].issuer = "Middle";
	papers [ 1 ] = middle;
	report.expect ( secure_judged ( papers, 2, "eu.game.test" ) == net::certificate_fault::NONE, "one signed by an authority the root signed is" );
	papers [ 1 ].authority = false;
	report.expect ( secure_judged ( papers, 2, "eu.game.test" ) == net::certificate_fault::UNTRUSTED, "one signed by a mere server is not" );
	papers [ 1 ] = middle;
	papers [ 1 ].until = "251221000000Z";
	report.expect ( secure_judged ( papers, 2, "eu.game.test" ) == net::certificate_fault::UNTRUSTED, "nor by an authority that has expired" );
	papers [ 1 ] = middle;
	papers [ 1 ].only_under = "game.test";
	report.expect ( secure_judged ( papers, 2, "eu.game.test" ) == net::certificate_fault::UNTRUSTED, "nor by one limited to names, for an address as well" );
	papers [ 1 ] = middle;
	papers [ 1 ].issuer = "Upper";
	papers [ 2 ] = middle;
	papers [ 2 ].subject = "Upper";
	report.expect ( secure_judged ( papers, 3, "eu.game.test" ) == net::certificate_fault::NONE, "two authorities between are fine" );
	papers [ 2 ].below_most = 0;
	report.expect ( secure_judged ( papers, 3, "eu.game.test" ) == net::certificate_fault::UNTRUSTED, "unless the upper one may have none below it" );

	stock::list < net::certificate > strange;
	secure_signer key;
	secure_paper odd = good;

	odd.strange = true;
	key.start ( 3 );
	secure_certificate ( odd, key, key, strange );
	report.expect ( !net::certificate_read ( strange [ 0 ].bytes.data ( ), strange [ 0 ].bytes.count ( ), strange [ 0 ] ), "a demand this code does not know is not passed over" );
	report.expect ( net::certificate_name_under ( stock::text ( "a.game.test" ), stock::text ( "game.test" ) ) && !net::certificate_name_under ( stock::text ( "mygame.test" ), stock::text ( "game.test" ) ), "mygame.test is not under game.test" );

}

void tests::a_changed_or_damaged_handshake_is_refused ( check& report ) {

	secure_host host;
	net::secure_client first;
	stock::list < net::certificate > roots;
	stock::random_state random = stock::random_seeded ( 21 );
	int32_t opened = 0;

	secure_party ( host, roots );
	net::secure_start ( first, stock::text ( "game.test" ), &roots, SECURE_TEST_TODAY );
	host.feed ( first.outgoing.data ( ), first.outgoing.count ( ) );

	stock::list < uint8_t > answer = host.outgoing;
	net::secure_client whole = first;

	report.expect ( net::secure_feed ( whole, answer.data ( ), answer.count ( ) ) && whole.state == net::secure_state::OPEN, "the answer as it was sent is taken" );

	for ( int32_t i = 0; i < 1500; i++ ) {

		net::secure_client client = first;
		stock::list < uint8_t > bad = answer;
		int32_t at = i < 300 ? i % answer.count ( ) : static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( answer.count ( ) ) ) );

		bad [ at ] ^= static_cast < uint8_t > ( 1u << stock::random_below ( random, 8 ) );
		net::secure_feed ( client, bad.data ( ), bad.count ( ) );
		opened += client.state == net::secure_state::OPEN && at != 2 && at != 129 ? 1 : 0;

	}

	report.same ( opened, 0, "one bit changed on the way ends it, but for two that TLS 1.3 has no use for: the lesser version of the records before the key" );

	secure_host liar = secure_host ( );
	stock::list < net::certificate > unused;
	net::secure_client client;

	secure_party ( liar, unused );
	liar.key.start ( 99 );
	net::secure_start ( client, stock::text ( "game.test" ), &roots, SECURE_TEST_TODAY );
	secure_talk ( client, liar );
	report.same ( client.problem, "the server does not hold the key of its certificate", "somebody who shows another's certificate is found out" );

}

void tests::damaged_certificates_are_read_safely ( check& report ) {

	secure_host host;
	stock::list < net::certificate > roots;
	stock::random_state random = stock::random_seeded ( 8 );
	int32_t trusted = 0;

	secure_party ( host, roots );

	const stock::list < uint8_t > good = host.chain [ 0 ].bytes;

	for ( int32_t i = 0; i < 6000; i++ ) {

		stock::list < uint8_t > bad = good;
		stock::list < net::certificate > chain;

		for ( int32_t n = 0; n <= i % 3; n++ )
			bad [ static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( bad.count ( ) ) ) ) ] = static_cast < uint8_t > ( stock::random_below ( random, 256 ) );

		if ( i % 5 == 0 )
			bad.resize ( static_cast < int32_t > ( stock::random_below ( random, static_cast < uint32_t > ( bad.count ( ) ) ) ) );

		if ( bad.count ( ) == good.count ( ) && stock::bytes_equal ( bad.data ( ), good.data ( ), good.count ( ) ) )
			continue;

		chain.push ( net::certificate ( ) );

		if ( net::certificate_read ( bad.data ( ), bad.count ( ), chain [ 0 ] ) )
			trusted += net::certificate_chain ( chain, roots, stock::text ( "game.test" ), SECURE_TEST_TODAY ) == net::certificate_fault::NONE ? 1 : 0;

	}

	report.same ( trusted, 0, "no damaged certificate is trusted" );

	const char* page = "x\n-----BEGIN CERTIFICATE-----\nAAAA\n-----END CERTIFICATE-----\n-----BEGIN CERTIFICATE-----";
	stock::list < net::certificate > none;

	report.same ( net::certificate_roots ( page, stock::length ( page ), none ), 0, "nor is a file of roots that holds none" );

}

void tests::secure_tests ( suite& into ) {

	into.add ( "a_handshake_matches_the_rfc_8448_trace", a_handshake_matches_the_rfc_8448_trace );
	into.add ( "a_client_and_a_server_agree_and_talk", a_client_and_a_server_agree_and_talk );
	into.add ( "certificates_are_refused_for_every_reason", certificates_are_refused_for_every_reason );
	into.add ( "a_changed_or_damaged_handshake_is_refused", a_changed_or_damaged_handshake_is_refused );
	into.add ( "damaged_certificates_are_read_safely", damaged_certificates_are_read_safely );

}