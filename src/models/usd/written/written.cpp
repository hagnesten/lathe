#include "models/usd/written/written.h"
#include "stock/essentials/basics/basics.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

bool models::written_is ( const uint8_t* bytes, int64_t size ) {

	return size >= 6 && stock::bytes_equal ( bytes, "#usda ", 6 );

}

bool models::written_fail ( written_reading& state, const char* what ) {

	int32_t line = 1;

	if ( !state.why.empty ( ) )
		return false;

	for ( int32_t i = 0; i < state.at && i < state.end; i++ )
		line += state.layer->bytes [ i ] == '\n';

	state.why = stock::writer ( ).add ( "line " ).number ( line ).add ( ": " ).add ( what ).take ( );

	return false;

}

char models::written_next ( written_reading& state ) {

	const uint8_t* letters = state.layer->bytes.data ( );

	while ( state.at < state.end ) {

		char letter = static_cast < char > ( letters [ state.at ] );
		char after = state.at + 1 < state.end ? static_cast < char > ( letters [ state.at + 1 ] ) : ' ';

		if ( letter == '#' || ( letter == '/' && after == '/' ) ) {

			while ( state.at < state.end && letters [ state.at ] != '\n' )
				state.at++;

		} else if ( letter == '/' && after == '*' ) {

			state.at += 2;

			while ( state.at + 1 < state.end && !( letters [ state.at ] == '*' && letters [ state.at + 1 ] == '/' ) )
				state.at++;

			state.at = stock::min ( state.at + 2, state.end );

		} else if ( letter == ' ' || letter == '\t' || letter == '\r' || letter == '\n' ) {

			state.at++;

		} else {

			return letter;

		}

	}

	return 0;

}

bool models::written_take ( written_reading& state, char letter ) {

	if ( written_next ( state ) != letter || state.at >= state.end )
		return false;

	state.at++;

	return true;

}

bool models::written_need ( written_reading& state, char letter ) {

	const char wanted [ 2 ] = { letter, 0 };

	if ( written_take ( state, letter ) )
		return true;

	return written_fail ( state, stock::writer ( ).add ( "there is no " ).add ( wanted ).add ( " where one belongs" ).take ( ).get ( ) );

}

stock::text models::written_word ( written_reading& state ) {

	written_next ( state );

	const char* letters = reinterpret_cast < const char* > ( state.layer->bytes.data ( ) );
	int32_t from = state.at;

	while ( state.at < state.end ) {

		char letter = letters [ state.at ];
		char low = stock::lower ( letter );

		if ( !( low >= 'a' && low <= 'z' ) && letter != '_' && letter != ':' && !( letter & 0x80 ) && !( state.at > from && stock::scan_digit ( letter ) ) )
			break;

		state.at++;

	}

	return stock::text ( letters + from, state.at - from );

}

bool models::written_letters ( written_reading& state, stock::text& out ) {

	const char* letters = reinterpret_cast < const char* > ( state.layer->bytes.data ( ) );
	char mark = written_next ( state );
	stock::writer made;

	if ( mark != '"' && mark != '\'' )
		return written_fail ( state, "there is no text where one belongs" );

	bool long_one = state.at + 2 < state.end && letters [ state.at + 1 ] == mark && letters [ state.at + 2 ] == mark;
	int32_t from = state.at;
	int32_t marks = long_one ? 3 : 1;

	state.at += marks;

	while ( state.at < state.end ) {

		char letter = letters [ state.at ];

		if ( letter == mark && ( !long_one || ( state.at + 2 < state.end && letters [ state.at + 1 ] == mark && letters [ state.at + 2 ] == mark ) ) ) {

			state.at += marks;
			out = made.take ( );

			return true;

		}

		if ( letter == '\n' && !long_one )
			break;

		if ( letter == '\\' && state.at + 1 < state.end ) {

			letter = letters [ ++state.at ];
			letter = letter == 'n' ? '\n' : letter == 't' ? '\t' : letter == 'r' ? '\r' : letter;

		}

		if ( letter != 0 )
			made.letter ( letter );

		state.at++;

	}

	state.at = from;

	return written_fail ( state, "a text is not closed" );

}

bool models::written_asset ( written_reading& state, stock::text& out ) {

	const char* letters = reinterpret_cast < const char* > ( state.layer->bytes.data ( ) );

	if ( !written_need ( state, '@' ) )
		return false;

	bool long_one = state.at + 1 < state.end && letters [ state.at ] == '@' && letters [ state.at + 1 ] == '@';

	state.at += long_one ? 2 : 0;

	int32_t from = state.at;

	for ( ; state.at < state.end && letters [ state.at ] != '\n'; state.at++ ) {

		if ( letters [ state.at ] != '@' || ( long_one && ( state.at + 2 >= state.end || letters [ state.at + 1 ] != '@' || letters [ state.at + 2 ] != '@' ) ) )
			continue;

		out = stock::text ( letters + from, state.at - from );
		state.at += long_one ? 3 : 1;

		return true;

	}

	state.at = from;

	return written_fail ( state, "the name of a file is not closed" );

}

stock::text models::written_path_full ( const stock::text& prim, const stock::text& written ) {

	stock::text base = prim;
	stock::text rest = written;

	if ( written.empty ( ) || written [ 0 ] == '/' )
		return written;

	while ( base.ends ( "}" ) )
		base = base.part ( 0, stock::max ( base.find_last ( '{' ), 0 ) );

	while ( rest.starts ( ".." ) ) {

		base = base.part ( 0, stock::max ( base.find_last ( '/' ), 0 ) );
		rest = rest.part ( 2, rest.size ( ) - 2 );

		if ( rest.starts ( "/" ) )
			rest = rest.part ( 1, rest.size ( ) - 1 );

	}

	if ( base.empty ( ) )
		base = stock::text ( "/" );

	return rest.empty ( ) || rest == "." ? base : rest [ 0 ] == '.' ? stock::writer ( ).add ( base ).add ( rest ).take ( ) : usd_child ( base, rest );

}

bool models::written_path ( written_reading& state, const stock::text& prim, stock::text& out ) {

	const char* letters = reinterpret_cast < const char* > ( state.layer->bytes.data ( ) );

	if ( !written_need ( state, '<' ) )
		return false;

	int32_t from = state.at;

	while ( state.at < state.end && letters [ state.at ] != '>' && letters [ state.at ] != '\n' && state.at - from < USD_PATH_MOST )
		state.at++;

	if ( state.at >= state.end || letters [ state.at ] != '>' )
		return written_fail ( state, "a path is not closed" );

	out = written_path_full ( prim, stock::text ( letters + from, state.at - from ) );
	state.at++;

	return true;

}

bool models::written_pass_block ( written_reading& state ) {

	int32_t from = state.at;
	int32_t open = 0;
	stock::text passed;

	while ( true ) {

		char letter = written_next ( state );

		if ( state.at >= state.end )
			break;

		if ( letter == '"' || letter == '\'' ) {

			if ( !written_letters ( state, passed ) )
				return false;

			continue;

		}

		if ( letter == '@' ) {

			if ( !written_asset ( state, passed ) )
				return false;

			continue;

		}

		open += letter == '{' || letter == '[' || letter == '(' ? 1 : letter == '}' || letter == ']' || letter == ')' ? -1 : 0;
		state.at++;

		if ( open <= 0 )
			return true;

	}

	state.at = from;

	return written_fail ( state, "a bracket is not closed" );

}

bool models::written_value ( written_reading& state, const stock::text& prim, usd_value& out, int32_t depth ) {

	const char* letters = reinterpret_cast < const char* > ( state.layer->bytes.data ( ) );
	char letter = written_next ( state );
	stock::text word;

	if ( depth > USD_NEST_MOST )
		return written_fail ( state, "a value nests too deep" );

	if ( letter == '[' || letter == '(' ) {

		char close = letter == '[' ? ']' : ')';

		out.array = out.array || letter == '[';
		state.at++;

		while ( !written_take ( state, close ) ) {

			if ( !written_value ( state, prim, out, depth + 1 ) )
				return false;

			if ( !written_take ( state, ',' ) && written_next ( state ) != close )
				return written_need ( state, close );

		}

		return true;

	}

	if ( letter == '{' )
		return written_pass_block ( state );

	if ( letter == '"' || letter == '\'' || letter == '@' || letter == '<' ) {

		if ( !( letter == '@' ? written_asset ( state, word ) : letter == '<' ? written_path ( state, prim, word ) : written_letters ( state, word ) ) )
			return false;

		out.words.push ( stock::move ( word ) );

		return true;

	}

	double number = 0.0;
	stock::scanned read = stock::scan_real ( letters + state.at, stock::min ( state.end - state.at, WRITTEN_NUMBER_LETTERS ), number );

	if ( state.at < state.end && read.fine && read.used > 0 && ( stock::scan_digit ( letter ) || letter == '-' || letter == '+' || letter == '.' ) ) {

		if ( out.numbers.count ( ) >= USD_NUMBERS_MOST )
			return written_fail ( state, "a list is longer than Lathe takes" );

		state.at += read.used;
		out.numbers.push ( number );

		return true;

	}

	bool under = written_take ( state, '-' );

	word = written_word ( state );

	if ( word.empty ( ) )
		return written_fail ( state, "there is no value where one belongs" );

	if ( word == "None" )
		out.blocked = depth == 0;
	else if ( word == "true" || word == "false" )
		out.numbers.push ( word == "true" ? 1.0 : 0.0 );
	else if ( word == "inf" )
		out.numbers.push ( under ? -__builtin_inf ( ) : __builtin_inf ( ) );
	else if ( word == "nan" )
		out.numbers.push ( __builtin_nan ( "" ) );
	else
		out.words.push ( word );

	return true;

}

bool models::written_typed ( written_reading& state, const stock::text& prim, usd_type type, bool array, usd_value& out ) {

	usd_shape shape = usd_shape_of ( type );

	out = usd_value ( );

	if ( !written_value ( state, prim, out, 0 ) )
		return false;

	out.type = type;
	out.array = array;
	out.width = shape.width;

	if ( out.numbers.count ( ) % shape.width != 0 || ( !array && !out.blocked && shape.bytes > 0 && out.numbers.count ( ) + out.words.count ( ) != shape.width ) )
		return written_fail ( state, "a value has another count of numbers than its type" );

	if ( type != usd_type::QUATERNION_DOUBLE && type != usd_type::QUATERNION_FLOAT && type != usd_type::QUATERNION_HALF )
		return true;

	for ( int32_t i = 0; i + 3 < out.numbers.count ( ); i += 4 ) {

		double whole = out.numbers [ i ];

		for ( int32_t k = 0; k < 3; k++ )
			out.numbers [ i + k ] = out.numbers [ i + k + 1 ];

		out.numbers [ i + 3 ] = whole;

	}

	return true;

}

bool models::written_hold ( written_reading& state, usd_held& held, int32_t& at ) {

	at = state.layer->held.count ( );

	if ( at >= WRITTEN_HELD_MOST )
		return written_fail ( state, "the file has more values than Lathe takes" );

	state.layer->held.push ( stock::move ( held ) );

	return true;

}

bool models::written_times ( written_reading& state, const stock::text& prim, usd_type type, bool array, usd_held& out ) {

	if ( !written_need ( state, '{' ) )
		return false;

	while ( !written_take ( state, '}' ) ) {

		usd_value time;
		usd_held one;
		int32_t at = -1;

		if ( !written_typed ( state, prim, usd_type::DOUBLE, false, time ) || !written_need ( state, ':' ) || !written_typed ( state, prim, type, array, one.value ) || !written_hold ( state, one, at ) )
			return false;

		if ( time.numbers.count ( ) != 1 )
			return written_fail ( state, "a time is no number" );

		out.times.push ( time.numbers [ 0 ] );
		out.samples.push ( at );

		if ( !written_take ( state, ',' ) && written_next ( state ) != '}' )
			return written_need ( state, '}' );

	}

	return true;

}

int32_t models::written_spec ( written_reading& state, const stock::text& path, usd_form form ) {

	if ( path.size ( ) > USD_PATH_MOST || !usd_spec_make ( *state.layer, path, form ) ) {

		written_fail ( state, "the file has more parts than Lathe takes" );

		return -1;

	}

	return *state.layer->places.find ( path );

}

bool models::written_put ( written_reading& state, int32_t spec, const char* name, usd_held& held ) {

	usd_field one;

	one.name = usd_token ( *state.layer, name );

	if ( !written_hold ( state, held, one.held ) )
		return false;

	for ( usd_field& known : state.layer->specs [ spec ].fields ) {

		if ( known.name != one.name )
			continue;

		known.held = one.held;

		return true;

	}

	state.layer->specs [ spec ].fields.push ( one );

	return true;

}

bool models::written_offset ( written_reading& state, double& offset, double& scale ) {

	if ( !written_take ( state, '(' ) )
		return true;

	while ( !written_take ( state, ')' ) ) {

		stock::text name = written_word ( state );
		usd_value value;

		if ( name.empty ( ) || !written_need ( state, '=' ) || !written_value ( state, stock::text ( ), value, 0 ) )
			return written_fail ( state, "a shift in time cannot be read" );

		if ( value.numbers.count ( ) == 1 && name == "offset" )
			offset = value.numbers [ 0 ];

		if ( value.numbers.count ( ) == 1 && name == "scale" )
			scale = value.numbers [ 0 ];

		written_take ( state, ';' );

	}

	return true;

}

bool models::written_items ( written_reading& state, const stock::text& prim, stock::list < usd_item >& out ) {

	bool many = written_take ( state, '[' );

	while ( !many || !written_take ( state, ']' ) ) {

		usd_item one;
		char letter = written_next ( state );

		if ( letter == '"' || letter == '\'' ) {

			if ( !written_letters ( state, one.path ) )
				return false;

		} else if ( letter == '@' || letter == '<' ) {

			if ( letter == '@' && !written_asset ( state, one.asset ) )
				return false;

			if ( written_next ( state ) == '<' && !written_path ( state, prim, one.path ) )
				return false;

			if ( !written_offset ( state, one.offset, one.scale ) )
				return false;

		} else if ( !( written_word ( state ) == "None" ) ) {

			return written_fail ( state, "a list has something in it that does not belong there" );

		} else {

			return !many || written_need ( state, ']' );

		}

		out.push ( stock::move ( one ) );

		if ( !many )
			return true;

		if ( !written_take ( state, ',' ) && written_next ( state ) != ']' )
			return written_need ( state, ']' );

	}

	return true;

}

bool models::written_is_change ( const stock::text& word ) {

	return word == "prepend" || word == "append" || word == "add" || word == "delete" || word == "reorder";

}

bool models::written_listing ( written_reading& state, const stock::text& prim, int32_t spec, const char* name, const stock::text& change ) {

	usd_layer& layer = *state.layer;
	usd_items kind = change == "prepend" ? usd_items::FRONT : change == "append" ? usd_items::BACK : change == "add" ? usd_items::ADDED : change == "delete" ? usd_items::GONE : change == "reorder" ? usd_items::ORDER : usd_items::WHOLE;
	const usd_field* known = usd_field_of ( layer, layer.specs [ spec ], name );
	int32_t at = known ? layer.held [ known->held ].listing : -1;

	if ( at < 0 ) {

		usd_held held;

		at = layer.listings.count ( );
		held.listing = at;
		layer.listings.push ( usd_listing ( ) );

		if ( !written_put ( state, spec, name, held ) )
			return false;

	}

	layer.listings [ at ].whole = layer.listings [ at ].whole || kind == usd_items::WHOLE;

	return written_items ( state, prim, layer.listings [ at ].items [ static_cast < int32_t > ( kind ) ] );

}

bool models::written_selections ( written_reading& state, int32_t spec ) {

	usd_held held;

	held.value.type = usd_type::SELECTIONS;

	if ( !written_need ( state, '{' ) )
		return false;

	while ( !written_take ( state, '}' ) ) {

		stock::text set;
		stock::text picked;

		if ( !( written_word ( state ) == "string" ) )
			return written_fail ( state, "a choice of variant does not start with string" );

		char letter = written_next ( state );

		if ( letter != '"' && letter != '\'' )
			set = written_word ( state );
		else if ( !written_letters ( state, set ) )
			return false;

		if ( !written_need ( state, '=' ) || !written_letters ( state, picked ) )
			return false;

		held.value.words.push ( set );
		held.value.words.push ( picked );
		written_take ( state, ';' );

	}

	return written_put ( state, spec, "variantSelection", held );

}

bool models::written_layers ( written_reading& state, int32_t spec ) {

	stock::list < usd_item > items;
	usd_held names;
	usd_held shifts;

	if ( !written_items ( state, stock::text ( ), items ) )
		return false;

	names.value.type = usd_type::STRINGS;
	names.value.array = true;
	shifts.value.type = usd_type::OFFSETS;

	for ( const usd_item& one : items ) {

		names.value.words.push ( one.asset );
		shifts.value.numbers.push ( one.offset );
		shifts.value.numbers.push ( one.scale );

	}

	return written_put ( state, spec, "subLayers", names ) && written_put ( state, spec, "subLayerOffsets", shifts );

}

bool models::written_meta ( written_reading& state, const stock::text& prim, int32_t spec ) {

	const char* const written [ 7 ] = { "references", "payload", "inherits", "specializes", "variantSets", "apiSchemas", "connectionPaths" };
	const char* const kept [ 7 ] = { "references", "payload", "inheritPaths", "specializes", "variantSetNames", "apiSchemas", "connectionPaths" };

	if ( !written_take ( state, '(' ) )
		return true;

	while ( !written_take ( state, ')' ) ) {

		char letter = written_next ( state );
		stock::text change;
		stock::text word;
		bool listed = false;

		if ( written_take ( state, ';' ) )
			continue;

		if ( letter == '"' || letter == '\'' ) {

			if ( !written_letters ( state, word ) )
				return false;

			continue;

		}

		word = written_word ( state );

		if ( written_is_change ( word ) ) {

			change = word;
			word = written_word ( state );

		}

		if ( word.empty ( ) )
			return written_fail ( state, "there is no name where one belongs" );

		if ( !written_need ( state, '=' ) )
			return false;

		for ( int32_t i = 0; i < 7 && !listed; i++ ) {

			if ( !( word == written [ i ] ) )
				continue;

			listed = true;

			if ( !written_listing ( state, prim, spec, kept [ i ], change ) )
				return false;

		}

		if ( listed )
			continue;

		if ( word == "variants" || word == "subLayers" ) {

			if ( !( word == "variants" ? written_selections ( state, spec ) : written_layers ( state, spec ) ) )
				return false;

			continue;

		}

		usd_held held;

		if ( !written_value ( state, prim, held.value, 0 ) || !written_put ( state, spec, word.get ( ), held ) )
			return false;

	}

	return true;

}

bool models::written_property ( written_reading& state, const stock::text& prim, int32_t owner, const stock::text& first ) {

	stock::text change;
	stock::text word = first;
	bool array = false;
	bool listed = false;
	usd_type type = usd_type::NONE;

	if ( written_is_change ( word ) ) {

		change = word;
		word = written_word ( state );

		if ( word == "nameChildren" || word == "properties" ) {

			usd_value passed;

			return written_need ( state, '=' ) && written_value ( state, prim, passed, 0 );

		}

	}

	while ( word == "custom" || word == "uniform" || word == "varying" || word == "config" )
		word = written_word ( state );

	bool relation = word == "rel";
	stock::text name;

	if ( !relation && written_take ( state, '[' ) ) {

		array = true;

		if ( !written_need ( state, ']' ) )
			return false;

	}

	name = written_word ( state );

	if ( word.empty ( ) || name.empty ( ) )
		return written_fail ( state, "a property has no type or no name" );

	if ( !relation )
		usd_type_named ( word, type, listed );

	stock::text path = stock::writer ( ).add ( prim ).add ( "." ).add ( name ).take ( );
	int32_t known = state.layer->specs.count ( );
	int32_t spec = written_spec ( state, path, relation ? usd_form::RELATION : usd_form::ATTRIBUTE );
	stock::text part = written_take ( state, '.' ) ? written_word ( state ) : stock::text ( );

	if ( spec < 0 )
		return false;

	if ( spec == known )
		state.layer->specs [ owner ].properties.push ( name );

	if ( !relation && spec == known ) {

		usd_held typed;

		typed.value.words.push ( array ? stock::writer ( ).add ( word ).add ( "[]" ).take ( ) : word );

		if ( !written_put ( state, spec, "typeName", typed ) )
			return false;

	}

	if ( written_take ( state, '=' ) ) {

		usd_held held;

		if ( relation || part == "connect" ) {

			if ( !written_listing ( state, prim, spec, relation ? "targetPaths" : "connectionPaths", change ) )
				return false;

		} else if ( part == "timeSamples" ) {

			if ( !written_times ( state, prim, type, array, held ) || !written_put ( state, spec, "timeSamples", held ) )
				return false;

		} else if ( part.empty ( ) || part == "default" ) {

			if ( !written_typed ( state, prim, type, array, held.value ) || !written_put ( state, spec, "default", held ) )
				return false;

		} else if ( !written_value ( state, prim, held.value, 0 ) ) {

			return false;

		}

	}

	return written_meta ( state, prim, spec );

}

bool models::written_variants ( written_reading& state, const stock::text& prim, int32_t depth ) {

	stock::text set;

	if ( !written_letters ( state, set ) || !written_need ( state, '=' ) || !written_need ( state, '{' ) )
		return false;

	while ( !written_take ( state, '}' ) ) {

		stock::text name;

		if ( !written_letters ( state, name ) )
			return false;

		stock::text path = stock::writer ( ).add ( prim ).add ( "{" ).add ( set ).add ( "=" ).add ( name ).add ( "}" ).take ( );
		int32_t spec = written_spec ( state, path, usd_form::VARIANT );

		if ( spec < 0 || !written_meta ( state, path, spec ) || !written_need ( state, '{' ) || !written_body ( state, path, depth + 1 ) )
			return false;

	}

	return true;

}

bool models::written_prim ( written_reading& state, const stock::text& above, const stock::text& kind, int32_t depth ) {

	char letter = written_next ( state );
	stock::text type = letter == '"' || letter == '\'' ? stock::text ( ) : written_word ( state );
	stock::text name;
	usd_held held;

	if ( !written_letters ( state, name ) )
		return false;

	if ( name.empty ( ) || name.find ( "/" ) >= 0 || name.find ( "." ) >= 0 || name.find ( "{" ) >= 0 )
		return written_fail ( state, "a prim has a name that is not allowed" );

	stock::text path = usd_child ( above, name );
	int32_t known = state.layer->specs.count ( );
	int32_t spec = written_spec ( state, path, usd_form::PRIM );

	if ( spec < 0 )
		return false;

	if ( spec != known )
		return written_fail ( state, "a prim is written twice" );

	state.layer->specs [ *state.layer->places.find ( above ) ].children.push ( name );
	held.value.type = usd_type::SPECIFIER;
	held.value.numbers.push ( kind == "def" ? 0.0 : kind == "over" ? 1.0 : 2.0 );

	if ( !written_put ( state, spec, "specifier", held ) )
		return false;

	if ( !type.empty ( ) ) {

		usd_held typed;

		typed.value.words.push ( type );

		if ( !written_put ( state, spec, "typeName", typed ) )
			return false;

	}

	return written_meta ( state, path, spec ) && written_need ( state, '{' ) && written_body ( state, path, depth + 1 );

}

bool models::written_body ( written_reading& state, const stock::text& prim, int32_t depth ) {

	int32_t owner = *state.layer->places.find ( prim );
	bool top = prim == "/";

	if ( depth > WRITTEN_DEEP_MOST )
		return written_fail ( state, "the prims nest too deep" );

	while ( top ? written_next ( state ) != 0 || state.at < state.end : !written_take ( state, '}' ) ) {

		if ( written_take ( state, ';' ) )
			continue;

		stock::text word = written_word ( state );

		if ( word.empty ( ) )
			return written_fail ( state, "there is something here that does not belong" );

		if ( word == "def" || word == "over" || word == "class" ) {

			if ( !written_prim ( state, prim, word, depth ) )
				return false;

		} else if ( word == "variantSet" ) {

			if ( !written_variants ( state, prim, depth ) )
				return false;

		} else if ( !written_property ( state, prim, owner, word ) ) {

			return false;

		}

	}

	return true;

}

bool models::written_read ( usd_layer& layer, stock::text& why ) {

	written_reading state;

	state.layer = &layer;
	state.end = layer.bytes.count ( );

	bool fine = written_is ( layer.bytes.data ( ), layer.bytes.count ( ) );

	if ( !fine ) {

		why = stock::text ( "the file is no USD file" );

		return false;

	}

	int32_t spec = written_spec ( state, stock::text ( "/" ), usd_form::LAYER );

	fine = written_meta ( state, stock::text ( "/" ), spec ) && written_body ( state, stock::text ( "/" ), 0 );
	why = state.why;

	return fine;

}