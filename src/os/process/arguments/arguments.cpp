#include "os/process/arguments/arguments.h"
#include "os/process/control/control.h"
#include "os/linux/kernel/kernel.h"
#include "stock/strings/utf/utf.h"

void os::arguments_split ( const wchar_t* line, stock::list < stock::text >& out ) {

	stock::list < wchar_t > made;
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

	out.push ( stock::narrow ( made.data ( ), made.count ( ) ) );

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

		out.push ( stock::narrow ( made.data ( ), made.count ( ) ) );

	}

}

#if defined ( _WIN32 )

void os::arguments_read ( stock::list < stock::text >& out ) {

	arguments_split ( process_command_line ( ), out );

}

#elif defined ( __linux__ )

void os::arguments_read ( stock::list < stock::text >& out ) {

	out.clear ( );

	for ( int64_t i = 0; i < linux_process_now.argument_count; i++ )
		out.push ( stock::text ( linux_process_now.arguments [ i ] ) );

}

#endif