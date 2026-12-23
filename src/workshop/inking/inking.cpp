#include "workshop/inking/inking.h"
#include "workshop/picking/picking.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

void workshop::inking_register ( action_registry& registry ) {

	const stock::text tones = actions_choices ( COLORING_TONES, inking_name );
	const stock::text schemes = actions_choices ( COLORING_SCHEMES, inking_scheme );
	const action_row rows [ ] = {
		{
			.name = "code_text_size",
			.title = "Code text size",
			.description = "Sets the size of the text in the code editor, in pixels at 100 percent. Ctrl and the wheel over the code change it too.",
			.keywords = "font size zoom code editor text bigger smaller",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = inking_resize,
			.arguments = { { .name = "size", .kind = argument_kind::NUMBER, .tip = "The size of the text", .required = true, .least = COLORING_TEXT_LEAST, .most = COLORING_TEXT_MOST } }
		},
		{
			.name = "code_colors_use",
			.title = "Code colors",
			.description = "Picks one of Lathe's sets of colors for the code editor. Each has a dark and a light side. Colors changed by hand are dropped.",
			.keywords = "color theme scheme syntax highlight code editor",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = inking_use,
			.arguments = { { .name = "set", .kind = argument_kind::CHOICE, .tip = "The set of colors", .required = true, .choices = schemes.get ( ) } }
		},
		{
			.name = "code_color",
			.title = "Change a code color",
			.description = "Sets the color of one kind of word in the code editor, for the dark or the light theme. Leaving the color out goes back to Lathe's own.",
			.keywords = "color theme syntax highlight code editor keyword comment string",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = inking_color,
			.arguments = {
				{ .name = "kind", .kind = argument_kind::CHOICE, .tip = "What is colored", .required = true, .choices = tones.get ( ) },
				{ .name = "color", .tip = "The color as #RRGGBB" },
				{ .name = "theme", .kind = argument_kind::CHOICE, .tip = "The theme it is for", .fallback = "dark", .choices = "dark light" }
			}
		},
		{
			.name = "code_colors_reset",
			.title = "Reset code colors",
			.description = "Puts every color and the text size of the code editor back to Lathe's own.",
			.keywords = "color theme syntax default code editor",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = inking_reset
		}
	};

	actions_rows ( registry, rows );

}

const char* workshop::inking_scheme ( int32_t scheme ) {

	const char* names [ COLORING_SCHEMES ] = { "lathe", "harbor", "ember", "quiet" };

	return names [ stock::clamp ( scheme, 0, COLORING_SCHEMES - 1 ) ];

}

const char* workshop::inking_scheme_title ( int32_t scheme ) {

	const char* titles [ COLORING_SCHEMES ] = { "Lathe", "Harbor", "Ember", "Quiet" };

	return titles [ stock::clamp ( scheme, 0, COLORING_SCHEMES - 1 ) ];

}

int32_t workshop::inking_scheme_find ( const char* name ) {

	for ( int32_t i = 0; name && i < COLORING_SCHEMES; i++ )
		if ( stock::equal ( inking_scheme ( i ), name ) )
			return i;

	return -1;

}

bool workshop::inking_use ( action_context& at, const action_values& given, action_result& out ) {

	int32_t scheme = inking_scheme_find ( given.get ( "set" ) );

	if ( scheme < 0 ) {

		out.message = stock::text ( "there is no such set of colors" );

		return false;

	}

	float text = at.code_paint->text;

	*at.code_paint = code_look ( );
	at.code_paint->text = text;
	at.code_paint->scheme = scheme;
	out.message = stock::writer ( ).add ( "code is colored with " ).add ( inking_scheme_title ( scheme ) ).take ( );

	return true;

}

const char* workshop::inking_name ( int32_t tone ) {

	const char* names [ COLORING_TONES ] = { "plain", "keyword", "control", "type", "enum", "function", "macro", "local", "parameter", "field", "namespace", "global", "number", "string", "quote", "escape", "comment", "directive", "operator", "excluded" };

	return names [ stock::clamp ( tone, 0, COLORING_TONES - 1 ) ];

}

const char* workshop::inking_title ( int32_t tone ) {

	const char* titles [ COLORING_TONES ] = { "Plain text", "Keywords", "Control keywords", "Types", "Enums", "Functions", "Macros", "Locals", "Parameters", "Fields", "Namespaces", "Globals", "Numbers", "Strings", "Quotes", "Escapes", "Comments", "Directives", "Operators", "Excluded code" };

	return titles [ stock::clamp ( tone, 0, COLORING_TONES - 1 ) ];

}

int32_t workshop::inking_find ( const char* name ) {

	for ( int32_t i = 0; name && i < COLORING_TONES; i++ )
		if ( stock::equal ( inking_name ( i ), name ) )
			return i;

	return -1;

}

float workshop::inking_size ( float wanted ) {

	return stock::clamp ( stock::round ( wanted ), COLORING_TEXT_LEAST, COLORING_TEXT_MOST );

}

bool workshop::inking_resize ( action_context& at, const action_values& given, action_result& out ) {

	double size = static_cast < double > ( COLORING_TEXT );
	const char* typed = given.get ( "size" );

	if ( typed )
		stock::scan_real ( typed, stock::length ( typed ), size );

	at.code_paint->text = inking_size ( static_cast < float > ( size ) );
	out.message = stock::writer ( ).add ( "code text is " ).number ( static_cast < int32_t > ( at.code_paint->text ) ).add ( " pixels" ).take ( );

	return true;

}

bool workshop::inking_color ( action_context& at, const action_values& given, action_result& out ) {

	int32_t tone = inking_find ( given.get ( "kind" ) );
	const char* typed = given.get ( "color" );
	const char* theme = given.get ( "theme" );
	int32_t side = theme && stock::equal ( theme, "light" ) ? 1 : 0;
	double rgba [ 4 ] = { 0.0, 0.0, 0.0, 1.0 };
	uint32_t color = 0;

	if ( tone < 0 ) {

		out.message = stock::text ( "there is no such kind of word" );

		return false;

	}

	if ( typed && typed [ 0 ] ) {

		if ( !picking_read_hex ( stock::text ( typed ), rgba ) ) {

			out.message = stock::text ( "give a color as #RRGGBB" );

			return false;

		}

		for ( int32_t a = 0; a < 3; a++ )
			color = ( color << 8 ) | static_cast < uint32_t > ( stock::clamp ( stock::round_to_int32 ( rgba [ a ] * 255.0 ), 0, 255 ) );

		color |= 0xFF000000u;

	}

	at.code_paint->colors [ side ] [ tone ] = color;
	out.message = stock::writer ( ).add ( inking_title ( tone ) ).add ( color ? " have a new color" : " are back to Lathe's own color" ).take ( );

	return true;

}

bool workshop::inking_reset ( action_context& at, const action_values& given, action_result& out ) {

	*at.code_paint = code_look ( );
	out.message = stock::text ( "the code editor has Lathe's own colors and size" );

	return true;

}