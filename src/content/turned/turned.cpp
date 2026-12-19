#include "content/turned/turned.h"
#include "models/loading/loading.h"
#include "os/files/files/files.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/codecs/hex/hex.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool content::turned_is ( const stock::text& path ) {

	return path.ends ( TURNED_ENDING ) && path.size ( ) > stock::length ( TURNED_ENDING );

}

stock::text content::turned_output ( const stock::text& path, const char* ending ) {

	stock::text stem = turned_is ( path ) ? path.part ( 0, path.size ( ) - stock::length ( TURNED_ENDING ) ) : path;

	return stock::text ( stock::writer ( ).add ( stem ).add ( ending ).get ( ) );

}

void content::turned_settings_write ( const turned_sheet& from, stock::lines_writer& out ) {

	stock::lines_word ( out, "model" );
	stock::lines_text ( out, from.model.get ( ), from.model.size ( ) );
	stock::lines_end ( out );

	for ( const stock::text& clip : from.clips ) {

		stock::lines_word ( out, "clip" );
		stock::lines_text ( out, clip.get ( ), clip.size ( ) );
		stock::lines_end ( out );

	}

	for ( float yaw : from.yaws ) {

		stock::lines_word ( out, "angle" );
		stock::lines_number ( out, yaw );
		stock::lines_end ( out );

	}

	stock::lines_word ( out, "pitch" );
	stock::lines_number ( out, from.pitch );
	stock::lines_end ( out );
	stock::lines_word ( out, "rate" );
	stock::lines_number ( out, from.rate );
	stock::lines_end ( out );
	stock::lines_word ( out, "cell" );
	stock::lines_integer ( out, from.cell );
	stock::lines_end ( out );
	stock::lines_word ( out, "light" );
	stock::lines_word ( out, from.lit ? "lit" : "flat" );
	stock::lines_end ( out );

	if ( !from.palette.empty ( ) ) {

		stock::lines_word ( out, "palette" );
		stock::lines_text ( out, from.palette.get ( ), from.palette.size ( ) );
		stock::lines_end ( out );

	}

	if ( !from.outline.empty ( ) ) {

		stock::lines_word ( out, "outline" );
		stock::lines_text ( out, from.outline.get ( ), from.outline.size ( ) );
		stock::lines_end ( out );

	}

}

stock::text content::turned_text ( const turned_sheet& from ) {

	stock::lines_writer out;

	out.out.add ( TURNED_HEADER ).letter ( '\n' );
	turned_settings_write ( from, out );

	if ( from.columns <= 0 )
		return stock::text ( out.out.get ( ) );

	stock::writer source;
	stock::writer settings;

	source.hex ( from.source, 16 );
	settings.hex ( from.settings, 16 );
	stock::lines_word ( out, "source" );
	stock::lines_text ( out, source.get ( ), source.size ( ) );
	stock::lines_end ( out );
	stock::lines_word ( out, "settings" );
	stock::lines_text ( out, settings.get ( ), settings.size ( ) );
	stock::lines_end ( out );
	stock::lines_word ( out, "sheet" );
	stock::lines_integer ( out, from.columns );
	stock::lines_integer ( out, from.rows );
	stock::lines_number ( out, from.pixels );
	stock::lines_number ( out, from.pivot [ 0 ] );
	stock::lines_number ( out, from.pivot [ 1 ] );
	stock::lines_number ( out, from.near );
	stock::lines_number ( out, from.far );
	stock::lines_end ( out );

	for ( const turned_row& row : from.made ) {

		stock::lines_word ( out, "row" );
		stock::lines_text ( out, row.clip.get ( ), row.clip.size ( ) );
		stock::lines_number ( out, row.yaw );
		stock::lines_integer ( out, row.frames );
		stock::lines_end ( out );

	}

	return stock::text ( out.out.get ( ) );

}

uint64_t content::turned_hex ( const char* letters, int32_t size ) {

	uint64_t value = 0;

	for ( int32_t i = 0; letters && i < size && i < 16; i++ ) {

		int32_t digit = stock::hex_value ( letters [ i ] );

		if ( digit < 0 )
			return 0;

		value = value << 4 | static_cast < uint64_t > ( digit );

	}

	return value;

}

bool content::turned_parse ( const char* letters, int32_t size, turned_sheet& out, stock::text& why ) {

	stock::lines_document read;

	out = turned_sheet ( );

	if ( !letters || size <= 0 || !stock::lines_read ( letters, size, read ) ) {

		why = letters && size > 0 ? read.problem : stock::text ( "it is empty" );

		return false;

	}

	const stock::lines_token* version = stock::lines_token_at ( read, 0, 2 );

	if ( stock::lines_count ( read ) == 0 || stock::lines_tokens ( read, 0 ) != 3 || !stock::lines_word_is ( read, 0, 0, "lathe" ) || !stock::lines_word_is ( read, 0, 1, "turned" ) || !version || version->kind != stock::lines_kind::NUMBER || version->integer != 1 ) {

		why = stock::text ( "it does not start with lathe turned 1" );

		return false;

	}

	for ( int32_t line = 1; line < stock::lines_count ( read ); line++ ) {

		int32_t count = stock::lines_tokens ( read, line );
		const stock::lines_token* second = stock::lines_token_at ( read, line, 1 );
		bool text = second && second->kind == stock::lines_kind::TEXT;
		bool number = second && second->kind == stock::lines_kind::NUMBER;
		stock::text value = text ? stock::text ( stock::lines_letters ( read, second ), second->text_size ) : stock::text ( );

		if ( count < 2 )
			continue;

		if ( stock::lines_word_is ( read, line, 0, "model" ) && text ) {

			out.model = value;

		} else if ( stock::lines_word_is ( read, line, 0, "clip" ) && text ) {

			out.clips.push ( value );

		} else if ( stock::lines_word_is ( read, line, 0, "angle" ) && number ) {

			out.yaws.push ( static_cast < float > ( second->number ) );

		} else if ( stock::lines_word_is ( read, line, 0, "pitch" ) && number ) {

			out.pitch = static_cast < float > ( second->number );

		} else if ( stock::lines_word_is ( read, line, 0, "rate" ) && number ) {

			out.rate = static_cast < float > ( second->number );

		} else if ( stock::lines_word_is ( read, line, 0, "cell" ) && number ) {

			out.cell = static_cast < int32_t > ( second->integer );

		} else if ( stock::lines_word_is ( read, line, 0, "light" ) ) {

			out.lit = !stock::lines_word_is ( read, line, 1, "flat" );

		} else if ( stock::lines_word_is ( read, line, 0, "palette" ) && text ) {

			out.palette = value;

		} else if ( stock::lines_word_is ( read, line, 0, "outline" ) && text ) {

			out.outline = value;

		} else if ( stock::lines_word_is ( read, line, 0, "source" ) && text ) {

			out.source = turned_hex ( value.get ( ), value.size ( ) );

		} else if ( stock::lines_word_is ( read, line, 0, "settings" ) && text ) {

			out.settings = turned_hex ( value.get ( ), value.size ( ) );

		} else if ( stock::lines_word_is ( read, line, 0, "sheet" ) && count == 8 ) {

			float numbers [ 7 ] = { };
			bool fine = true;

			for ( int32_t i = 0; i < 7; i++ ) {

				const stock::lines_token* one = stock::lines_token_at ( read, line, i + 1 );

				fine = fine && one && one->kind == stock::lines_kind::NUMBER;
				numbers [ i ] = fine ? static_cast < float > ( one->number ) : 0.0f;

			}

			if ( !fine ) {

				why = stock::text ( "its sheet line is not seven numbers" );

				return false;

			}

			out.columns = static_cast < int32_t > ( numbers [ 0 ] );
			out.rows = static_cast < int32_t > ( numbers [ 1 ] );
			out.pixels = numbers [ 2 ];
			out.pivot [ 0 ] = numbers [ 3 ];
			out.pivot [ 1 ] = numbers [ 4 ];
			out.near = numbers [ 5 ];
			out.far = numbers [ 6 ];

		} else if ( stock::lines_word_is ( read, line, 0, "row" ) && text && count == 4 ) {

			const stock::lines_token* yaw = stock::lines_token_at ( read, line, 2 );
			const stock::lines_token* frames = stock::lines_token_at ( read, line, 3 );
			turned_row row;

			if ( !yaw || !frames || yaw->kind != stock::lines_kind::NUMBER || frames->kind != stock::lines_kind::NUMBER )
				continue;

			row.clip = value;
			row.yaw = static_cast < float > ( yaw->number );
			row.frames = static_cast < int32_t > ( frames->integer );
			out.made.push ( row );

		}

	}

	if ( out.model.empty ( ) ) {

		why = stock::text ( "it names no model" );

		return false;

	}

	if ( out.yaws.empty ( ) )
		out.yaws.push ( 0.0f );

	return true;

}

bool content::turned_load ( const stock::text& file, turned_sheet& out, stock::text& why ) {

	stock::list < uint8_t > bytes;
	int64_t size = 0;

	if ( os::file_size ( file, size ) != os::file_error::NONE || size <= 0 || size > TURNED_BYTES_MOST || os::file_load ( file, bytes ) != os::file_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "cannot read " ).add ( file ).get ( ) );

		return false;

	}

	return turned_parse ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), out, why );

}

bool content::turned_save ( const stock::text& file, const turned_sheet& from, stock::text& why ) {

	stock::text written = turned_text ( from );

	if ( os::file_replace ( file, written.get ( ), written.size ( ) ) != os::file_error::NONE ) {

		why = stock::text ( stock::writer ( ).add ( "cannot write " ).add ( file ).get ( ) );

		return false;

	}

	return true;

}

uint64_t content::turned_settings_hash ( const turned_sheet& from ) {

	stock::lines_writer out;

	turned_settings_write ( from, out );

	return stock::hash_bytes ( out.out.get ( ), out.out.size ( ) );

}

uint64_t content::turned_file_hash ( const stock::text& file, uint64_t seed ) {

	stock::list < uint8_t > bytes;

	if ( os::file_load ( file, bytes ) != os::file_error::NONE )
		return stock::hash_fold ( seed, TURNED_MISSING );

	return stock::hash_bytes ( bytes.data ( ), bytes.count ( ), seed );

}

bool content::turned_palette_file ( const turned_sheet& from ) {

	return !from.palette.empty ( ) && from.palette.get ( ) [ 0 ] != '#';

}

uint64_t content::turned_source_hash ( const stock::text& root, const turned_sheet& from ) {

	bool rooted = stock::path_is_absolute ( from.model ) || root.empty ( );
	stock::text full = rooted ? from.model : stock::path_join ( root, from.model );
	stock::list < stock::text > sides;
	uint64_t hash = turned_file_hash ( full, 0 );

	models::loading_side_files ( full, sides );

	for ( const stock::text& side : sides )
		hash = turned_file_hash ( side, hash );

	if ( turned_palette_file ( from ) )
		hash = turned_file_hash ( root.empty ( ) ? from.palette : stock::path_join ( root, from.palette ), hash );

	return hash;

}

bool content::turned_stale ( const stock::text& root, const stock::text& path, const turned_sheet& from, stock::text& why ) {

	bool rooted = stock::path_is_absolute ( path ) || root.empty ( );
	stock::text full = rooted ? path : stock::path_join ( root, path );
	const char* endings [ 3 ] = { TURNED_COLOR, TURNED_NORMALS, TURNED_DEPTH };

	if ( from.columns <= 0 ) {

		why = stock::text ( "it has not been turned yet" );

		return true;

	}

	if ( turned_settings_hash ( from ) != from.settings ) {

		why = stock::text ( "its settings changed since it was turned" );

		return true;

	}

	if ( turned_source_hash ( root, from ) != from.source ) {

		why = stock::text ( "the model or the palette changed since it was turned" );

		return true;

	}

	for ( const char* ending : endings ) {

		stock::text made = turned_output ( full, ending );

		if ( !os::file_exists ( made ) ) {

			why = stock::text ( stock::writer ( ).add ( stock::path_name ( made ) ).add ( " is missing" ).get ( ) );

			return true;

		}

	}

	why = stock::text ( "it matches its model" );

	return false;

}