#include "gui/style/style.h"

gui::theme gui::style_dark ( ) {

	theme made;

	style_set ( made, tone::BACKGROUND, 0.067f, 0.067f, 0.071f, 1.0f );
	style_set ( made, tone::PANEL, 0.118f, 0.118f, 0.122f, 1.0f );
	style_set ( made, tone::RAISED, 0.157f, 0.157f, 0.165f, 1.0f );
	style_set ( made, tone::BORDER, 0.216f, 0.216f, 0.227f, 1.0f );
	style_set ( made, tone::TEXT, 0.863f, 0.863f, 0.875f, 1.0f );
	style_set ( made, tone::TEXT_DIM, 0.545f, 0.549f, 0.569f, 1.0f );
	style_set ( made, tone::ACCENT, 0.259f, 0.533f, 0.906f, 1.0f );
	style_set ( made, tone::ACCENT_TEXT, 1.0f, 1.0f, 1.0f, 1.0f );
	style_set ( made, tone::CONTROL, 0.169f, 0.169f, 0.176f, 1.0f );
	style_set ( made, tone::CONTROL_HOVER, 0.216f, 0.216f, 0.227f, 1.0f );
	style_set ( made, tone::CONTROL_PRESS, 0.259f, 0.259f, 0.271f, 1.0f );
	style_set ( made, tone::ACCENT_SOFT, 0.259f, 0.533f, 0.906f, 0.24f );
	style_set ( made, tone::WARNING, 0.949f, 0.682f, 0.267f, 1.0f );

	return made;

}

gui::theme gui::style_light ( ) {

	theme made;

	style_set ( made, tone::BACKGROUND, 0.851f, 0.851f, 0.859f, 1.0f );
	style_set ( made, tone::PANEL, 0.957f, 0.957f, 0.961f, 1.0f );
	style_set ( made, tone::RAISED, 0.922f, 0.922f, 0.929f, 1.0f );
	style_set ( made, tone::BORDER, 0.796f, 0.796f, 0.808f, 1.0f );
	style_set ( made, tone::TEXT, 0.11f, 0.11f, 0.118f, 1.0f );
	style_set ( made, tone::TEXT_DIM, 0.42f, 0.42f, 0.439f, 1.0f );
	style_set ( made, tone::ACCENT, 0.18f, 0.443f, 0.839f, 1.0f );
	style_set ( made, tone::ACCENT_TEXT, 1.0f, 1.0f, 1.0f, 1.0f );
	style_set ( made, tone::CONTROL, 1.0f, 1.0f, 1.0f, 1.0f );
	style_set ( made, tone::CONTROL_HOVER, 0.886f, 0.886f, 0.898f, 1.0f );
	style_set ( made, tone::CONTROL_PRESS, 0.831f, 0.831f, 0.847f, 1.0f );
	style_set ( made, tone::ACCENT_SOFT, 0.18f, 0.443f, 0.839f, 0.18f );
	style_set ( made, tone::WARNING, 0.776f, 0.471f, 0.039f, 1.0f );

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