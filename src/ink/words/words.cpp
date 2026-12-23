#include "ink/words/words.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/text/text.h"

constinit const ink::word_color ink::words_colors [ WORDS_COLORS ] = {
	{ "aliceblue", 0xF0F8FFu },
	{ "antiquewhite", 0xFAEBD7u },
	{ "aqua", 0x00FFFFu },
	{ "aquamarine", 0x7FFFD4u },
	{ "azure", 0xF0FFFFu },
	{ "beige", 0xF5F5DCu },
	{ "bisque", 0xFFE4C4u },
	{ "black", 0x000000u },
	{ "blanchedalmond", 0xFFEBCDu },
	{ "blue", 0x0000FFu },
	{ "blueviolet", 0x8A2BE2u },
	{ "brown", 0xA52A2Au },
	{ "burlywood", 0xDEB887u },
	{ "cadetblue", 0x5F9EA0u },
	{ "chartreuse", 0x7FFF00u },
	{ "chocolate", 0xD2691Eu },
	{ "coral", 0xFF7F50u },
	{ "cornflowerblue", 0x6495EDu },
	{ "cornsilk", 0xFFF8DCu },
	{ "crimson", 0xDC143Cu },
	{ "cyan", 0x00FFFFu },
	{ "darkblue", 0x00008Bu },
	{ "darkcyan", 0x008B8Bu },
	{ "darkgoldenrod", 0xB8860Bu },
	{ "darkgray", 0xA9A9A9u },
	{ "darkgreen", 0x006400u },
	{ "darkgrey", 0xA9A9A9u },
	{ "darkkhaki", 0xBDB76Bu },
	{ "darkmagenta", 0x8B008Bu },
	{ "darkolivegreen", 0x556B2Fu },
	{ "darkorange", 0xFF8C00u },
	{ "darkorchid", 0x9932CCu },
	{ "darkred", 0x8B0000u },
	{ "darksalmon", 0xE9967Au },
	{ "darkseagreen", 0x8FBC8Fu },
	{ "darkslateblue", 0x483D8Bu },
	{ "darkslategray", 0x2F4F4Fu },
	{ "darkslategrey", 0x2F4F4Fu },
	{ "darkturquoise", 0x00CED1u },
	{ "darkviolet", 0x9400D3u },
	{ "deeppink", 0xFF1493u },
	{ "deepskyblue", 0x00BFFFu },
	{ "dimgray", 0x696969u },
	{ "dimgrey", 0x696969u },
	{ "dodgerblue", 0x1E90FFu },
	{ "firebrick", 0xB22222u },
	{ "floralwhite", 0xFFFAF0u },
	{ "forestgreen", 0x228B22u },
	{ "fuchsia", 0xFF00FFu },
	{ "gainsboro", 0xDCDCDCu },
	{ "ghostwhite", 0xF8F8FFu },
	{ "gold", 0xFFD700u },
	{ "goldenrod", 0xDAA520u },
	{ "gray", 0x808080u },
	{ "green", 0x008000u },
	{ "greenyellow", 0xADFF2Fu },
	{ "grey", 0x808080u },
	{ "honeydew", 0xF0FFF0u },
	{ "hotpink", 0xFF69B4u },
	{ "indianred", 0xCD5C5Cu },
	{ "indigo", 0x4B0082u },
	{ "ivory", 0xFFFFF0u },
	{ "khaki", 0xF0E68Cu },
	{ "lavender", 0xE6E6FAu },
	{ "lavenderblush", 0xFFF0F5u },
	{ "lawngreen", 0x7CFC00u },
	{ "lemonchiffon", 0xFFFACDu },
	{ "lightblue", 0xADD8E6u },
	{ "lightcoral", 0xF08080u },
	{ "lightcyan", 0xE0FFFFu },
	{ "lightgoldenrodyellow", 0xFAFAD2u },
	{ "lightgray", 0xD3D3D3u },
	{ "lightgreen", 0x90EE90u },
	{ "lightgrey", 0xD3D3D3u },
	{ "lightpink", 0xFFB6C1u },
	{ "lightsalmon", 0xFFA07Au },
	{ "lightseagreen", 0x20B2AAu },
	{ "lightskyblue", 0x87CEFAu },
	{ "lightslategray", 0x778899u },
	{ "lightslategrey", 0x778899u },
	{ "lightsteelblue", 0xB0C4DEu },
	{ "lightyellow", 0xFFFFE0u },
	{ "lime", 0x00FF00u },
	{ "limegreen", 0x32CD32u },
	{ "linen", 0xFAF0E6u },
	{ "magenta", 0xFF00FFu },
	{ "maroon", 0x800000u },
	{ "mediumaquamarine", 0x66CDAAu },
	{ "mediumblue", 0x0000CDu },
	{ "mediumorchid", 0xBA55D3u },
	{ "mediumpurple", 0x9370DBu },
	{ "mediumseagreen", 0x3CB371u },
	{ "mediumslateblue", 0x7B68EEu },
	{ "mediumspringgreen", 0x00FA9Au },
	{ "mediumturquoise", 0x48D1CCu },
	{ "mediumvioletred", 0xC71585u },
	{ "midnightblue", 0x191970u },
	{ "mintcream", 0xF5FFFAu },
	{ "mistyrose", 0xFFE4E1u },
	{ "moccasin", 0xFFE4B5u },
	{ "navajowhite", 0xFFDEADu },
	{ "navy", 0x000080u },
	{ "oldlace", 0xFDF5E6u },
	{ "olive", 0x808000u },
	{ "olivedrab", 0x6B8E23u },
	{ "orange", 0xFFA500u },
	{ "orangered", 0xFF4500u },
	{ "orchid", 0xDA70D6u },
	{ "palegoldenrod", 0xEEE8AAu },
	{ "palegreen", 0x98FB98u },
	{ "paleturquoise", 0xAFEEEEu },
	{ "palevioletred", 0xDB7093u },
	{ "papayawhip", 0xFFEFD5u },
	{ "peachpuff", 0xFFDAB9u },
	{ "peru", 0xCD853Fu },
	{ "pink", 0xFFC0CBu },
	{ "plum", 0xDDA0DDu },
	{ "powderblue", 0xB0E0E6u },
	{ "purple", 0x800080u },
	{ "rebeccapurple", 0x663399u },
	{ "red", 0xFF0000u },
	{ "rosybrown", 0xBC8F8Fu },
	{ "royalblue", 0x4169E1u },
	{ "saddlebrown", 0x8B4513u },
	{ "salmon", 0xFA8072u },
	{ "sandybrown", 0xF4A460u },
	{ "seagreen", 0x2E8B57u },
	{ "seashell", 0xFFF5EEu },
	{ "sienna", 0xA0522Du },
	{ "silver", 0xC0C0C0u },
	{ "skyblue", 0x87CEEBu },
	{ "slateblue", 0x6A5ACDu },
	{ "slategray", 0x708090u },
	{ "slategrey", 0x708090u },
	{ "snow", 0xFFFAFAu },
	{ "springgreen", 0x00FF7Fu },
	{ "steelblue", 0x4682B4u },
	{ "tan", 0xD2B48Cu },
	{ "teal", 0x008080u },
	{ "thistle", 0xD8BFD8u },
	{ "tomato", 0xFF6347u },
	{ "turquoise", 0x40E0D0u },
	{ "violet", 0xEE82EEu },
	{ "wheat", 0xF5DEB3u },
	{ "white", 0xFFFFFFu },
	{ "whitesmoke", 0xF5F5F5u },
	{ "yellow", 0xFFFF00u },
	{ "yellowgreen", 0x9ACD32u }
};

ink::word_reader ink::words_begin ( const char* letters ) {

	word_reader made;

	made.at = letters ? letters : "";
	made.end = made.at + stock::length ( made.at );

	return made;

}

void ink::words_skip ( word_reader& reader ) {

	while ( reader.at < reader.end && ( *reader.at == ' ' || *reader.at == ',' || ( *reader.at >= '\t' && *reader.at <= '\r' ) ) )
		reader.at++;

}

bool ink::words_take ( word_reader& reader, char letter ) {

	words_skip ( reader );

	if ( reader.at >= reader.end || *reader.at != letter )
		return false;

	reader.at++;

	return true;

}

bool ink::words_starts ( word_reader& reader, const char* word ) {

	int32_t size = stock::length ( word );

	words_skip ( reader );

	if ( reader.end - reader.at < size )
		return false;

	for ( int32_t i = 0; i < size; i++ )
		if ( stock::lower ( reader.at [ i ] ) != word [ i ] )
			return false;

	reader.at += size;

	return true;

}

bool ink::words_real ( word_reader& reader, float& out ) {

	words_skip ( reader );

	const char* first = reader.at;

	if ( first < reader.end && ( *first == '-' || *first == '+' ) )
		first++;

	if ( first >= reader.end || ( *first != '.' && !stock::scan_digit ( *first ) ) )
		return false;

	double value = 0.0;
	stock::scanned got = stock::scan_real ( reader.at, static_cast < int32_t > ( reader.end - reader.at ), value );

	if ( got.used <= 0 )
		return false;

	reader.at += got.used;
	out = static_cast < float > ( stock::clamp ( value, -1.0e9, 1.0e9 ) );

	return true;

}

bool ink::words_flag ( word_reader& reader, bool& out ) {

	words_skip ( reader );

	if ( reader.at >= reader.end || ( *reader.at != '0' && *reader.at != '1' ) )
		return false;

	out = *reader.at++ == '1';

	return true;

}

bool ink::words_length ( word_reader& reader, float whole, float& out ) {

	const char* units [ 8 ] = { "px", "pt", "pc", "mm", "cm", "in", "em", "ex" };
	const float sizes [ 8 ] = { 1.0f, 96.0f / 72.0f, 16.0f, 96.0f / 25.4f, 96.0f / 2.54f, 96.0f, 16.0f, 8.0f };

	if ( !words_real ( reader, out ) )
		return false;

	if ( reader.at < reader.end && *reader.at == '%' ) {

		reader.at++;
		out *= whole * 0.01f;

		return true;

	}

	for ( int32_t i = 0; i < 8; i++ ) {

		if ( reader.end - reader.at >= 2 && stock::lower ( reader.at [ 0 ] ) == units [ i ] [ 0 ] && stock::lower ( reader.at [ 1 ] ) == units [ i ] [ 1 ] ) {

			reader.at += 2;
			out *= sizes [ i ];

			return true;

		}

	}

	return true;

}

float ink::words_share ( const char* letters, float fallback ) {

	word_reader reader = words_begin ( letters );
	float value = fallback;

	if ( !letters || !words_length ( reader, 1.0f, value ) )
		return fallback;

	return stock::clamp ( value, 0.0f, 1.0f );

}

bool ink::words_hex ( word_reader& reader, float* out ) {

	int32_t digits [ 8 ] = { };
	int32_t count = 0;

	while ( reader.at < reader.end && stock::scan_hex_digit ( *reader.at ) >= 0 && count < 8 )
		digits [ count++ ] = stock::scan_hex_digit ( *reader.at++ );

	if ( count != 3 && count != 4 && count != 6 && count != 8 )
		return false;

	int32_t each = count < 6 ? 1 : 2;

	for ( int32_t i = 0; i < count / each; i++ )
		out [ i ] = static_cast < float > ( each == 1 ? digits [ i ] * 17 : digits [ i * 2 ] * 16 + digits [ i * 2 + 1 ] ) / 255.0f;

	return true;

}

bool ink::words_parts ( word_reader& reader, float* out, bool turned ) {

	for ( int32_t i = 0; i < 3; i++ ) {

		float whole = turned && i == 0 ? 360.0f : turned ? 1.0f : 255.0f;

		if ( !words_length ( reader, whole, out [ i ] ) )
			return false;

		if ( turned && i == 0 )
			words_starts ( reader, "deg" );
		else
			out [ i ] = stock::clamp ( turned ? out [ i ] : out [ i ] / 255.0f, 0.0f, 1.0f );

	}

	words_take ( reader, '/' );

	if ( words_length ( reader, 1.0f, out [ 3 ] ) )
		out [ 3 ] = stock::clamp ( out [ 3 ], 0.0f, 1.0f );

	return words_take ( reader, ')' );

}

float ink::words_hue ( float low, float high, float turn ) {

	turn -= stock::floor ( turn );

	if ( turn * 6.0f < 1.0f )
		return low + ( high - low ) * turn * 6.0f;

	if ( turn * 2.0f < 1.0f )
		return high;

	return turn * 3.0f < 2.0f ? low + ( high - low ) * ( 2.0f / 3.0f - turn ) * 6.0f : low;

}

bool ink::words_color ( word_reader& reader, float* out ) {

	float parts [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };

	words_skip ( reader );

	if ( words_take ( reader, '#' ) ) {

		if ( !words_hex ( reader, parts ) )
			return false;

	} else if ( words_starts ( reader, "rgba(" ) || words_starts ( reader, "rgb(" ) ) {

		if ( !words_parts ( reader, parts, false ) )
			return false;

	} else if ( words_starts ( reader, "hsla(" ) || words_starts ( reader, "hsl(" ) ) {

		if ( !words_parts ( reader, parts, true ) )
			return false;

		float turn = parts [ 0 ] / 360.0f;
		float high = parts [ 2 ] < 0.5f ? parts [ 2 ] * ( 1.0f + parts [ 1 ] ) : parts [ 2 ] + parts [ 1 ] - parts [ 2 ] * parts [ 1 ];
		float low = parts [ 2 ] * 2.0f - high;

		parts [ 0 ] = words_hue ( low, high, turn + 1.0f / 3.0f );
		parts [ 1 ] = words_hue ( low, high, turn );
		parts [ 2 ] = words_hue ( low, high, turn - 1.0f / 3.0f );

	} else {

		const char* first = reader.at;

		while ( reader.at < reader.end && stock::lower ( *reader.at ) >= 'a' && stock::lower ( *reader.at ) <= 'z' )
			reader.at++;

		stock::text name ( first, static_cast < int32_t > ( reader.at - first ) );
		bool found = stock::equal_folded ( name.get ( ), "transparent" );

		if ( found )
			parts [ 3 ] = 0.0f;

		for ( const word_color& one : words_colors ) {

			if ( !stock::equal_folded ( name.get ( ), one.name ) )
				continue;

			for ( int32_t i = 0; i < 3; i++ )
				parts [ i ] = static_cast < float > ( one.value >> ( 16 - i * 8 ) & 255u ) / 255.0f;

			found = true;

			break;

		}

		if ( !found )
			return false;

	}

	for ( int32_t i = 0; i < 4; i++ )
		out [ i ] = parts [ i ];

	return true;

}

bool ink::words_transform ( const char* letters, fonts::placement& out ) {

	const char* names [ 6 ] = { "matrix", "translate", "scale", "rotate", "skewx", "skewy" };
	word_reader reader = words_begin ( letters );

	out = fonts::placement ( );
	words_skip ( reader );

	while ( reader.at < reader.end ) {

		int32_t which = -1;
		int32_t count = 0;
		float given [ 6 ] = { };
		fonts::placement made;

		for ( int32_t i = 0; i < 6 && which < 0; i++ )
			which = words_starts ( reader, names [ i ] ) ? i : -1;

		if ( which < 0 || !words_take ( reader, '(' ) )
			return false;

		while ( count < 6 && words_real ( reader, given [ count ] ) ) {

			words_starts ( reader, "px" );
			words_starts ( reader, "deg" );
			count++;

		}

		if ( count == 0 || !words_take ( reader, ')' ) )
			return false;

		if ( which == 0 ) {

			if ( count != 6 )
				return false;

			made = { given [ 0 ], given [ 2 ], given [ 1 ], given [ 3 ], given [ 4 ], given [ 5 ] };

		} else if ( which == 1 ) {

			made.dx = given [ 0 ];
			made.dy = given [ 1 ];

		} else if ( which == 2 ) {

			made.xx = given [ 0 ];
			made.yy = count > 1 ? given [ 1 ] : given [ 0 ];

		} else if ( which == 3 ) {

			float sine = 0.0f;
			float cosine = 1.0f;

			stock::sin_cos ( given [ 0 ] * stock::pi_float / 180.0f, sine, cosine );
			made = { cosine, -sine, sine, cosine, 0.0f, 0.0f };
			made.dx = given [ 1 ] - cosine * given [ 1 ] + sine * given [ 2 ];
			made.dy = given [ 2 ] - sine * given [ 1 ] - cosine * given [ 2 ];

		} else {

			float lean = stock::tan ( given [ 0 ] * stock::pi_float / 180.0f );

			made.xy = which == 4 ? lean : 0.0f;
			made.yx = which == 5 ? lean : 0.0f;

		}

		out = placement_joined ( out, made );
		words_skip ( reader );

	}

	return true;

}

bool ink::words_path ( const char* letters, path& out ) {

	word_reader reader = words_begin ( letters );
	fonts::point at;
	fonts::point start;
	fonts::point bend;
	char command = 0;
	char before = 0;
	bool open = false;

	while ( out.shape.points.count ( ) < WORDS_POINTS_MOST ) {

		words_skip ( reader );

		if ( reader.at >= reader.end )
			return true;

		char letter = *reader.at;
		bool named = ( letter >= 'a' && letter <= 'z' ) || ( letter >= 'A' && letter <= 'Z' );

		if ( named ) {

			command = letter;
			reader.at++;

		} else if ( command == 'M' || command == 'm' ) {

			command = command == 'M' ? 'L' : 'l';

		} else if ( command == 0 || command == 'Z' || command == 'z' ) {

			return false;

		}

		char kind = stock::upper ( command );
		bool near = command != kind;
		float ox = near ? at.x : 0.0f;
		float oy = near ? at.y : 0.0f;
		float v [ 6 ] = { };
		int32_t wanted = kind == 'M' || kind == 'L' || kind == 'T' ? 2 : kind == 'H' || kind == 'V' ? 1 : kind == 'C' ? 6 : kind == 'S' || kind == 'Q' ? 4 : 0;

		if ( before == 0 && kind != 'M' )
			return false;

		for ( int32_t i = 0; i < wanted; i++ )
			if ( !words_real ( reader, v [ i ] ) )
				return false;

		if ( kind != 'M' && kind != 'Z' && !open ) {

			path_move ( out, at.x, at.y );
			open = true;

		}

		fonts::point next = at;

		switch ( kind ) {

			case 'M':

				next = { ox + v [ 0 ], oy + v [ 1 ] };
				start = next;
				path_move ( out, next.x, next.y );
				open = true;

				break;

			case 'L':

				next = { ox + v [ 0 ], oy + v [ 1 ] };
				out.shape.line ( next.x, next.y );

				break;

			case 'H':

				next.x = ox + v [ 0 ];
				out.shape.line ( next.x, next.y );

				break;

			case 'V':

				next.y = oy + v [ 0 ];
				out.shape.line ( next.x, next.y );

				break;

			case 'C':

				bend = { ox + v [ 2 ], oy + v [ 3 ] };
				next = { ox + v [ 4 ], oy + v [ 5 ] };
				out.shape.cubic ( ox + v [ 0 ], oy + v [ 1 ], bend.x, bend.y, next.x, next.y );

				break;

			case 'S': {

				bool goes_on = before == 'C' || before == 'S';
				fonts::point first = { goes_on ? at.x * 2.0f - bend.x : at.x, goes_on ? at.y * 2.0f - bend.y : at.y };

				bend = { ox + v [ 0 ], oy + v [ 1 ] };
				next = { ox + v [ 2 ], oy + v [ 3 ] };
				out.shape.cubic ( first.x, first.y, bend.x, bend.y, next.x, next.y );

				break;

			}

			case 'Q':

				bend = { ox + v [ 0 ], oy + v [ 1 ] };
				next = { ox + v [ 2 ], oy + v [ 3 ] };
				out.shape.quad ( bend.x, bend.y, next.x, next.y );

				break;

			case 'T': {

				bool goes_on = before == 'Q' || before == 'T';

				bend = { goes_on ? at.x * 2.0f - bend.x : at.x, goes_on ? at.y * 2.0f - bend.y : at.y };
				next = { ox + v [ 0 ], oy + v [ 1 ] };
				out.shape.quad ( bend.x, bend.y, next.x, next.y );

				break;

			}

			case 'A': {

				bool large = false;
				bool sweep = false;

				if ( !words_real ( reader, v [ 0 ] ) || !words_real ( reader, v [ 1 ] ) || !words_real ( reader, v [ 2 ] ) || !words_flag ( reader, large ) || !words_flag ( reader, sweep ) || !words_real ( reader, v [ 3 ] ) || !words_real ( reader, v [ 4 ] ) )
					return false;

				next = { ox + v [ 3 ], oy + v [ 4 ] };
				path_arc ( out, at, v [ 0 ], v [ 1 ], v [ 2 ], large, sweep, next );

				break;

			}

			case 'Z':

				path_close ( out );
				next = start;
				open = false;

				break;

			default:

				return false;

		}

		at = next;
		before = kind;

	}

	return true;

}

void ink::words_corners ( const char* letters, bool closed, path& out ) {

	word_reader reader = words_begin ( letters );
	float x = 0.0f;
	float y = 0.0f;
	bool first = true;

	while ( out.shape.points.count ( ) < WORDS_POINTS_MOST && words_real ( reader, x ) && words_real ( reader, y ) ) {

		if ( first )
			path_move ( out, x, y );
		else
			out.shape.line ( x, y );

		first = false;

	}

	if ( closed )
		path_close ( out );

}