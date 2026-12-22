#include "workshop/sharing/words/words.h"
#include "workshop/bodies/bodies.h"
#include "workshop/merging/merging.h"
#include "net/relay/notes/notes.h"
#include "net/sessions/levels/levels.h"
#include "stock/codecs/hmac/hmac.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::words_text ( stock::pack_writer& out, const stock::text& given, int32_t most ) {

	int32_t size = ( given.size ( ) < most ? given.size ( ) : most );

	out.varint ( static_cast < uint64_t > ( size ) );
	out.raw ( given.get ( ), size );

}

bool workshop::words_text ( stock::pack_reader& in, stock::text& out, int32_t most ) {

	uint64_t size = in.varint ( );

	if ( in.failed || size > static_cast < uint64_t > ( most ) || size > static_cast < uint64_t > ( in.left_bytes ( ) ) )
		return false;

	out = stock::text ( reinterpret_cast < const char* > ( in.bytes + in.at ), static_cast < int32_t > ( size ) );

	return in.skip ( static_cast < int32_t > ( size ) );

}

void workshop::words_step ( stock::pack_writer& out, uint32_t person, const journal_step& given ) {

	out.varint ( person );
	words_text ( out, given.title, SHARING_TITLE_MOST );
	words_text ( out, given.actor, SHARING_NAME_MOST );
	out.varint ( static_cast < uint64_t > ( given.ops.count ( ) ) );

	for ( const journal_op& one : given.ops ) {

		out.u8 ( one.write ? 1 : 0 );
		out.varint ( one.id );
		words_text ( out, one.write ? one.file : one.type, LEVELS_PATH_MOST );
		words_text ( out, one.before, SHARING_SCENE_MOST );
		words_text ( out, one.after, SHARING_SCENE_MOST );

	}

}

bool workshop::words_step ( stock::pack_reader& in, uint32_t& person, journal_step& out ) {

	person = static_cast < uint32_t > ( in.varint ( ) );

	if ( !words_text ( in, out.title, SHARING_TITLE_MOST ) || !words_text ( in, out.actor, SHARING_NAME_MOST ) )
		return false;

	uint64_t count = in.varint ( );

	if ( in.failed || count > SHARING_OPS_MOST )
		return false;

	for ( uint64_t i = 0; i < count; i++ ) {

		journal_op one;
		uint8_t kind = in.u8 ( );
		stock::text name;

		one.id = in.varint ( );

		if ( kind > 1 || !words_text ( in, name, LEVELS_PATH_MOST ) || !words_text ( in, one.before, SHARING_SCENE_MOST ) || !words_text ( in, one.after, SHARING_SCENE_MOST ) )
			return false;

		if ( kind == 1 )
			one.write = bodies_write;

		( kind == 1 ? one.file : one.type ) = stock::move ( name );

		if ( !words_op_fine ( one ) )
			return false;

		out.ops.push ( stock::move ( one ) );

	}

	return !in.failed;

}

bool workshop::words_op_fine ( const journal_op& given ) {

	if ( given.write )
		return words_path_fine ( given.file );

	return given.id != 0 && merging_about ( given.before, given.id, given.type ) && merging_about ( given.after, given.id, given.type );

}

bool workshop::words_path_fine ( const stock::text& path ) {

	return ( path.ends ( ".body" ) || path.ends ( ".machine" ) || path.ends ( ".ragdoll" ) ) && words_file_fine ( path );

}

bool workshop::words_scene_fine ( const stock::text& path ) {

	return path.ends ( ".scene" ) && words_file_fine ( path );

}

bool workshop::words_file_fine ( const stock::text& path ) {

	int32_t from = 0;

	if ( path.size ( ) > LEVELS_PATH_MOST )
		return false;

	for ( int32_t i = 0; i <= path.size ( ); i++ ) {

		if ( i < path.size ( ) && path [ i ] != '/' )
			continue;

		if ( !net::levels_part_fine ( path.get ( ) + from, i - from ) )
			return false;

		from = i + 1;

	}

	return true;

}

void workshop::words_place ( stock::pack_writer& out, const share_place& given ) {

	out.varint ( given.person );
	out.u8 ( given.space ? 1 : 0 );

	for ( double one : given.at )
		out.f64 ( one );

	out.f32 ( given.yaw );
	out.f32 ( given.pitch );
	out.f32 ( given.reach );

	int32_t count = ( given.chosen.count ( ) < SHARING_CHOSEN_MOST ? given.chosen.count ( ) : SHARING_CHOSEN_MOST );

	out.u8 ( static_cast < uint8_t > ( count ) );

	for ( int32_t i = 0; i < count; i++ )
		out.varint ( given.chosen [ i ] );

}

bool workshop::words_place ( stock::pack_reader& in, share_place& out ) {

	bool fine = true;

	out.person = static_cast < uint32_t > ( in.varint ( ) );
	out.space = in.u8 ( ) != 0;

	for ( double& one : out.at ) {

		one = in.f64 ( );
		fine = fine && stock::is_finite ( one );

	}

	out.yaw = in.f32 ( );
	out.pitch = in.f32 ( );
	out.reach = in.f32 ( );
	fine = fine && stock::is_finite ( out.yaw ) && stock::is_finite ( out.pitch ) && stock::is_finite ( out.reach );

	uint8_t count = in.u8 ( );

	if ( !fine || in.failed || count > SHARING_CHOSEN_MOST )
		return false;

	for ( uint8_t i = 0; i < count; i++ )
		out.chosen.push ( in.varint ( ) );

	return !in.failed;

}

void workshop::words_activity ( stock::pack_writer& out, const share_activity& given ) {

	out.varint ( given.person );
	words_text ( out, given.actor, SHARING_NAME_MOST );
	words_text ( out, given.tool, SHARING_NAME_MOST );
	words_text ( out, given.summary, SHARING_WORDS_MOST );
	words_text ( out, given.result, SHARING_WORDS_MOST );
	out.u8 ( given.fine ? 1 : 0 );

}

bool workshop::words_activity ( stock::pack_reader& in, share_activity& out ) {

	out.person = static_cast < uint32_t > ( in.varint ( ) );

	if ( !words_text ( in, out.actor, SHARING_NAME_MOST ) || !words_text ( in, out.tool, SHARING_NAME_MOST ) || !words_text ( in, out.summary, SHARING_WORDS_MOST ) || !words_text ( in, out.result, SHARING_WORDS_MOST ) )
		return false;

	out.fine = in.u8 ( ) != 0;

	return !in.failed;

}

bool workshop::words_invite ( const stock::text& given, stock::text& place, stock::text& secret ) {

	int32_t slash = given.find_last ( '/' );
	stock::writer letters;

	if ( slash <= 0 )
		return false;

	for ( int32_t i = slash + 1; i < given.size ( ); i++ )
		if ( given [ i ] != '-' && given [ i ] != ' ' )
			letters.letter ( stock::upper ( given [ i ] ) );

	place = given.part ( 0, slash );
	secret = letters.take ( );

	return secret.size ( ) == SHARING_SECRET_LETTERS;

}

stock::text workshop::words_grouped ( const char* letters, int32_t count ) {

	stock::writer out;

	for ( int32_t i = 0; i < count; i++ ) {

		if ( i > 0 && i % 4 == 0 )
			out.letter ( '-' );

		out.letter ( letters [ i ] );

	}

	return out.take ( );

}

void workshop::words_proof ( const stock::text& secret, const char* label, const net::handshake_script& said, uint8_t* out ) {

	stock::hmac_sha256 made;

	made.start ( secret.get ( ), secret.size ( ) );
	made.add ( label, stock::length ( label ) );
	made.add ( said.client, PACKETS_KEY_BYTES );
	made.add ( said.server, PACKETS_KEY_BYTES );
	made.add ( said.fresh, PACKETS_KEY_BYTES );
	made.finish ( out );

}

const char* workshop::words_refusal ( share_refusal why ) {

	switch ( why ) {

		case share_refusal::VERSION:
			return "the other editor is a different version of Lathe";

		case share_refusal::SECRET:
			return "the invitation is not the one this session gave out";

		case share_refusal::NOT_WANTED:
			return "the host did not let you in";

		case share_refusal::CLOSED:
			return "the host stopped sharing";

		case share_refusal::LOST:
			return "the connection to the host was lost";

		default:
			return "";

	}

}