#include "gui/skins/skins.h"
#include "stock/math/scalar/scalar.h"

void gui::skin_resolve ( const theme& look, const skin_color& color, float* out ) {

	const float* from = color.tone >= 0 ? style_color ( look, static_cast < tone > ( color.tone ) ) : color.rgba;

	for ( int32_t i = 0; i < 4; i++ )
		out [ i ] = from [ i ];

}

void gui::skin_apply ( const theme& look, const skin_state& state, float weight, skin_mix& out ) {

	float t = stock::clamp ( weight, 0.0f, 1.0f );

	if ( t <= 0.0f )
		return;

	for ( int32_t c = 0; c < SKINS_COLORS; c++ ) {

		if ( !state.colors [ c ].set )
			continue;

		float wanted [ 4 ] = { };

		skin_resolve ( look, state.colors [ c ], wanted );

		for ( int32_t i = 0; i < 4; i++ )
			out.colors [ c ] [ i ] += ( wanted [ i ] - out.colors [ c ] [ i ] ) * t;

	}

	if ( state.lined )
		out.line += ( state.line - out.line ) * t;

}

void gui::skin_blend ( const theme& look, const skin& from, bool focused, bool disabled, float glow, float press, skin_mix& out ) {

	const float* ink = style_color ( look, tone::TEXT );
	const float* border = style_color ( look, tone::BORDER );
	const float* accent = style_color ( look, tone::ACCENT );

	out = skin_mix ( );

	for ( int32_t i = 0; i < 4; i++ ) {

		out.colors [ SKINS_INK ] [ i ] = ink [ i ];
		out.colors [ SKINS_OUTLINE ] [ i ] = border [ i ];
		out.colors [ SKINS_ACCENT ] [ i ] = accent [ i ];

	}

	skin_apply ( look, from.states [ SKINS_REST ], 1.0f, out );

	if ( disabled ) {

		skin_apply ( look, from.states [ SKINS_DISABLED ], 1.0f, out );

		return;

	}

	skin_apply ( look, from.states [ SKINS_HOVER ], glow, out );
	skin_apply ( look, from.states [ SKINS_PRESSED ], press, out );

	if ( focused )
		skin_apply ( look, from.states [ SKINS_FOCUSED ], 1.0f, out );

}

int32_t gui::skin_find ( const stock::list < skin >& skins, const char* name ) {

	for ( int32_t i = 0; name && i < skins.count ( ); i++ )
		if ( skins [ i ].name == name )
			return i;

	return SKINS_NONE;

}