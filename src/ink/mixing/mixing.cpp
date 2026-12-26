#include "ink/mixing/mixing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

constinit const char* const ink::mixing_names [ MIXING_KINDS ] = {

	"normal", "multiply", "screen", "overlay", "darken", "lighten", "color-dodge", "color-burn", "hard-light", "soft-light", "difference", "exclusion", "hue", "saturation", "color", "luminosity"

};

bool ink::mixing_named ( const char* name, mix_kind& out ) {

	for ( int32_t i = 0; i < MIXING_KINDS; i++ ) {

		if ( !stock::equal ( mixing_names [ i ], name ) )
			continue;

		out = static_cast < mix_kind > ( i );

		return true;

	}

	return false;

}

float ink::mixing_light ( const float* color ) {

	return color [ 0 ] * 0.3f + color [ 1 ] * 0.59f + color [ 2 ] * 0.11f;

}

void ink::mixing_lit ( float* color, float light ) {

	float step = light - mixing_light ( color );

	for ( int32_t i = 0; i < 3; i++ )
		color [ i ] += step;

	float middle = mixing_light ( color );
	float least = stock::min ( color [ 0 ], stock::min ( color [ 1 ], color [ 2 ] ) );
	float most = stock::max ( color [ 0 ], stock::max ( color [ 1 ], color [ 2 ] ) );

	for ( int32_t i = 0; i < 3 && least < 0.0f && middle > least; i++ )
		color [ i ] = middle + ( color [ i ] - middle ) * middle / ( middle - least );

	for ( int32_t i = 0; i < 3 && most > 1.0f && most > middle; i++ )
		color [ i ] = middle + ( color [ i ] - middle ) * ( 1.0f - middle ) / ( most - middle );

}

float ink::mixing_strength ( const float* color ) {

	return stock::max ( color [ 0 ], stock::max ( color [ 1 ], color [ 2 ] ) ) - stock::min ( color [ 0 ], stock::min ( color [ 1 ], color [ 2 ] ) );

}

void ink::mixing_strong ( const float* color, float strength, float* out ) {

	float least = stock::min ( color [ 0 ], stock::min ( color [ 1 ], color [ 2 ] ) );
	float span = mixing_strength ( color );

	for ( int32_t i = 0; i < 3; i++ )
		out [ i ] = span > 0.0f ? ( color [ i ] - least ) * strength / span : 0.0f;

}

float ink::mixing_one ( mix_kind how, float under, float above ) {

	switch ( how ) {

		case mix_kind::MULTIPLY: return under * above;
		case mix_kind::SCREEN: return under + above - under * above;
		case mix_kind::OVERLAY: return mixing_one ( mix_kind::HARD_LIGHT, above, under );
		case mix_kind::DARKEN: return stock::min ( under, above );
		case mix_kind::LIGHTEN: return stock::max ( under, above );
		case mix_kind::DODGE: return under <= 0.0f ? 0.0f : above >= 1.0f ? 1.0f : stock::min ( 1.0f, under / ( 1.0f - above ) );
		case mix_kind::BURN: return under >= 1.0f ? 1.0f : above <= 0.0f ? 0.0f : 1.0f - stock::min ( 1.0f, ( 1.0f - under ) / above );
		case mix_kind::HARD_LIGHT: return above <= 0.5f ? under * above * 2.0f : under + ( above * 2.0f - 1.0f ) * ( 1.0f - under );
		case mix_kind::DIFFERENCE: return stock::abs ( under - above );
		case mix_kind::EXCLUSION: return under + above - 2.0f * under * above;
		default: break;

	}

	if ( how != mix_kind::SOFT_LIGHT )
		return above;

	if ( above <= 0.5f )
		return under - ( 1.0f - 2.0f * above ) * under * ( 1.0f - under );

	float bent = under <= 0.25f ? ( ( 16.0f * under - 12.0f ) * under + 4.0f ) * under : stock::sqrt ( under );

	return under + ( 2.0f * above - 1.0f ) * ( bent - under );

}

void ink::mixing_colors ( mix_kind how, const float* under, const float* above, float* out ) {

	if ( how == mix_kind::HUE ) {

		mixing_strong ( above, mixing_strength ( under ), out );
		mixing_lit ( out, mixing_light ( under ) );

	} else if ( how == mix_kind::SATURATION ) {

		mixing_strong ( under, mixing_strength ( above ), out );
		mixing_lit ( out, mixing_light ( under ) );

	} else if ( how == mix_kind::COLOR || how == mix_kind::LUMINOSITY ) {

		const float* color = how == mix_kind::COLOR ? above : under;

		for ( int32_t i = 0; i < 3; i++ )
			out [ i ] = color [ i ];

		mixing_lit ( out, mixing_light ( how == mix_kind::COLOR ? under : above ) );

	} else {

		for ( int32_t i = 0; i < 3; i++ )
			out [ i ] = mixing_one ( how, under [ i ], above [ i ] );

	}

}

void ink::mixing_lay ( mix_kind how, const float* above, float share, float* to ) {

	float alpha = above [ 3 ] * share;
	float under = to [ 3 ];

	if ( how == mix_kind::NORMAL || alpha <= 0.0f || under <= 0.0f ) {

		for ( int32_t i = 0; i < 4; i++ )
			to [ i ] = above [ i ] * share + to [ i ] * ( 1.0f - alpha );

		return;

	}

	float plain [ 3 ];
	float below [ 3 ];
	float mixed [ 3 ];

	for ( int32_t i = 0; i < 3; i++ ) {

		plain [ i ] = stock::clamp ( above [ i ] / above [ 3 ], 0.0f, 1.0f );
		below [ i ] = stock::clamp ( to [ i ] / under, 0.0f, 1.0f );

	}

	mixing_colors ( how, below, plain, mixed );

	for ( int32_t i = 0; i < 3; i++ )
		to [ i ] = above [ i ] * share * ( 1.0f - under ) + to [ i ] * ( 1.0f - alpha ) + alpha * under * mixed [ i ];

	to [ 3 ] = alpha + under * ( 1.0f - alpha );

}