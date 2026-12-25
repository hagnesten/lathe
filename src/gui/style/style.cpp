#include "gui/style/style.h"

gui::theme gui::style_dark ( ) {

	theme made;

	style_set ( made, tone::BACKGROUND, 0.086f, 0.09f, 0.102f, 1.0f );
	style_set ( made, tone::PANEL, 0.118f, 0.122f, 0.137f, 1.0f );
	style_set ( made, tone::RAISED, 0.161f, 0.169f, 0.188f, 1.0f );
	style_set ( made, tone::BORDER, 0.2f, 0.208f, 0.231f, 1.0f );
	style_set ( made, tone::TEXT, 0.886f, 0.894f, 0.918f, 1.0f );
	style_set ( made, tone::TEXT_DIM, 0.553f, 0.573f, 0.616f, 1.0f );
	style_set ( made, tone::ACCENT, 0.76f, 0.77f, 0.79f, 1.0f );
	style_set ( made, tone::ACCENT_FILL, 0.42f, 0.435f, 0.47f, 1.0f );
	style_set ( made, tone::ACCENT_TEXT, 1.0f, 1.0f, 1.0f, 1.0f );
	style_set ( made, tone::CONTROL, 0.169f, 0.176f, 0.2f, 1.0f );
	style_set ( made, tone::CONTROL_HOVER, 0.212f, 0.22f, 0.251f, 1.0f );
	style_set ( made, tone::CONTROL_PRESS, 0.247f, 0.259f, 0.294f, 1.0f );
	style_set ( made, tone::ACCENT_SOFT, 0.76f, 0.77f, 0.79f, 0.17f );
	style_set ( made, tone::MARK, 0.353f, 0.584f, 0.969f, 1.0f );
	style_set ( made, tone::WARNING, 0.949f, 0.663f, 0.251f, 1.0f );
	style_set ( made, tone::DANGER, 0.769f, 0.169f, 0.11f, 1.0f );

	return made;

}

gui::theme gui::style_light ( ) {

	theme made;

	style_set ( made, tone::BACKGROUND, 0.937f, 0.941f, 0.953f, 1.0f );
	style_set ( made, tone::PANEL, 1.0f, 1.0f, 1.0f, 1.0f );
	style_set ( made, tone::RAISED, 0.965f, 0.969f, 0.976f, 1.0f );
	style_set ( made, tone::BORDER, 0.875f, 0.882f, 0.898f, 1.0f );
	style_set ( made, tone::TEXT, 0.106f, 0.114f, 0.133f, 1.0f );
	style_set ( made, tone::TEXT_DIM, 0.42f, 0.439f, 0.482f, 1.0f );
	style_set ( made, tone::ACCENT, 0.25f, 0.26f, 0.29f, 1.0f );
	style_set ( made, tone::ACCENT_FILL, 0.36f, 0.375f, 0.41f, 1.0f );
	style_set ( made, tone::ACCENT_TEXT, 1.0f, 1.0f, 1.0f, 1.0f );
	style_set ( made, tone::CONTROL, 0.953f, 0.957f, 0.969f, 1.0f );
	style_set ( made, tone::CONTROL_HOVER, 0.906f, 0.914f, 0.933f, 1.0f );
	style_set ( made, tone::CONTROL_PRESS, 0.859f, 0.871f, 0.894f, 1.0f );
	style_set ( made, tone::ACCENT_SOFT, 0.25f, 0.26f, 0.29f, 0.13f );
	style_set ( made, tone::MARK, 0.145f, 0.388f, 0.843f, 1.0f );
	style_set ( made, tone::WARNING, 0.82f, 0.494f, 0.039f, 1.0f );
	style_set ( made, tone::DANGER, 0.769f, 0.169f, 0.11f, 1.0f );

	return made;

}

gui::theme gui::style_game ( ) {

	theme made = style_dark ( );

	style_set ( made, tone::PANEL, 0.118f, 0.122f, 0.137f, 0.92f );
	style_set ( made, tone::ACCENT, 0.231f, 0.502f, 0.957f, 1.0f );
	style_set ( made, tone::ACCENT_FILL, 0.231f, 0.502f, 0.957f, 1.0f );
	style_set ( made, tone::ACCENT_SOFT, 0.231f, 0.502f, 0.957f, 0.26f );
	made.text = 16.0f;
	made.control_height = 32.0f;

	return made;

}

gui::theme gui::style_painted ( const theme_paint& paint, bool dark ) {

	theme made = dark ? style_dark ( ) : style_light ( );
	const int32_t accent = static_cast < int32_t > ( tone::ACCENT );
	const int32_t soft = static_cast < int32_t > ( tone::ACCENT_SOFT );
	const int32_t filled = static_cast < int32_t > ( tone::ACCENT_FILL );

	for ( int32_t at = 0; at < STYLE_COLORS; at++ ) {

		uint32_t color = paint.colors [ dark ? 0 : 1 ] [ at == filled ? accent : at ];

		if ( !color || at == soft )
			continue;

		for ( int32_t a = 0; a < 3; a++ )
			made.colors [ at ] [ a ] = static_cast < float > ( ( color >> ( 16 - a * 8 ) ) & 0xFFu ) / 255.0f;

	}

	for ( int32_t a = 0; a < 3; a++ )
		made.colors [ soft ] [ a ] = made.colors [ accent ] [ a ];

	return made;

}

const float* gui::style_color ( const theme& look, tone which ) {

	int32_t at = static_cast < int32_t > ( which );

	return at >= 0 && at < STYLE_COLORS ? look.colors [ at ] : look.colors [ 0 ];

}

void gui::style_set ( theme& look, tone which, float r, float g, float b, float a ) {

	int32_t at = static_cast < int32_t > ( which );

	if ( at < 0 || at >= STYLE_COLORS )
		return;

	look.colors [ at ] [ 0 ] = r;
	look.colors [ at ] [ 1 ] = g;
	look.colors [ at ] [ 2 ] = b;
	look.colors [ at ] [ 3 ] = a;

}