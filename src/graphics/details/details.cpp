#include "graphics/details/details.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"

constinit const char* const graphics::details_source =
	"bool detail_faded ( uint2 at, float share ) {\n"
	"\tuint2 half = at >> 1u;\n"
	"\tuint step = ( ( ( at.x ^ at.y ) & 1u ) << 3u ) | ( ( at.y & 1u ) << 2u ) | ( ( ( half.x ^ half.y ) & 1u ) << 1u ) | ( half.y & 1u );\n"
	"\tfloat own = ( float ( step ) + 0.5 ) * 0.0625;\n"
	"\treturn share > 0.0 ? own >= share : own < -share;\n"
	"}\n"
	"\n";

void graphics::details_view ( const float* view_projection, float pixels_high, float error, float fade, detail_view& out ) {

	float up = 0.0f;

	out.deeper = 0.0f;

	for ( int32_t c = 0; c < 3; c++ ) {

		up += view_projection [ c * 4 + 1 ] * view_projection [ c * 4 + 1 ];
		out.deeper += view_projection [ c * 4 + 3 ] * view_projection [ c * 4 + 3 ];

	}

	for ( int32_t c = 0; c < 4; c++ )
		out.deep [ c ] = view_projection [ c * 4 + 3 ];

	out.deeper = stock::sqrt ( out.deeper );
	out.allowed = error * 2.0f / stock::max ( stock::sqrt ( up ) * pixels_high, 0.000001f );
	out.fade = fade;
	out.pictured = false;

}

void graphics::details_picture ( const float* eye, detail_view& out ) {

	stock::bytes_copy ( out.eye, eye, 12 );
	out.pictured = true;

}

float graphics::details_allowed ( const detail_view& view, const float* model, const float* low, const float* high ) {

	float deep = view.deep [ 3 ];
	float reach = 0.0f;
	float most = 0.0f;

	for ( int32_t c = 0; c < 3; c++ ) {

		float middle = model [ 12 + c ];
		float wide = 0.0f;

		for ( int32_t a = 0; a < 3; a++ ) {

			middle += model [ a * 4 + c ] * ( low [ a ] + high [ a ] ) * 0.5f;
			wide += model [ c * 4 + a ] * model [ c * 4 + a ];

		}

		deep += view.deep [ c ] * middle;
		most = stock::max ( most, stock::sqrt ( wide ) );
		reach += wide * ( high [ c ] - low [ c ] ) * ( high [ c ] - low [ c ] ) * 0.25f;

	}

	return most > 0.0f ? stock::max ( deep - view.deeper * stock::sqrt ( reach ), 0.0f ) * view.allowed / most : 0.0f;

}

int32_t graphics::details_pick ( const models::model_part& part, float allowed, float fade, detail_pick* out ) {

	int32_t level = 0;

	while ( level < part.level_count && allowed > 0.0f && part.levels [ level ].error <= allowed )
		level++;

	out [ 0 ].first_index = level > 0 ? part.levels [ level - 1 ].first_index : part.first_index;
	out [ 0 ].index_count = level > 0 ? part.levels [ level - 1 ].index_count : part.index_count;
	out [ 0 ].level = level;
	out [ 0 ].share = 0.0f;

	if ( level == 0 || fade <= 0.0f )
		return 1;

	float share = ( allowed - part.levels [ level - 1 ].error ) / stock::max ( part.levels [ level - 1 ].error * fade, 0.000000001f );

	if ( share >= 1.0f )
		return 1;

	out [ 0 ].share = stock::max ( share, 0.001f );
	out [ 1 ].first_index = level > 1 ? part.levels [ level - 2 ].first_index : part.first_index;
	out [ 1 ].index_count = level > 1 ? part.levels [ level - 2 ].index_count : part.index_count;
	out [ 1 ].level = level - 1;
	out [ 1 ].share = -out [ 0 ].share;

	return 2;

}