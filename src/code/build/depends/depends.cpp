#include "code/build/depends/depends.h"
#include "stock/strings/writer/writer.h"

bool code::depends_read ( const char* letters, int32_t size, stock::list < stock::text >& out ) {

	stock::writer word;
	bool target = true;
	bool seen_target = false;
	int32_t at = 0;

	out.clear ( );

	auto finish = [ & ] ( ) {

		if ( word.size ( ) == 0 )
			return;

		if ( target ) {

			if ( word.get ( ) [ word.size ( ) - 1 ] == ':' ) {

				target = false;
				seen_target = true;

			}

		} else {

			out.push ( stock::text ( word.get ( ), word.size ( ) ) );

		}

		word.clear ( );

	};

	while ( at < size ) {

		char letter = letters [ at ];

		if ( letter == '\\' && at + 1 < size && ( letters [ at + 1 ] == '\n' || letters [ at + 1 ] == '\r' ) ) {

			finish ( );
			at += letters [ at + 1 ] == '\r' && at + 2 < size && letters [ at + 2 ] == '\n' ? 3 : 2;

			continue;

		}

		if ( letter == '\\' && at + 1 < size && ( letters [ at + 1 ] == ' ' || letters [ at + 1 ] == '#' ) ) {

			word.letter ( letters [ at + 1 ] );
			at += 2;

			continue;

		}

		if ( letter == '$' && at + 1 < size && letters [ at + 1 ] == '$' ) {

			word.letter ( '$' );
			at += 2;

			continue;

		}

		if ( letter == ' ' || letter == '\t' || letter == '\r' ) {

			finish ( );
			at++;

			continue;

		}

		if ( letter == '\n' ) {

			finish ( );
			target = true;
			at++;

			continue;

		}

		if ( target && letter == ':' && ( at + 1 >= size || letters [ at + 1 ] == ' ' || letters [ at + 1 ] == '\t' || letters [ at + 1 ] == '\r' || letters [ at + 1 ] == '\n' ) ) {

			word.letter ( ':' );
			finish ( );
			at++;

			continue;

		}

		word.letter ( letter );
		at++;

	}

	finish ( );

	return seen_target;

}