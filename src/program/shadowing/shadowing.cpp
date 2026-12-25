#include "program/shadowing/shadowing.h"
#include "os/files/files/files.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

stock::text program::shadowing_plain ( const stock::text& path ) {

	stock::text plain = stock::path_normalize ( path );
	stock::writer out;

	for ( int32_t i = 0; i < plain.size ( ); i++ )
		out.letter ( stock::lower ( plain [ i ] ) );

	return out.take ( );

}

bool program::shadowing_under ( const stock::text& root, const stock::text& path, stock::text& out ) {

	int32_t size = root.size ( );

	if ( !path.starts ( root.get ( ) ) || ( path.size ( ) > size && path [ size ] != '/' ) )
		return false;

	out = path.size ( ) > size ? path.part ( size + 1, path.size ( ) - size - 1 ) : stock::text ( );

	return true;

}

bool program::shadowing_listed ( const stock::text& inside ) {

	return inside.starts ( SHADOWING_LISTED_ONE ) || inside.starts ( SHADOWING_LISTED_TWO );

}

void program::shadowing_lines ( const char* letters, int32_t amount, stock::list < stock::text >& out ) {

	int32_t from = 0;

	out.clear ( );

	for ( int32_t i = 0; i <= amount; i++ ) {

		if ( i < amount && letters [ i ] != '\n' )
			continue;

		if ( i > from )
			out.push ( stock::text ( letters + from, i - from ) );

		from = i + 1;

	}

}

void program::shadowing_options ( const stock::list < stock::text >& options, shadowing& into ) {

	const char* const others [ ] = { "imsvc", "external:", "isystem", "iquote", "idirafter", "/FI", "winsysroot", "iprefix", "iwithprefix" };

	for ( int32_t i = 0; i < options.count ( ); i++ ) {

		const stock::text& option = options [ i ];

		if ( ( option == "/I" || option == "-I" ) && i + 1 < options.count ( ) )
			into.folders.push ( shadowing_plain ( options [ ++i ] ) );
		else if ( option.starts ( "/I" ) || option.starts ( "-I" ) )
			into.folders.push ( shadowing_plain ( option.part ( 2, option.size ( ) - 2 ) ) );
		else
			for ( const char* other : others )
				into.unclear = into.unclear || option.find ( other ) >= 0;

	}

}

void program::shadowing_ask ( const stock::text& path, shadowing& into ) {

	stock::writer out;

	for ( int32_t i = 0; i < path.size ( ); i++ ) {

		if ( static_cast < uint8_t > ( path [ i ] ) >= 128 )
			into.unclear = true;

		out.letter ( path [ i ] == '\\' ? '/' : stock::lower ( path [ i ] ) );

	}

	stock::text plain = out.take ( );

	if ( stock::path_root ( plain ) > 0 )
		into.exact.push ( shadowing_plain ( plain ) );
	else if ( plain.empty ( ) || plain.starts ( "." ) || plain.find ( "./" ) >= 0 || plain.find ( "//" ) >= 0 )
		into.unclear = true;
	else
		into.asks.push ( plain );

}

void program::shadowing_line ( const stock::text& line, shadowing& into ) {

	int32_t at = 0;
	stock::writer word;

	while ( at < line.size ( ) && ( line [ at ] == ' ' || line [ at ] == '\t' ) )
		at++;

	while ( at < line.size ( ) && ( ( line [ at ] >= 'a' && line [ at ] <= 'z' ) || line [ at ] == '_' ) )
		word.letter ( line [ at++ ] );

	stock::text name = word.take ( );

	if ( line.find ( "include_alias" ) >= 0 || name == "import" || name == "embed" || ( name.empty ( ) && at < line.size ( ) && line [ at ] == '/' ) )
		into.unclear = true;

	if ( name == "include" || name == "include_next" ) {

		shadowing_quoted ( line, at, into );

		return;

	}

	for ( int32_t i = at; i < line.size ( ); i++ ) {

		stock::text rest = line.part ( i, line.size ( ) - i );
		int32_t size = rest.starts ( "__has_include_next" ) ? 18 : rest.starts ( "__has_include" ) ? 13 : rest.starts ( "__has_embed" ) ? 11 : 0;

		if ( size == 0 )
			continue;

		i += size;

		while ( i < line.size ( ) && ( line [ i ] == ' ' || line [ i ] == '\t' ) )
			i++;

		if ( i < line.size ( ) && line [ i ] == '(' )
			shadowing_quoted ( line, i + 1, into );
		else
			into.unclear = true;

	}

}

void program::shadowing_quoted ( const stock::text& line, int32_t at, shadowing& into ) {

	while ( at < line.size ( ) && ( line [ at ] == ' ' || line [ at ] == '\t' ) )
		at++;

	char closes = at < line.size ( ) && line [ at ] == '"' ? '"' : at < line.size ( ) && line [ at ] == '<' ? '>' : '\0';
	int32_t end = at + 1;

	while ( closes && end < line.size ( ) && line [ end ] != closes )
		end++;

	if ( !closes || end >= line.size ( ) )
		into.unclear = true;
	else
		shadowing_ask ( line.part ( at + 1, end - at - 1 ), into );

}

void program::shadowing_scan ( const char* letters, int32_t amount, shadowing& into ) {

	int32_t at = amount >= 3 && letters [ 0 ] == '\xEF' && letters [ 1 ] == '\xBB' && letters [ 2 ] == '\xBF' ? 3 : 0;

	while ( at < amount ) {

		while ( at < amount && ( letters [ at ] == ' ' || letters [ at ] == '\t' || letters [ at ] == '\r' || letters [ at ] == '\n' || letters [ at ] == '\f' || letters [ at ] == '\v' ) )
			at++;

		if ( at >= amount || letters [ at ] != '#' ) {

			bool first = true;

			for ( ; at < amount && letters [ at ] != '\n'; at++ ) {

				char next = at + 1 < amount ? letters [ at + 1 ] : '\n';

				if ( letters [ at ] == '*' && next == '/' ) {

					first = true;
					at++;

				} else if ( letters [ at ] != ' ' && letters [ at ] != '\t' ) {

					into.unclear = into.unclear || ( first && ( letters [ at ] == '#' || ( letters [ at ] == '%' && next == ':' ) ) );
					first = false;

				}

			}

			continue;

		}

		stock::writer line;

		for ( at++; at < amount && letters [ at ] != '\n'; at++ ) {

			int32_t next = at + 1;

			if ( letters [ at ] == '\\' ) {

				while ( next < amount && ( letters [ next ] == '\r' || letters [ next ] == ' ' || letters [ next ] == '\t' ) )
					next++;

				if ( next < amount && letters [ next ] == '\n' ) {

					at = next;

					continue;

				}

			}

			if ( letters [ at ] != '\r' )
				line.letter ( letters [ at ] );

		}

		shadowing_line ( line.take ( ), into );

	}

}

void program::shadowing_once ( stock::list < stock::text >& asks ) {

	stock::table < stock::text, bool > seen;

	for ( const stock::text& ask : asks )
		seen.set ( ask, true );

	asks = seen.keys;

}

void program::shadowing_explain ( const stock::list < stock::text >& names, const stock::text& source, const stock::text& header, shadowing& into ) {

	stock::table < stock::text, bool > asks;
	stock::table < stock::text, bool > exact;

	for ( const stock::text& ask : into.asks )
		asks.set ( ask, true );

	for ( const stock::text& one : into.exact )
		exact.set ( one, true );

	exact.set ( shadowing_plain ( source ), true );

	for ( const stock::text& name : names ) {

		stock::text plain = shadowing_plain ( name );
		bool known = exact.has ( plain ) || ( !header.empty ( ) && stock::path_stem ( plain ) == stock::path_stem ( shadowing_plain ( header ) ) );

		for ( int32_t i = 0; i < plain.size ( ) && !known; i++ )
			known = plain [ i ] == '/' && asks.has ( plain.part ( i + 1, plain.size ( ) - i - 1 ) );

		into.unclear = into.unclear || !known;

	}

}

void program::shadowing_find ( const shadowing& from, const stock::list < stock::text >& names, stock::list < stock::text >& out ) {

	stock::table < stock::text, bool > asks;
	stock::table < stock::text, bool > ends;
	stock::table < stock::text, bool > folders;

	out.clear ( );

	for ( const stock::text& ask : from.asks ) {

		asks.set ( ask, true );
		ends.set ( stock::path_name ( ask ), true );

	}

	for ( const stock::text& folder : from.folders )
		folders.set ( folder, true );

	for ( const stock::text& name : names )
		folders.set ( stock::path_parent ( shadowing_plain ( name ) ), true );

	for ( const stock::text& listed : from.listing ) {

		if ( !ends.has ( stock::path_name ( listed ) ) )
			continue;

		stock::text whole = stock::path_join ( from.root, listed );
		bool found = false;

		for ( int32_t i = from.root.size ( ); i < whole.size ( ) && !found; i++ )
			found = whole [ i ] == '/' && asks.has ( whole.part ( i + 1, whole.size ( ) - i - 1 ) ) && folders.has ( whole.part ( 0, i ) );

		if ( found )
			out.push ( listed );

	}

	shadowing_find_outside ( from, folders, out );

}

void program::shadowing_find_outside ( const shadowing& from, const stock::table < stock::text, bool >& folders, stock::list < stock::text >& out ) {

	stock::table < stock::text, bool > firsts;

	for ( const stock::text& ask : from.asks ) {

		int32_t slash = ask.find ( "/" );

		firsts.set ( slash >= 0 ? ask.part ( 0, slash ) : ask, true );

	}

	for ( const stock::text& folder : folders.keys ) {

		stock::text inside;
		bool below = shadowing_under ( from.root, folder, inside );

		if ( below && shadowing_listed ( stock::path_join ( inside, stock::text ( "x" ) ) ) )
			continue;

		for ( const stock::text& first : firsts.keys ) {

			if ( below && inside.empty ( ) && shadowing_listed ( stock::path_join ( first, stock::text ( "x" ) ) ) )
				continue;

			stock::text place = stock::path_join ( folder, first );

			if ( !os::file_exists ( place ) )
				continue;

			for ( const stock::text& ask : from.asks ) {

				stock::text whole = stock::path_join ( folder, ask );

				if ( ( ask == first || ask.starts ( stock::path_join ( first, stock::text ( "x" ) ).part ( 0, first.size ( ) + 1 ).get ( ) ) ) && os::file_exists ( whole ) )
					out.push ( stock::writer ( ).letter ( SHADOWING_ELSEWHERE ).add ( whole ).take ( ) );

			}

		}

	}

}