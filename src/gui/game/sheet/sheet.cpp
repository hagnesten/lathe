#include "gui/game/sheet/sheet.h"
#include "stock/strings/writer/writer.h"
#include "stock/math/scalar/scalar.h"

bool gui::sheet_read ( const char* letters, int32_t size, sheet& out, stock::text& why ) {

	stock::lines_document document;
	sheet made;
	int32_t current = SKINS_NONE;

	if ( !stock::lines_read ( letters, size, document ) ) {

		why = stock::text ( stock::writer ( ).add ( "line " ).number ( document.line ).add ( ": " ).add ( document.problem ).get ( ) );

		return false;

	}

	if ( !stock::lines_heads ( document, "style" ) || stock::lines_version ( document ) != SHEET_VERSION ) {

		why = stock::text ( "line 1: a style sheet starts with lathe style 1" );

		return false;

	}

	for ( int32_t line = 1; line < stock::lines_count ( document ); line++ ) {

		stock::text problem;

		if ( !sheet_line ( document, line, made, current, problem ) ) {

			why = stock::text ( stock::writer ( ).add ( "line " ).number ( document.lines [ line ].number ).add ( ": " ).add ( problem ).get ( ) );

			return false;

		}

	}

	out = stock::move ( made );

	return true;

}

bool gui::sheet_line ( const stock::lines_document& document, int32_t line, sheet& out, int32_t& current, stock::text& problem ) {

	const char* first = sheet_word ( document, line, 0 );

	if ( !first ) {

		problem = stock::text ( "a line starts with the name of a setting" );

		return false;

	}

	bool known = false;
	bool good = sheet_fit_line ( document, line, out.fit, known, problem );

	if ( !known )
		good = sheet_font_line ( document, line, out, known, problem );

	if ( !known )
		good = sheet_look_line ( document, line, out.look, known, problem );

	if ( !known )
		good = sheet_steer_line ( document, line, out.steer, known, problem );

	if ( known )
		return good;

	if ( stock::equal ( first, "class" ) )
		return sheet_class_open ( document, line, out, current, problem );

	if ( current < 0 ) {

		problem = stock::text ( stock::writer ( ).add ( first ).add ( " is not a style setting, or it belongs to a class and comes before the first one" ).get ( ) );

		return false;

	}

	return sheet_class_line ( document, line, out, out.skins [ current ], problem );

}

bool gui::sheet_fit_line ( const stock::lines_document& document, int32_t line, stage_fit& out, bool& known, stock::text& problem ) {

	const char* first = sheet_word ( document, line, 0 );
	int32_t count = stock::lines_tokens ( document, line );

	known = true;

	if ( stock::equal ( first, "screen" ) ) {

		if ( count != 3 ) {

			problem = stock::text ( "screen takes a reference width and height" );

			return false;

		}

		return sheet_number ( document, line, 1, 1.0f, SHEET_SCREEN_MOST, out.reference_width, problem ) && sheet_number ( document, line, 2, 1.0f, SHEET_SCREEN_MOST, out.reference_height, problem );

	}

	if ( stock::equal ( first, "match" ) || stock::equal ( first, "safe" ) ) {

		bool match = stock::equal ( first, "match" );

		if ( count != 2 ) {

			problem = stock::text ( match ? "match takes one number from 0 to 1" : "safe takes one number from 0 to 0.5" );

			return false;

		}

		return sheet_number ( document, line, 1, 0.0f, match ? 1.0f : 0.5f, match ? out.match : out.safe, problem );

	}

	if ( stock::equal ( first, "insets" ) ) {

		if ( count != 5 ) {

			problem = stock::text ( "insets takes four numbers: left, top, right and bottom" );

			return false;

		}

		for ( int32_t i = 0; i < 4; i++ )
			if ( !sheet_number ( document, line, i + 1, 0.0f, SHEET_SCREEN_MOST, out.insets [ i ], problem ) )
				return false;

		return true;

	}

	known = false;

	return true;

}

bool gui::sheet_font_line ( const stock::lines_document& document, int32_t line, sheet& out, bool& known, stock::text& problem ) {

	known = stock::lines_word_is ( document, line, 0, "font" ) && stock::lines_tokens ( document, line ) == 3;

	if ( !known )
		return true;

	const char* name = sheet_word ( document, line, 1 );
	const stock::lines_token* path = stock::lines_token_at ( document, line, 2 );

	if ( !name || !path || path->kind != stock::lines_kind::TEXT || path->text_size <= 0 ) {

		problem = stock::text ( "font takes a name and a path in quotes" );

		return false;

	}

	if ( sheet_font_find ( out, name ) >= 0 ) {

		problem = stock::text ( stock::writer ( ).add ( "the font " ).add ( name ).add ( " is named twice" ).get ( ) );

		return false;

	}

	if ( out.fonts.count ( ) >= SHEET_FONTS_MOST ) {

		problem = stock::text ( stock::writer ( ).add ( "a style sheet holds at most " ).number ( SHEET_FONTS_MOST ).add ( " fonts" ).get ( ) );

		return false;

	}

	sheet_font made;

	made.name = stock::text ( name );
	made.path = stock::text ( stock::lines_letters ( document, path ), path->text_size );
	out.fonts.push ( stock::move ( made ) );

	return true;

}

bool gui::sheet_look_line ( const stock::lines_document& document, int32_t line, theme& out, bool& known, stock::text& problem ) {

	const char* first = sheet_word ( document, line, 0 );
	int32_t count = stock::lines_tokens ( document, line );

	known = true;

	if ( stock::equal ( first, "tone" ) ) {

		const char* name = sheet_word ( document, line, 1 );
		int32_t which = sheet_tone ( name );
		skin_color color;
		int32_t used = 0;
		float rgba [ 4 ] = { };

		if ( which < 0 ) {

			problem = stock::text ( stock::writer ( ).add ( name ? name : "that" ).add ( " is not a tone; the tones are background, panel, raised, border, text, text_dim, accent, accent_text, control, control_hover, control_press, accent_soft, warning and danger" ).get ( ) );

			return false;

		}

		if ( !sheet_color ( document, line, 2, color, used, problem ) )
			return false;

		if ( 2 + used != count ) {

			problem = stock::text ( "tone takes a name and one color" );

			return false;

		}

		skin_resolve ( out, color, rgba );
		style_set ( out, static_cast < tone > ( which ), rgba [ 0 ], rgba [ 1 ], rgba [ 2 ], rgba [ 3 ] );

		if ( static_cast < tone > ( which ) == tone::ACCENT )
			style_set ( out, tone::ACCENT_FILL, rgba [ 0 ], rgba [ 1 ], rgba [ 2 ], rgba [ 3 ] );

		return true;

	}

	if ( stock::equal ( first, "size" ) ) {

		const char* name = sheet_word ( document, line, 1 );
		int32_t which = sheet_size ( name );

		if ( which < 0 || count != 3 ) {

			problem = stock::text ( "size takes text, control, radius, space, space_small or space_large and a number" );

			return false;

		}

		return sheet_number ( document, line, 2, which < 2 ? 1.0f : 0.0f, SHEET_SIZE_MOST, *sheet_size_slot ( out, which ), problem );

	}

	known = false;

	return true;

}

bool gui::sheet_class_open ( const stock::lines_document& document, int32_t line, sheet& out, int32_t& current, stock::text& problem ) {

	const char* name = sheet_word ( document, line, 1 );

	if ( !name || stock::lines_tokens ( document, line ) != 2 ) {

		problem = stock::text ( "class takes one name" );

		return false;

	}

	if ( skin_find ( out.skins, name ) >= 0 ) {

		problem = stock::text ( stock::writer ( ).add ( "the class " ).add ( name ).add ( " is named twice" ).get ( ) );

		return false;

	}

	skin made;

	made.name = stock::text ( name );
	out.skins.push ( stock::move ( made ) );
	current = out.skins.count ( ) - 1;

	return true;

}

bool gui::sheet_class_line ( const stock::lines_document& document, int32_t line, sheet& out, skin& into, stock::text& problem ) {

	const char* first = sheet_word ( document, line, 0 );
	int32_t count = stock::lines_tokens ( document, line );
	int32_t state = sheet_state ( first );
	int32_t at = state >= 0 ? 1 : 0;
	const char* name = sheet_word ( document, line, at );
	int32_t slot = sheet_color_slot ( name );

	if ( slot >= 0 ) {

		skin_state& changed = into.states [ state >= 0 ? state : SKINS_REST ];
		skin_color color;
		int32_t used = 0;

		if ( !sheet_color ( document, line, at + 1, color, used, problem ) )
			return false;

		int32_t next = at + 1 + used;

		changed.colors [ slot ] = color;

		if ( slot == SKINS_OUTLINE && next < count ) {

			if ( !sheet_number ( document, line, next, 0.0f, SHEET_LINE_MOST, changed.line, problem ) )
				return false;

			changed.lined = true;
			next++;

		} else if ( slot == SKINS_OUTLINE && state < 0 && !changed.lined ) {

			changed.lined = true;
			changed.line = 1.0f;

		}

		if ( next != count ) {

			problem = stock::text ( stock::writer ( ).add ( name ).add ( slot == SKINS_OUTLINE ? " takes a color and a width" : " takes one color" ).get ( ) );

			return false;

		}

		return true;

	}

	if ( state >= 0 ) {

		problem = stock::text ( stock::writer ( ).add ( first ).add ( " changes fill, ink, outline or accent" ).get ( ) );

		return false;

	}

	const char* metrics [ 6 ] = { "radius", "padding", "text", "width", "height", "gap" };
	float* places [ 6 ] = { &into.radius, &into.padding, &into.text, &into.width, &into.height, &into.gap };

	for ( int32_t i = 0; i < 6; i++ ) {

		if ( !stock::equal ( first, metrics [ i ] ) )
			continue;

		if ( count != 2 ) {

			problem = stock::text ( stock::writer ( ).add ( first ).add ( " takes one number" ).get ( ) );

			return false;

		}

		return sheet_number ( document, line, 1, i == 2 ? 1.0f : 0.0f, SHEET_SIZE_MOST, *places [ i ], problem );

	}

	if ( stock::equal ( first, "font" ) && count == 2 ) {

		const char* font = sheet_word ( document, line, 1 );

		into.font = font ? sheet_font_find ( out, font ) : SKINS_NONE;

		if ( into.font < 0 ) {

			problem = stock::text ( stock::writer ( ).add ( "the font " ).add ( font ? font : "" ).add ( " is not declared above" ).get ( ) );

			return false;

		}

		return true;

	}

	problem = stock::text ( stock::writer ( ).add ( first ).add ( " is not a class setting; a class takes fill, ink, outline, accent, radius, padding, text, width, height, gap and font, and hover, pressed, focused or disabled before a color" ).get ( ) );

	return false;

}

bool gui::sheet_steer_line ( const stock::lines_document& document, int32_t line, sheet_steer& out, bool& known, stock::text& problem ) {

	const char* first = sheet_word ( document, line, 0 );
	int32_t count = stock::lines_tokens ( document, line );
	const char* names [ 6 ] = { "navigate", "confirm", "back", "blocks", "prompts", "menu" };
	stock::text* places [ 6 ] = { &out.navigate, &out.confirm, &out.back, &out.blocks, &out.prompts, &out.menu };

	known = true;

	if ( stock::equal ( first, "wrap" ) ) {

		if ( count != 2 || ( !stock::lines_word_is ( document, line, 1, "on" ) && !stock::lines_word_is ( document, line, 1, "off" ) ) ) {

			problem = stock::text ( "wrap takes on or off" );

			return false;

		}

		out.wrap = stock::lines_word_is ( document, line, 1, "on" );

		return true;

	}

	for ( int32_t i = 0; i < 6; i++ ) {

		if ( !stock::equal ( first, names [ i ] ) )
			continue;

		const char* name = sheet_word ( document, line, 1 );

		if ( !name || count != 2 ) {

			problem = stock::text ( stock::writer ( ).add ( first ).add ( i == 4 ? " takes a folder of pictures" : i == 3 ? " takes the name of an action context" : " takes the name of an action" ).get ( ) );

			return false;

		}

		*places [ i ] = stock::text ( name );

		return true;

	}

	if ( stock::equal ( first, "push" ) || stock::equal ( first, "step" ) ) {

		bool push = stock::equal ( first, "push" );

		if ( count != 2 ) {

			problem = stock::text ( stock::writer ( ).add ( first ).add ( " takes one number" ).get ( ) );

			return false;

		}

		return sheet_number ( document, line, 1, push ? 0.05f : 0.001f, 1.0f, push ? out.push : out.step, problem );

	}

	if ( stock::equal ( first, "repeat" ) ) {

		if ( count != 3 ) {

			problem = stock::text ( "repeat takes the seconds before a held direction repeats and the seconds between repeats" );

			return false;

		}

		return sheet_number ( document, line, 1, 0.0f, 5.0f, out.delay, problem ) && sheet_number ( document, line, 2, 0.01f, 5.0f, out.every, problem );

	}

	known = false;

	return true;

}

bool gui::sheet_color ( const stock::lines_document& document, int32_t line, int32_t from, skin_color& out, int32_t& used, stock::text& problem ) {

	const stock::lines_token* token = stock::lines_token_at ( document, line, from );

	out = skin_color ( );
	used = 0;

	if ( token && token->kind == stock::lines_kind::WORD ) {

		const char* name = stock::lines_letters ( document, token );
		int32_t which = sheet_tone ( name );

		if ( which < 0 ) {

			problem = stock::text ( stock::writer ( ).add ( name ).add ( " is not a tone or a color" ).get ( ) );

			return false;

		}

		out.set = true;
		out.tone = which;
		used = 1;

		return true;

	}

	int32_t numbers = 0;

	while ( numbers < 4 ) {

		const stock::lines_token* part = stock::lines_token_at ( document, line, from + numbers );

		if ( !part || part->kind != stock::lines_kind::NUMBER )
			break;

		if ( part->number < 0.0 || part->number > 1.0 ) {

			problem = stock::text ( "the numbers of a color go from 0 to 1" );

			return false;

		}

		out.rgba [ numbers ] = static_cast < float > ( part->number );
		numbers++;

	}

	if ( numbers < 3 ) {

		problem = stock::text ( "a color is a tone's name, or three or four numbers from 0 to 1" );

		return false;

	}

	if ( numbers == 3 )
		out.rgba [ 3 ] = 1.0f;

	out.set = true;
	used = numbers;

	return true;

}

bool gui::sheet_number ( const stock::lines_document& document, int32_t line, int32_t index, float least, float most, float& out, stock::text& problem ) {

	const stock::lines_token* token = stock::lines_token_at ( document, line, index );
	const char* first = sheet_word ( document, line, 0 );

	if ( !token || token->kind != stock::lines_kind::NUMBER ) {

		problem = stock::text ( stock::writer ( ).add ( first ? first : "a setting" ).add ( " takes a number there" ).get ( ) );

		return false;

	}

	if ( token->number < static_cast < double > ( least ) || token->number > static_cast < double > ( most ) ) {

		problem = stock::text ( stock::writer ( ).add ( "a number of " ).add ( first ? first : "a setting" ).add ( " goes from " ).real ( least ).add ( " to " ).real ( most ).get ( ) );

		return false;

	}

	out = static_cast < float > ( token->number );

	return true;

}

const char* gui::sheet_word ( const stock::lines_document& document, int32_t line, int32_t index ) {

	const stock::lines_token* token = stock::lines_token_at ( document, line, index );

	return token && token->kind == stock::lines_kind::WORD ? stock::lines_letters ( document, token ) : nullptr;

}

int32_t gui::sheet_tone ( const char* name ) {

	const char* names [ SHEET_TONES ] = { "background", "panel", "raised", "border", "text", "text_dim", "accent", "accent_text", "control", "control_hover", "control_press", "accent_soft", "warning", "danger" };

	for ( int32_t i = 0; name && i < SHEET_TONES; i++ )
		if ( stock::equal ( name, names [ i ] ) )
			return i;

	return SKINS_NONE;

}

int32_t gui::sheet_size ( const char* name ) {

	const char* names [ SHEET_SIZES ] = { "text", "control", "radius", "space", "space_small", "space_large" };

	for ( int32_t i = 0; name && i < SHEET_SIZES; i++ )
		if ( stock::equal ( name, names [ i ] ) )
			return i;

	return SKINS_NONE;

}

float* gui::sheet_size_slot ( theme& look, int32_t which ) {

	float* places [ SHEET_SIZES ] = { &look.text, &look.control_height, &look.radius, &look.space, &look.space_small, &look.space_large };

	return places [ stock::clamp ( which, 0, SHEET_SIZES - 1 ) ];

}

int32_t gui::sheet_state ( const char* name ) {

	const char* names [ SKINS_STATES ] = { "rest", "hover", "pressed", "focused", "disabled" };

	for ( int32_t i = 1; name && i < SKINS_STATES; i++ )
		if ( stock::equal ( name, names [ i ] ) )
			return i;

	return SKINS_NONE;

}

int32_t gui::sheet_color_slot ( const char* name ) {

	const char* names [ SKINS_COLORS ] = { "fill", "ink", "outline", "accent" };

	for ( int32_t i = 0; name && i < SKINS_COLORS; i++ )
		if ( stock::equal ( name, names [ i ] ) )
			return i;

	return SKINS_NONE;

}

int32_t gui::sheet_font_find ( const sheet& from, const char* name ) {

	for ( int32_t i = 0; name && i < from.fonts.count ( ); i++ )
		if ( from.fonts [ i ].name == name )
			return i;

	return SKINS_NONE;

}