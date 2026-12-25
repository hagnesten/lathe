#include "workshop/livery/livery.h"
#include "workshop/picking/picking.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void workshop::livery_register ( action_registry& registry ) {

	const stock::text tones = actions_choices ( LIVERY_TONES, livery_name );
	const action_row rows [ ] = {
		{
			.name = "editor_color",
			.title = "Change an editor color",
			.description = "Sets one color of the editor's window, for the dark or the light theme. Leaving the color out goes back to Lathe's own.",
			.keywords = "color theme appearance accent background panel text border",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = livery_color,
			.arguments = {
				{ .name = "part", .kind = argument_kind::CHOICE, .tip = "What is colored", .required = true, .choices = tones.get ( ) },
				{ .name = "color", .tip = "The color as #RRGGBB" },
				{ .name = "theme", .kind = argument_kind::CHOICE, .tip = "The theme it is for", .fallback = "dark", .choices = "dark light" }
			}
		},
		{
			.name = "editor_colors_reset",
			.title = "Reset editor colors",
			.description = "Puts every color of the editor's window back to Lathe's own, in both themes.",
			.keywords = "color theme appearance default",
			.needs = ACTION_NEEDS_WINDOW,
			.journaled = false,
			.run = livery_reset
		}
	};

	actions_rows ( registry, rows );

}

gui::tone workshop::livery_tone ( int32_t at ) {

	const gui::tone tones [ LIVERY_TONES ] = { gui::tone::ACCENT, gui::tone::ACCENT_TEXT, gui::tone::BACKGROUND, gui::tone::PANEL, gui::tone::RAISED, gui::tone::BORDER, gui::tone::TEXT, gui::tone::TEXT_DIM, gui::tone::CONTROL, gui::tone::CONTROL_HOVER, gui::tone::CONTROL_PRESS, gui::tone::WARNING, gui::tone::DANGER, gui::tone::MARK };

	return tones [ stock::clamp ( at, 0, LIVERY_TONES - 1 ) ];

}

const char* workshop::livery_name ( int32_t at ) {

	const char* names [ LIVERY_TONES ] = { "accent", "accent_text", "background", "panel", "raised", "border", "text", "dim_text", "control", "control_hover", "control_press", "warning", "danger", "mark" };

	return names [ stock::clamp ( at, 0, LIVERY_TONES - 1 ) ];

}

const char* workshop::livery_title ( int32_t at ) {

	const char* titles [ LIVERY_TONES ] = { "Accent", "Text on accent", "Background", "Panels", "Raised parts", "Borders", "Text", "Dim text", "Controls", "Hovered controls", "Pressed controls", "Warnings", "Errors", "Marks in views" };

	return titles [ stock::clamp ( at, 0, LIVERY_TONES - 1 ) ];

}

int32_t workshop::livery_find ( const char* name ) {

	for ( int32_t i = 0; name && i < LIVERY_TONES; i++ )
		if ( stock::equal ( livery_name ( i ), name ) )
			return i;

	return -1;

}

bool workshop::livery_color ( action_context& at, const action_values& given, action_result& out ) {

	int32_t part = livery_find ( given.get ( "part" ) );
	const char* typed = given.get ( "color" );
	const char* theme = given.get ( "theme" );
	int32_t side = theme && stock::equal ( theme, "light" ) ? 1 : 0;
	double rgba [ 4 ] = { 0.0, 0.0, 0.0, 1.0 };
	uint32_t color = 0;

	if ( part < 0 ) {

		out.message = stock::text ( "the editor has no such color" );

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

	at.editor_paint->colors [ side ] [ static_cast < int32_t > ( livery_tone ( part ) ) ] = color;
	out.message = stock::writer ( ).add ( livery_title ( part ) ).add ( color ? ": new color set" : ": back to Lathe's own color" ).take ( );

	return true;

}

bool workshop::livery_reset ( action_context& at, const action_values& given, action_result& out ) {

	*at.editor_paint = gui::theme_paint ( );
	out.message = stock::text ( "the editor has Lathe's own colors" );

	return true;

}