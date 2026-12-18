#include "gui/style/style.h"

gui::theme gui::style_dark ( ) {

	theme made;

	style_set ( made, tone::BACKGROUND, 0.086f, 0.09f, 0.102f, 1.0f );
	style_set ( made, tone::PANEL, 0.114f, 0.118f, 0.133f, 1.0f );
	style_set ( made, tone::RAISED, 0.149f, 0.153f, 0.173f, 1.0f );
	style_set ( made, tone::BORDER, 0.204f, 0.208f, 0.235f, 1.0f );
	style_set ( made, tone::TEXT, 0.878f, 0.886f, 0.906f, 1.0f );
	style_set ( made, tone::TEXT_DIM, 0.553f, 0.565f, 0.604f, 1.0f );
	style_set ( made, tone::ACCENT, 0.31f, 0.553f, 0.957f, 1.0f );
	style_set ( made, tone::ACCENT_TEXT, 1.0f, 1.0f, 1.0f, 1.0f );
	style_set ( made, tone::CONTROL, 0.18f, 0.184f, 0.208f, 1.0f );
	style_set ( made, tone::CONTROL_HOVER, 0.216f, 0.22f, 0.247f, 1.0f );
	style_set ( made, tone::CONTROL_PRESS, 0.255f, 0.259f, 0.29f, 1.0f );
	style_set ( made, tone::ACCENT_SOFT, 0.31f, 0.553f, 0.957f, 0.22f );

	return made;

}

gui::theme gui::style_light ( ) {

	theme made;

	style_set ( made, tone::BACKGROUND, 0.945f, 0.949f, 0.957f, 1.0f );
	style_set ( made, tone::PANEL, 0.984f, 0.984f, 0.988f, 1.0f );
	style_set ( made, tone::RAISED, 1.0f, 1.0f, 1.0f, 1.0f );
	style_set ( made, tone::BORDER, 0.851f, 0.855f, 0.871f, 1.0f );
	style_set ( made, tone::TEXT, 0.106f, 0.11f, 0.125f, 1.0f );
	style_set ( made, tone::TEXT_DIM, 0.42f, 0.431f, 0.467f, 1.0f );
	style_set ( made, tone::ACCENT, 0.2f, 0.443f, 0.871f, 1.0f );
	style_set ( made, tone::ACCENT_TEXT, 1.0f, 1.0f, 1.0f, 1.0f );
	style_set ( made, tone::CONTROL, 0.918f, 0.922f, 0.933f, 1.0f );
	style_set ( made, tone::CONTROL_HOVER, 0.878f, 0.882f, 0.898f, 1.0f );
	style_set ( made, tone::CONTROL_PRESS, 0.831f, 0.835f, 0.855f, 1.0f );
	style_set ( made, tone::ACCENT_SOFT, 0.2f, 0.443f, 0.871f, 0.2f );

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