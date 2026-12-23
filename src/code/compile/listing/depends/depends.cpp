#include "code/compile/listing/depends/depends.h"

void code::depends_path ( const stock::text& path, stock::writer& out ) {

	for ( int32_t i = 0; i < path.size ( ); i++ ) {

		if ( path [ i ] == ' ' || path [ i ] == '#' )
			out.letter ( '\\' );
		else if ( path [ i ] == '$' )
			out.letter ( '$' );

		out.letter ( path [ i ] );

	}

}

void code::depends_write ( const expander& from, const depends_settings& settings, stock::writer& out ) {

	stock::list < stock::text > needed;

	needed.push ( from.files [ from.main_file ].path );

	for ( const stock::text& path : from.included ) {

		bool own = settings.system;

		for ( int32_t i = 0; i < from.files.count ( ) && !own; i++ )
			own = !from.files [ i ].renamed && from.files [ i ].path == path && from.files [ i ].found_in < settings.own_folders;

		if ( own && !needed.has ( path ) )
			needed.push ( path );

	}

	depends_path ( settings.target, out );
	out.letter ( ':' );

	for ( const stock::text& path : needed ) {

		out.add ( " \\\n  " );
		depends_path ( path, out );

	}

	out.letter ( '\n' );

	for ( int32_t i = 1; settings.stand_ins && i < needed.count ( ); i++ ) {

		depends_path ( needed [ i ], out );
		out.add ( ":\n" );

	}

}