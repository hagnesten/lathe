#include "play/minding/minding.h"
#include "play/session/session.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "os/time/clock/clock.h"
#include "stock/formats/lines/lines.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

play::minding_state& play::minding_of ( play_state& state ) {

	return state.minding.owner ? *state.minding.owner : state.minding;

}

bool play::minding_hear ( void* given, lathe::choice_act act, const char* name, double* number, const char** words ) {

	play_state& state = *static_cast < play_state* > ( given );
	minding_state& of = minding_of ( state );
	os::lock_hold hold ( of.guard );

	minding_load ( of );

	if ( act == lathe::choice_act::NUMBER )
		return minding_look ( of, minded_kind::NUMBER, name, number, words );

	if ( act == lathe::choice_act::SWITCH )
		return minding_look ( of, minded_kind::SWITCH, name, number, words );

	if ( act == lathe::choice_act::WORDS )
		return minding_look ( of, minded_kind::WORDS, name, number, words );

	if ( act == lathe::choice_act::HAS )
		return minding_find ( of, name ) >= 0;

	if ( state.watch.on )
		return false;

	if ( act == lathe::choice_act::DROP )
		return minding_drop ( of, name );

	minded one;

	if ( !minding_name ( name ) )
		return false;

	one.name = stock::text ( name );

	if ( act == lathe::choice_act::SET_WORDS ) {

		one.kind = minded_kind::WORDS;
		one.words = stock::text ( words && *words ? *words : "" );

		return one.words.size ( ) <= MINDING_WORDS_MOST && minding_set ( of, one );

	}

	if ( !number || !stock::is_finite ( *number ) )
		return false;

	one.kind = act == lathe::choice_act::SET_SWITCH ? minded_kind::SWITCH : minded_kind::NUMBER;
	one.number = *number;

	return minding_set ( of, one );

}

bool play::minding_look ( const minding_state& of, minded_kind kind, const char* name, double* number, const char** words ) {

	int32_t at = minding_find ( of, name );

	if ( at < 0 || of.kept [ at ].kind != kind )
		return false;

	if ( number )
		*number = of.kept [ at ].number;

	if ( words )
		*words = of.kept [ at ].words.get ( );

	return true;

}

bool play::minding_set ( minding_state& of, const minded& one ) {

	int32_t at = minding_find ( of, one.name.get ( ) );

	if ( at < 0 && of.kept.count ( ) >= MINDING_MOST )
		return false;

	if ( at < 0 ) {

		of.kept.push ( one );

	} else {

		minded& now = of.kept [ at ];

		if ( now.kind == one.kind && now.number == one.number && now.words == one.words )
			return true;

		now = one;

	}

	if ( of.changed == 0 )
		of.changed = os::clock_now ( );

	return true;

}

bool play::minding_drop ( minding_state& of, const char* name ) {

	int32_t at = minding_find ( of, name );

	if ( at < 0 )
		return false;

	of.kept.remove ( at );

	if ( of.changed == 0 )
		of.changed = os::clock_now ( );

	return true;

}

bool play::minding_name ( const char* name ) {

	int32_t size = 0;

	if ( !name )
		return false;

	for ( ; name [ size ] != 0; size++ ) {

		char letter = name [ size ];
		bool fine = ( letter >= 'a' && letter <= 'z' ) || ( letter >= '0' && letter <= '9' ) || letter == '-' || letter == '_' || letter == '.';

		if ( !fine || size >= MINDING_NAME_MOST )
			return false;

	}

	return size > 0;

}

int32_t play::minding_find ( const minding_state& of, const char* name ) {

	if ( !name )
		return -1;

	for ( int32_t i = 0; i < of.kept.count ( ); i++ )
		if ( of.kept [ i ].name == name )
			return i;

	return -1;

}

void play::minding_load ( minding_state& of ) {

	stock::list < uint8_t > bytes;

	if ( of.loaded )
		return;

	of.loaded = true;
	of.changed = 0;
	of.kept.clear ( );

	if ( !of.path.empty ( ) && os::file_exists ( of.path ) && os::file_load ( of.path, bytes ) == os::file_error::NONE )
		minding_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), of.kept );

}

void play::minding_read ( const char* letters, int32_t size, stock::list < minded >& out ) {

	stock::lines_document read;
	minding_state made;

	stock::lines_read ( letters, size, read );

	if ( !stock::lines_heads ( read, "choices" ) || stock::lines_version ( read ) > MINDING_VERSION )
		return;

	for ( int32_t line = 1; line < stock::lines_count ( read ); line++ ) {

		const stock::lines_token* value = stock::lines_token_at ( read, line, 2 );
		minded one;

		if ( !value || !stock::lines_words ( read, line, 1, one.name ) || !minding_name ( one.name.get ( ) ) )
			continue;

		if ( stock::lines_word_is ( read, line, 0, "number" ) && value->kind == stock::lines_kind::NUMBER ) {

			one.number = value->number;

		} else if ( stock::lines_word_is ( read, line, 0, "switch" ) && ( stock::lines_word_is ( read, line, 2, "on" ) || stock::lines_word_is ( read, line, 2, "off" ) ) ) {

			one.kind = minded_kind::SWITCH;
			one.number = stock::lines_word_is ( read, line, 2, "on" ) ? 1.0 : 0.0;

		} else if ( stock::lines_word_is ( read, line, 0, "words" ) && stock::lines_words ( read, line, 2, one.words ) && one.words.size ( ) <= MINDING_WORDS_MOST ) {

			one.kind = minded_kind::WORDS;

		} else {

			continue;

		}

		minding_set ( made, one );

	}

	out = stock::move ( made.kept );

}

void play::minding_number ( stock::lines_writer& lines, double number ) {

	bool whole = number >= -MINDING_WHOLE_MOST && number <= MINDING_WHOLE_MOST && static_cast < double > ( static_cast < int64_t > ( number ) ) == number;

	if ( whole )
		stock::lines_integer ( lines, static_cast < int64_t > ( number ) );
	else if ( static_cast < double > ( static_cast < float > ( number ) ) == number )
		stock::lines_number ( lines, static_cast < float > ( number ) );
	else
		stock::lines_number ( lines, number );

}

void play::minding_write ( const stock::list < minded >& kept, stock::list < uint8_t >& out ) {

	stock::lines_writer lines;

	stock::lines_word ( lines, "lathe" );
	stock::lines_word ( lines, "choices" );
	stock::lines_integer ( lines, MINDING_VERSION );
	stock::lines_end ( lines );

	for ( const minded& one : kept ) {

		const char* kinds [ 3 ] = { "number", "switch", "words" };

		stock::lines_word ( lines, kinds [ static_cast < int32_t > ( one.kind ) ] );
		stock::lines_text ( lines, one.name.get ( ) );

		if ( one.kind == minded_kind::NUMBER )
			minding_number ( lines, one.number );
		else if ( one.kind == minded_kind::SWITCH )
			stock::lines_word ( lines, one.number != 0.0 ? "on" : "off" );
		else
			stock::lines_text ( lines, one.words.get ( ) );

		stock::lines_end ( lines );

	}

	out.clear ( );
	out.add ( reinterpret_cast < const uint8_t* > ( lines.out.get ( ) ), lines.out.size ( ) );

}

bool play::minding_keep ( minding_state& of ) {

	stock::list < uint8_t > bytes;

	if ( of.changed == 0 )
		return true;

	of.changed = 0;

	if ( of.path.empty ( ) )
		return true;

	minding_write ( of.kept, bytes );

	return os::folder_ready ( stock::path_parent ( of.path ) ) && os::file_replace ( of.path, bytes ) == os::file_error::NONE;

}

void play::minding_settle ( play_state& state ) {

	minding_state& of = minding_of ( state );
	bool fine = true;

	{

		os::lock_hold hold ( of.guard );

		if ( of.changed == 0 || os::clock_now ( ) - of.changed < MINDING_WAIT )
			return;

		fine = minding_keep ( of );

	}

	if ( !fine && state.in )
		telling_wrong ( state.telling, *state.in, stock::writer ( ).add ( "the player's choices cannot be written to " ).add ( of.path ).take ( ) );

}

void play::minding_forget ( play_state& state ) {

	minding_state& of = minding_of ( state );
	os::lock_hold hold ( of.guard );

	minding_keep ( of );
	of.kept.clear ( );
	of.loaded = false;

}