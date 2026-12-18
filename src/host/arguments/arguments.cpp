#include "host/arguments/arguments.h"
#include "host/process/process.h"
#include "base/utf/utf.h"

void host::arguments_split ( const wchar_t* line, base::list < base::text >& out ) {

	base::list < wchar_t > made;
	int32_t at = 0;

	out.clear ( );

	if ( !line )
		return;

	if ( line [ at ] == L'"' ) {

		at++;

		while ( line [ at ] && line [ at ] != L'"' )
			made.push ( line [ at++ ] );

		if ( line [ at ] )
			at++;

	} else {

		while ( line [ at ] && line [ at ] != L' ' && line [ at ] != L'\t' )
			made.push ( line [ at++ ] );

	}

	out.push ( base::narrow ( made.data ( ), made.count ( ) ) );

	for ( ;; ) {

		while ( line [ at ] == L' ' || line [ at ] == L'\t' )
			at++;

		if ( !line [ at ] )
			return;

		bool quoted = false;

		made.clear ( );

		while ( line [ at ] && ( quoted || ( line [ at ] != L' ' && line [ at ] != L'\t' ) ) ) {

			int32_t slashes = 0;

			while ( line [ at ] == L'\\' ) {

				slashes++;
				at++;

			}

			if ( line [ at ] == L'"' ) {

				for ( int32_t i = 0; i < slashes / 2; i++ )
					made.push ( L'\\' );

				if ( slashes % 2 == 1 ) {

					made.push ( L'"' );

				} else if ( quoted && line [ at + 1 ] == L'"' ) {

					made.push ( L'"' );
					at++;

				} else {

					quoted = !quoted;

				}

				at++;

				continue;

			}

			for ( int32_t i = 0; i < slashes; i++ )
				made.push ( L'\\' );

			if ( slashes == 0 )
				made.push ( line [ at++ ] );

		}

		out.push ( base::narrow ( made.data ( ), made.count ( ) ) );

	}

}

void host::arguments_read ( base::list < base::text >& out ) {

	arguments_split ( process_command_line ( ), out );

}