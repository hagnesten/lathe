#include "play/saving/saving.h"
#include "world/binary/binary.h"
#include "stock/codecs/deflate/deflate.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/codecs/inflate/inflate.h"
#include "stock/strings/writer/writer.h"

bool play::saving_slot ( const stock::text& name ) {

	if ( name.empty ( ) || name.size ( ) > SAVING_SLOT_MOST )
		return false;

	for ( int32_t i = 0; i < name.size ( ); i++ ) {

		char letter = name.get ( ) [ i ];
		bool plain = ( letter >= 'a' && letter <= 'z' ) || ( letter >= '0' && letter <= '9' ) || letter == '-' || letter == '_';

		if ( !plain )
			return false;

	}

	return true;

}

bool play::saving_pack ( const save_head& head, const world::world& from, stock::list < uint8_t >& out ) {

	stock::list < uint8_t > top;
	stock::list < uint8_t > state;
	stock::list < uint8_t > packed;

	out.clear ( );

	if ( head.title.size ( ) > SAVING_TITLE_MOST || head.picture.count ( ) > SAVING_PICTURE_MOST )
		return false;

	if ( !world::binary_write ( from, state ) || !stock::deflate ( state.data ( ), state.count ( ), packed, stock::deflate_level::FAST ) )
		return false;

	world::binary_put_text ( top, head.game );
	world::binary_put_text ( top, head.title );
	world::binary_put_text ( top, head.scene );
	world::binary_put_u64 ( top, from.tick );
	world::binary_put_u64 ( top, head.written );
	world::binary_put_u32 ( top, static_cast < uint32_t > ( head.picture.count ( ) ) );
	world::binary_put ( top, head.picture.data ( ), head.picture.count ( ) );

	uint64_t seal = stock::hash_bytes ( top.data ( ), top.count ( ), SAVING_VERSION );

	world::binary_put_u32 ( out, SAVING_MAGIC );
	world::binary_put_u32 ( out, SAVING_VERSION );
	world::binary_put_u32 ( out, static_cast < uint32_t > ( top.count ( ) ) );
	world::binary_put_u64 ( out, seal );
	world::binary_put ( out, top.data ( ), top.count ( ) );
	world::binary_put_u64 ( out, static_cast < uint64_t > ( state.count ( ) ) );
	world::binary_put_u64 ( out, stock::hash_bytes ( packed.data ( ), packed.count ( ), stock::hash_fold ( seal, static_cast < uint64_t > ( state.count ( ) ) ) ) );
	world::binary_put ( out, packed.data ( ), packed.count ( ) );

	return true;

}

bool play::saving_look ( const stock::list < uint8_t >& bytes, save_head& head, int64_t& body, uint64_t& seal, stock::text& why ) {

	world::binary_reader reader;

	reader.bytes = bytes.data ( );
	reader.size = bytes.count ( );

	uint32_t magic = world::binary_take_u32 ( reader );
	uint32_t version = world::binary_take_u32 ( reader );
	int64_t size = world::binary_take_u32 ( reader );

	seal = world::binary_take_u64 ( reader );

	if ( !reader.fine || magic != SAVING_MAGIC ) {

		why = "it is not a saved game";

		return false;

	}

	if ( version != SAVING_VERSION ) {

		why = "it was made by a newer version of the game";

		return false;

	}

	if ( size > reader.size - reader.at || stock::hash_bytes ( bytes.data ( ) + reader.at, size, SAVING_VERSION ) != seal ) {

		why = "its description is damaged";

		return false;

	}

	body = reader.at + size;
	reader.size = body;
	head.game = world::binary_take_text ( reader );
	head.title = world::binary_take_text ( reader );
	head.scene = world::binary_take_text ( reader );
	head.tick = world::binary_take_u64 ( reader );
	head.written = world::binary_take_u64 ( reader );

	int64_t picture = world::binary_take_u32 ( reader );

	if ( !reader.fine || picture > SAVING_PICTURE_MOST || picture != reader.size - reader.at ) {

		why = "its description is damaged";

		return false;

	}

	head.picture.clear ( );
	head.picture.add ( bytes.data ( ) + reader.at, static_cast < int32_t > ( picture ) );

	return true;

}

bool play::saving_unpack ( const stock::list < uint8_t >& bytes, const stock::text& game, save_head& head, stock::list < uint8_t >& state, stock::text& why ) {

	world::binary_reader reader;
	int64_t body = 0;
	uint64_t seal = 0;

	state.clear ( );

	if ( !saving_look ( bytes, head, body, seal, why ) )
		return false;

	if ( head.game != game ) {

		why = stock::writer ( ).add ( "it belongs to another game, " ).add ( head.game ).take ( );

		return false;

	}

	reader.bytes = bytes.data ( );
	reader.size = bytes.count ( );
	reader.at = body;

	uint64_t plain = world::binary_take_u64 ( reader );
	uint64_t wanted = world::binary_take_u64 ( reader );
	const uint8_t* packed = bytes.data ( ) + reader.at;
	int64_t left = reader.size - reader.at;

	bool whole = reader.fine && plain <= static_cast < uint64_t > ( INFLATE_OUT_MOST ) && stock::hash_bytes ( packed, left, stock::hash_fold ( seal, plain ) ) == wanted;

	if ( !whole || stock::inflate ( packed, left, state, static_cast < int64_t > ( plain ) ) != stock::inflate_error::NONE || static_cast < uint64_t > ( state.count ( ) ) != plain ) {

		state.clear ( );
		why = "it is damaged";

		return false;

	}

	return true;

}

bool play::saving_enter ( world::world& into, const stock::list < uint8_t >& state, stock::text& why ) {

	stock::list < uint8_t > before;
	stock::text ignored;

	if ( !world::binary_write ( into, before ) ) {

		why = "the running game could not be set aside";

		return false;

	}

	if ( world::binary_read ( into, state.data ( ), state.count ( ), why ) )
		return true;

	world::binary_read ( into, before.data ( ), before.count ( ), ignored );

	return false;

}