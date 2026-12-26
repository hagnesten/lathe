#include "ink/svg_effects/svg_effects.h"
#include "ink/effects/effects.h"
#include "ink/mixing/mixing.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

int32_t ink::svg_effects_source ( const svg_effect_reader& to, const char* name ) {

	int32_t last = to.made.steps.count ( ) - 1;

	if ( !name || !name [ 0 ] )
		return last >= 0 ? last : EFFECT_SOURCE;

	if ( stock::equal ( name, "SourceGraphic" ) )
		return EFFECT_SOURCE;

	if ( stock::equal ( name, "SourceAlpha" ) )
		return EFFECT_SHADOW;

	for ( int32_t i = last; i >= 0; i-- )
		if ( to.names [ i ] == name )
			return i;

	return stock::starts ( name, "Background" ) || stock::equal ( name, "FillPaint" ) || stock::equal ( name, "StrokePaint" ) ? EFFECT_NOTHING : last >= 0 ? last : EFFECT_SOURCE;

}

float ink::svg_effects_reach ( const svg_effect_reader& to, int32_t which ) {

	return which >= 0 ? to.reaches [ which ] : 0.0f;

}

void ink::svg_effects_pair ( const svg_reader& reader, int32_t node, const char* name, float fallback, float* out ) {

	word_reader words = words_begin ( svg_attribute ( reader, node, name ) );

	out [ 0 ] = fallback;

	if ( words.at )
		words_real ( words, out [ 0 ] );

	out [ 1 ] = out [ 0 ];

	if ( words.at )
		words_real ( words, out [ 1 ] );

}

void ink::svg_effects_numbers ( const char* letters, stock::list < float >& out ) {

	word_reader words = words_begin ( letters );
	float value = 0.0f;

	while ( letters && out.count ( ) < SVG_EFFECTS_NUMBERS_MOST && words_real ( words, value ) )
		out.push ( value );

}

void ink::svg_effects_add ( svg_effect_reader& to, const effect_step& step, const char* name, float reach ) {

	to.made.steps.push ( step );
	to.names.push ( stock::text ( name ? name : "" ) );
	to.reaches.push ( stock::is_finite ( reach ) ? reach : 0.0f );

}

void ink::svg_effects_turned ( const svg_effect_reader& to, const float* pair, float* out ) {

	const fonts::placement& by = to.where;
	float across = stock::max ( pair [ 0 ], 0.0f );
	float down = stock::max ( pair [ 1 ], 0.0f );

	out [ 0 ] = stock::sqrt ( across * by.xx * across * by.xx + down * by.xy * down * by.xy );
	out [ 1 ] = stock::sqrt ( across * by.yx * across * by.yx + down * by.yy * down * by.yy );

}

void ink::svg_effects_flood ( svg_reader& reader, int32_t node, effect_step& out ) {

	stock::text value;

	out.kind = effect_kind::FLOOD;
	out.values [ 3 ] = 1.0f;

	if ( svg_value ( reader, node, "flood-color", value ) ) {

		word_reader words = words_begin ( value.get ( ) );

		words_color ( words, out.values );

	}

	if ( svg_value ( reader, node, "flood-opacity", value ) )
		out.values [ 3 ] *= words_share ( value.get ( ), 1.0f );

}

void ink::svg_effects_matrix ( const svg_reader& reader, int32_t node, effect_step& out ) {

	const char* given = svg_attribute ( reader, node, "type" );
	stock::text type ( given ? given : "matrix" );
	const float light [ 3 ] = { 0.213f, 0.715f, 0.072f };
	stock::list < float > numbers;

	svg_effects_numbers ( svg_attribute ( reader, node, "values" ), numbers );
	out.kind = effect_kind::COLORS;

	for ( int32_t i = 0; i < 20; i++ )
		out.values [ i ] = i % 6 == 0 ? 1.0f : 0.0f;

	if ( type == "matrix" ) {

		for ( int32_t i = 0; i < 20 && numbers.count ( ) >= 20; i++ )
			out.values [ i ] = numbers [ i ];

	} else if ( type == "luminanceToAlpha" ) {

		for ( int32_t i = 0; i < 20; i++ )
			out.values [ i ] = i >= 15 && i < 18 ? light [ i - 15 ] : 0.0f;

	} else if ( type == "saturate" ) {

		float keep = numbers.empty ( ) ? 1.0f : numbers [ 0 ];

		for ( int32_t i = 0; i < 9; i++ )
			out.values [ i / 3 * 5 + i % 3 ] = light [ i % 3 ] * ( 1.0f - keep ) + ( i % 4 == 0 ? keep : 0.0f );

	} else if ( type == "hueRotate" ) {

		const float bent [ 9 ] = { -0.213f, -0.715f, 0.928f, 0.143f, 0.140f, -0.283f, -0.787f, 0.715f, 0.072f };
		float turn = numbers.empty ( ) ? 0.0f : numbers [ 0 ] * 3.14159265f / 180.0f;
		float along = stock::cos ( turn );
		float across = stock::sin ( turn );

		for ( int32_t i = 0; i < 9; i++ )
			out.values [ i / 3 * 5 + i % 3 ] = light [ i % 3 ] + along * ( ( i % 4 == 0 ? 1.0f : 0.0f ) - light [ i % 3 ] ) + across * bent [ i ];

	}

}

void ink::svg_effects_curves ( const svg_reader& reader, int32_t node, effect_step& out ) {

	const char* names [ 4 ] = { "feFuncR", "feFuncG", "feFuncB", "feFuncA" };

	out.kind = effect_kind::CURVES;

	for ( const char* name : names ) {

		int32_t found = XML_NO_NODE;

		for ( int32_t at = reader.page.nodes [ node ].first; at != XML_NO_NODE; at = reader.page.nodes [ at ].next )
			if ( stock::equal ( svg_name ( reader, at ), name ) )
				found = at;

		const char* given = found == XML_NO_NODE ? nullptr : svg_attribute ( reader, found, "type" );
		stock::text type ( given ? given : "identity" );
		stock::list < float > steps;

		if ( found != XML_NO_NODE )
			svg_effects_numbers ( svg_attribute ( reader, found, "tableValues" ), steps );

		int32_t count = steps.count ( );

		for ( int32_t i = 0; i < EFFECTS_CURVE; i++ ) {

			float from = static_cast < float > ( i ) / ( EFFECTS_CURVE - 1 );
			float made = from;

			if ( type == "table" && count > 0 ) {

				float place = from * static_cast < float > ( count - 1 );
				int32_t low = stock::min ( static_cast < int32_t > ( place ), count - 1 );
				int32_t high = stock::min ( low + 1, count - 1 );

				made = steps [ low ] + ( steps [ high ] - steps [ low ] ) * ( place - static_cast < float > ( low ) );

			} else if ( type == "discrete" && count > 0 ) {

				made = steps [ stock::min ( static_cast < int32_t > ( from * static_cast < float > ( count ) ), count - 1 ) ];

			} else if ( type == "linear" ) {

				made = svg_length ( reader, found, "slope", 1.0f, 1.0f ) * from + svg_length ( reader, found, "intercept", 1.0f, 0.0f );

			} else if ( type == "gamma" ) {

				made = svg_length ( reader, found, "amplitude", 1.0f, 1.0f ) * stock::pow ( from, svg_length ( reader, found, "exponent", 1.0f, 1.0f ) ) + svg_length ( reader, found, "offset", 1.0f, 0.0f );

			}

			out.curves.push ( stock::is_finite ( made ) ? stock::clamp ( made, 0.0f, 1.0f ) : 0.0f );

		}

	}

}

void ink::svg_effects_step ( svg_reader& reader, int32_t node, int32_t filter, svg_effect_reader& to ) {

	const char* name = svg_name ( reader, node );
	const char* result = svg_attribute ( reader, node, "result" );
	const char* how = svg_attribute ( reader, node, "operator" );
	effect_step step;
	stock::text value;
	float pair [ 2 ];

	if ( svg_attribute ( reader, node, "width" ) || svg_attribute ( reader, node, "height" ) )
		svg_leave_out ( reader, "the areas of single filter steps" );

	step.light = !( ( svg_value ( reader, node, "color-interpolation-filters", value ) || svg_value ( reader, filter, "color-interpolation-filters", value ) ) && value == "sRGB" );
	step.from = svg_effects_source ( to, svg_attribute ( reader, node, "in" ) );
	step.under = svg_effects_source ( to, svg_attribute ( reader, node, "in2" ) );

	float reach = svg_effects_reach ( to, step.from );
	float both = stock::max ( reach, svg_effects_reach ( to, step.under ) );

	if ( stock::equal ( name, "feGaussianBlur" ) ) {

		step.kind = effect_kind::BLUR;
		svg_effects_pair ( reader, node, "stdDeviation", 0.0f, pair );
		svg_effects_turned ( to, pair, step.values );
		reach += stock::max ( step.values [ 0 ], step.values [ 1 ] ) * EFFECTS_REACH;

	} else if ( stock::equal ( name, "feOffset" ) || stock::equal ( name, "feDropShadow" ) ) {

		bool shadow = name [ 2 ] == 'D';
		float x = svg_length ( reader, node, "dx", 1.0f, shadow ? 2.0f : 0.0f );
		float y = svg_length ( reader, node, "dy", 1.0f, shadow ? 2.0f : 0.0f );
		int32_t shown = step.from;

		if ( shadow ) {

			step.kind = effect_kind::BLUR;
			svg_effects_pair ( reader, node, "stdDeviation", 2.0f, pair );
			svg_effects_turned ( to, pair, step.values );
			reach += stock::max ( step.values [ 0 ], step.values [ 1 ] ) * EFFECTS_REACH;
			svg_effects_add ( to, step, nullptr, reach );
			step = effect_step ( );
			step.from = to.made.steps.count ( ) - 1;

		}

		step.kind = effect_kind::MOVE;
		step.light = false;
		step.values [ 0 ] = to.where.xx * x + to.where.xy * y;
		step.values [ 1 ] = to.where.yx * x + to.where.yy * y;
		reach += stock::max ( stock::abs ( step.values [ 0 ] ), stock::abs ( step.values [ 1 ] ) );

		if ( shadow ) {

			svg_effects_add ( to, step, nullptr, reach );
			step = effect_step ( );
			svg_effects_flood ( reader, node, step );
			svg_effects_add ( to, step, nullptr, 0.0f );
			step = effect_step ( );
			step.kind = effect_kind::INSIDE;
			step.from = to.made.steps.count ( ) - 1;
			step.under = step.from - 1;
			svg_effects_add ( to, step, nullptr, reach );
			step = effect_step ( );
			step.kind = effect_kind::MERGE;
			step.more.push ( to.made.steps.count ( ) - 1 );
			step.more.push ( shown );

		}

	} else if ( stock::equal ( name, "feFlood" ) ) {

		svg_effects_flood ( reader, node, step );
		reach = 0.0f;

	} else if ( stock::equal ( name, "feColorMatrix" ) ) {

		svg_effects_matrix ( reader, node, step );

	} else if ( stock::equal ( name, "feComponentTransfer" ) ) {

		svg_effects_curves ( reader, node, step );

	} else if ( stock::equal ( name, "feBlend" ) ) {

		step.kind = effect_kind::MIX;
		reach = both;

		if ( svg_attribute ( reader, node, "mode" ) )
			mixing_named ( svg_attribute ( reader, node, "mode" ), step.mix );

	} else if ( stock::equal ( name, "feComposite" ) ) {

		const char* names [ 6 ] = { "over", "in", "out", "atop", "xor", "arithmetic" };
		const char* parts [ 4 ] = { "k1", "k2", "k3", "k4" };

		step.kind = effect_kind::OVER;
		reach = both;

		for ( int32_t i = 0; i < 6 && how; i++ )
			if ( stock::equal ( how, names [ i ] ) )
				step.kind = static_cast < effect_kind > ( static_cast < int32_t > ( effect_kind::OVER ) + i );

		for ( int32_t i = 0; i < 4; i++ )
			step.values [ i ] = svg_length ( reader, node, parts [ i ], 1.0f, 0.0f );

	} else if ( stock::equal ( name, "feMerge" ) ) {

		step.kind = effect_kind::MERGE;
		reach = 0.0f;

		for ( int32_t at = reader.page.nodes [ node ].first; at != XML_NO_NODE; at = reader.page.nodes [ at ].next ) {

			if ( !stock::equal ( svg_name ( reader, at ), "feMergeNode" ) || step.more.count ( ) >= SVG_EFFECTS_STEPS_MOST )
				continue;

			step.more.push ( svg_effects_source ( to, svg_attribute ( reader, at, "in" ) ) );
			reach = stock::max ( reach, svg_effects_reach ( to, step.more.back ( ) ) );

		}

	} else if ( stock::equal ( name, "feMorphology" ) ) {

		step.kind = how && stock::equal ( how, "dilate" ) ? effect_kind::THICK : effect_kind::THIN;
		svg_effects_pair ( reader, node, "radius", 0.0f, pair );
		svg_effects_turned ( to, pair, step.values );
		reach += stock::max ( step.values [ 0 ], step.values [ 1 ] );

	} else {

		svg_leave_out ( reader, "some filter steps" );

	}

	svg_effects_add ( to, step, result, reach );

}

int32_t ink::svg_effects_read ( svg_reader& reader, int32_t node, const fonts::placement& where ) {

	svg_effect_reader to;

	to.where = where;

	const char* units = svg_attribute ( reader, node, "primitiveUnits" );

	if ( units && stock::equal ( units, "objectBoundingBox" ) )
		svg_leave_out ( reader, "filter steps measured by the shape" );

	for ( int32_t at = reader.page.nodes [ node ].first; at != XML_NO_NODE && to.made.steps.count ( ) < SVG_EFFECTS_STEPS_MOST; at = reader.page.nodes [ at ].next )
		if ( stock::starts ( svg_name ( reader, at ), "fe" ) )
			svg_effects_step ( reader, at, node, to );

	if ( to.made.steps.empty ( ) )
		return -1;

	reader.reach += to.reaches.back ( );
	reader.into->effects.push ( stock::move ( to.made ) );

	return reader.into->effects.count ( ) - 1;

}