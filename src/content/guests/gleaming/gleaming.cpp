#include "content/guests/gleaming/gleaming.h"
#include "content/guests/leveling/leveling.h"
#include "content/guests/stamping/stamping.h"
#include "image/picture/picture.h"
#include "image/png/png.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

bool content::gleaming_known ( const guest_part& part ) {

	return part.type == 114 && part.from && sheets_child ( *part.from, part.node, "m_LightType" ) >= 0 && sheets_child ( *part.from, part.node, "m_PointLightOuterRadius" ) >= 0;

}

bool content::gleaming_casts ( const guest_part& part ) {

	return part.type == 114 && part.from && sheets_child ( *part.from, part.node, "m_CastsShadows" ) >= 0 && sheets_child ( *part.from, part.node, "m_SelfShadows" ) >= 0;

}

bool content::gleaming_put ( guest_turn& turn, const guest_part& part, uint64_t key ) {

	if ( gleaming_casts ( part ) )
		return true;

	if ( !gleaming_known ( part ) )
		return false;

	int64_t kind = casting_whole ( part, "m_LightType", nullptr, GLEAMING_POINT );

	if ( casting_whole ( part, "m_Enabled", nullptr, 1 ) == 0 )
		return true;

	if ( !turn.flat ) {

		turning_left ( turn.tally, stock::text ( "2D lights in a 3D scene" ) );

		return true;

	}

	if ( kind == GLEAMING_WHOLE ) {

		turning_number ( turn, key, "light_2d.kind", 1.0 );
		gleaming_common ( turn, part, key );

	} else if ( kind == GLEAMING_SPRITE )
		gleaming_sprite ( turn, part, key );
	else if ( kind == GLEAMING_POINT )
		gleaming_point ( turn, part, key );
	else if ( kind == GLEAMING_FREE || kind == GLEAMING_SIDES )
		gleaming_shape ( turn, part, key, kind == GLEAMING_FREE );
	else
		turning_left ( turn.tally, stock::text ( "2D lights of a kind Lathe does not know" ) );

	return true;

}

void content::gleaming_common ( guest_turn& turn, const guest_part& part, uint64_t key ) {

	const double color [ 4 ] = { casting_real ( part, "m_Color", "r", 1.0 ), casting_real ( part, "m_Color", "g", 1.0 ), casting_real ( part, "m_Color", "b", 1.0 ), 1.0 };
	bool shadows = casting_whole ( part, "m_ShadowIntensityEnabled", nullptr, casting_whole ( part, "m_ShadowsEnabled", nullptr, 1 ) ) != 0 && casting_real ( part, "m_ShadowIntensity", nullptr, 0.0 ) > 0.0;

	turning_numbers ( turn, key, "light_2d.color", color, 4 );
	turning_number ( turn, key, "light_2d.intensity", stock::max ( casting_real ( part, "m_Intensity", nullptr, 1.0 ), 0.0 ) );
	turning_truth ( turn, key, "light_2d.shadows", shadows );

	if ( casting_whole ( part, "m_NormalMapQuality", nullptr, GLEAMING_NO_NORMALS ) != GLEAMING_NO_NORMALS )
		turning_number ( turn, key, "light_2d.height", stock::max ( casting_real ( part, "m_NormalMapDistance", nullptr, 3.0 ), 0.0 ) );

	if ( shadows && casting_real ( part, "m_ShadowIntensity", nullptr, 1.0 ) < 0.9 )
		turning_left ( turn.tally, stock::text ( "faint shadows of 2D lights, which are whole" ) );

}

void content::gleaming_point ( guest_turn& turn, const guest_part& part, uint64_t key ) {

	double outer = stock::max ( casting_real ( part, "m_PointLightOuterRadius", nullptr, 1.0 ), 0.0 );
	double inner = stock::clamp ( casting_real ( part, "m_PointLightInnerRadius", nullptr, 0.0 ), 0.0, outer );
	double cone = stock::clamp ( casting_real ( part, "m_PointLightOuterAngle", nullptr, 360.0 ), 0.0, 360.0 );
	double full = stock::clamp ( casting_real ( part, "m_PointLightInnerAngle", nullptr, 360.0 ), 0.0, cone );
	double size [ 2 ];
	uint64_t to = key;

	if ( cone < 360.0 ) {

		to = turning_key ( turn, part.id, 4 );
		turning_entity ( turn, to, stock::text ( "Light" ), key, 0 );
		turning_number ( turn, to, "rotation_2d.angle", stock::pi_float * 0.5f );
		turning_number ( turn, to, "light_2d.cone", stock::max ( cone, 1.0 ) );
		turning_number ( turn, to, "light_2d.inner", full );

	}

	turning_number ( turn, to, "light_2d.kind", cone < 360.0 ? 2.0 : 0.0 );
	turning_number ( turn, to, "light_2d.radius", outer );
	gleaming_common ( turn, part, to );

	if ( !gleaming_picture ( turn, part, to, size ) && outer > 0.0 && inner / outer > GLEAMING_CORE )
		gleaming_draw ( turn, to, stock::list < stock::vector2 > ( ), static_cast < float > ( inner / outer ), static_cast < float > ( 1.0 - inner / outer ) );

}

void content::gleaming_sprite ( guest_turn& turn, const guest_part& part, uint64_t key ) {

	double size [ 2 ];

	if ( !gleaming_picture ( turn, part, key, size ) ) {

		turning_left ( turn.tally, stock::text ( "2D lights without their picture" ) );

		return;

	}

	if ( size [ 0 ] > size [ 1 ] * GLEAMING_SQUARE || size [ 1 ] > size [ 0 ] * GLEAMING_SQUARE )
		turning_left ( turn.tally, stock::text ( "pictures of 2D lights that are not square, which are stretched" ) );

	turning_number ( turn, key, "light_2d.kind", 0.0 );
	turning_number ( turn, key, "light_2d.radius", stock::max ( size [ 0 ], size [ 1 ] ) * 0.5 );
	gleaming_common ( turn, part, key );

}

bool content::gleaming_picture ( guest_turn& turn, const guest_part& part, uint64_t key, double ( &size ) [ 2 ] ) {

	guest_link link = casting_points ( turn.cast, part, "m_LightCookieSprite" );
	const int32_t* file = turn.company.census.known.find ( link.id );

	if ( !file || turn.company.census.files [ *file ].asset != asset_kind::PICTURE )
		return false;

	const guest_plate& plate = stamping_plate ( turn.company, *file );
	const guest_stamp* stamp = stamping_find ( plate, link.file );

	if ( !stamping_fits ( plate, stamp ) )
		return false;

	for ( int32_t i = 0; i < 2; i++ )
		size [ i ] = stamp->size [ i ] / plate.pixels;

	turning_words ( turn, key, "light_2d.picture", stock::writer ( ).add ( turn.prefix ).add ( turn.company.census.files [ *file ].relative ).add ( stamping_part ( plate, *stamp ) ).take ( ) );

	return true;

}

void content::gleaming_shape ( guest_turn& turn, const guest_part& part, uint64_t key, bool free ) {

	stock::list < stock::vector2 > points;
	float fade = static_cast < float > ( stock::clamp ( casting_real ( part, "m_ShapeLightFalloffSize", nullptr, 0.5 ), 0.0, 100000.0 ) );
	int32_t list = sheets_child ( *part.from, part.node, "m_ShapePath" );
	float radius = static_cast < float > ( stock::clamp ( casting_real ( part, "m_ShapeLightParametricRadius", nullptr, 1.0 ), 0.0, 100000.0 ) );
	float start = static_cast < float > ( casting_real ( part, "m_ShapeLightParametricAngleOffset", nullptr, 0.0 ) );
	int32_t sides = static_cast < int32_t > ( stock::clamp ( casting_whole ( part, "m_ShapeLightParametricSides", nullptr, 5 ), static_cast < int64_t > ( 3 ), static_cast < int64_t > ( GLEAMING_SIDES_MOST ) ) );

	for ( int32_t at = free && list >= 0 ? part.from->nodes [ list ].first : SHEETS_NONE; at >= 0 && points.count ( ) < GLEAMING_POINTS_MOST; at = part.from->nodes [ at ].next )
		points.push ( { static_cast < float > ( sheets_real ( *part.from, sheets_child ( *part.from, at, "x" ), 0.0 ) ), static_cast < float > ( sheets_real ( *part.from, sheets_child ( *part.from, at, "y" ), 0.0 ) ) } );

	for ( int32_t i = 0; !free && i < sides; i++ ) {

		float angle = ( 90.0f + start + 360.0f * static_cast < float > ( i ) / static_cast < float > ( sides ) ) * stock::radians_per_degree_float;

		points.push ( { stock::cos ( angle ) * radius, stock::sin ( angle ) * radius } );

	}

	if ( points.count ( ) < 3 ) {

		turning_left ( turn.tally, stock::text ( "2D lights without a shape" ) );

		return;

	}

	stock::vector2 low = points [ 0 ];
	stock::vector2 high = points [ 0 ];

	for ( stock::vector2& one : points ) {

		one.x = turn.mirrored ? -one.x : one.x;
		low = &one == points.data ( ) ? one : stock::vector2 { stock::min ( low.x, one.x ), stock::min ( low.y, one.y ) };
		high = &one == points.data ( ) ? one : stock::vector2 { stock::max ( high.x, one.x ), stock::max ( high.y, one.y ) };

	}

	stock::vector2 middle = { ( low.x + high.x ) * 0.5f, ( low.y + high.y ) * 0.5f };
	float reach = stock::max ( high.x - low.x, high.y - low.y ) * 0.5f + fade;

	if ( !stock::is_finite ( reach ) || !stock::is_finite ( middle.x + middle.y ) || reach <= 0.0f ) {

		turning_left ( turn.tally, stock::text ( "2D lights without a shape" ) );

		return;

	}

	for ( stock::vector2& one : points )
		one = { ( one.x - middle.x ) / reach, ( one.y - middle.y ) / reach };

	const double place [ 3 ] = { middle.x, middle.y, 0.0 };
	uint64_t to = turning_key ( turn, part.id, 4 );

	turning_entity ( turn, to, stock::text ( "Light" ), key, 0 );
	turning_numbers ( turn, to, "position.value", place, 3 );
	turning_number ( turn, to, "light_2d.kind", 0.0 );
	turning_number ( turn, to, "light_2d.radius", reach );
	gleaming_common ( turn, part, to );
	gleaming_draw ( turn, to, points, 0.0f, fade / reach );

}

void content::gleaming_draw ( guest_turn& turn, uint64_t key, const stock::list < stock::vector2 >& points, float core, float fade ) {

	image::picture made;
	stock::list < uint8_t > bytes;
	float half = GLEAMING_PIXELS * 0.5f;
	int32_t before = 0;

	fade = stock::max ( fade, GLEAMING_EDGE / half );

	if ( !made.create ( GLEAMING_PIXELS, GLEAMING_PIXELS, image::layout::RGB8 ) )
		return;

	for ( int32_t y = 0; y < GLEAMING_PIXELS; y++ ) {

		for ( int32_t x = 0; x < GLEAMING_PIXELS; x++ ) {

			stock::vector2 at = { ( static_cast < float > ( x ) + 0.5f ) / half - 1.0f, 1.0f - ( static_cast < float > ( y ) + 0.5f ) / half };
			float away = points.empty ( ) ? stock::sqrt ( at.x * at.x + at.y * at.y ) - core : gleaming_away ( points, at );
			float left = stock::clamp ( 1.0f - away / fade, 0.0f, 1.0f );
			bool edge = x == 0 || y == 0 || x == GLEAMING_PIXELS - 1 || y == GLEAMING_PIXELS - 1;

			for ( int32_t k = 0; k < 3; k++ )
				made.row ( y ) [ x * 3 + k ] = edge ? 0 : static_cast < uint8_t > ( left * left * ( 3.0f - 2.0f * left ) * 255.0f + 0.5f );

		}

	}

	if ( !image::png_write ( made, bytes ) )
		return;

	stock::text path;

	for ( const guest_side& one : turn.tally.sides ) {

		if ( one.from != turn.source || one.bytes.empty ( ) )
			continue;

		if ( one.bytes.count ( ) == bytes.count ( ) && stock::bytes_equal ( one.bytes.data ( ), bytes.data ( ), bytes.count ( ) ) )
			path = one.to;

		before++;

	}

	if ( path.empty ( ) ) {

		guest_side& side = turn.tally.sides.emplace ( );

		path = stock::writer ( ).add ( turn.source.get ( ), turn.source.size ( ) - stock::path_extension ( turn.source ).size ( ) - 1 ).add ( "-light" ).number ( before + 1 ).add ( ".png" ).take ( );
		side.from = turn.source;
		side.to = path;
		side.bytes = stock::move ( bytes );

	}

	turning_words ( turn, key, "light_2d.picture", stock::writer ( ).add ( turn.prefix ).add ( path ).take ( ) );

}

float content::gleaming_away ( const stock::list < stock::vector2 >& points, stock::vector2 at ) {

	float best = 1000000.0f;
	bool inside = false;

	for ( int32_t i = 0, last = points.count ( ) - 1; i < points.count ( ); last = i++ ) {

		stock::vector2 from = points [ last ];
		stock::vector2 along = { points [ i ].x - from.x, points [ i ].y - from.y };
		stock::vector2 toward = { at.x - from.x, at.y - from.y };
		float length = along.x * along.x + along.y * along.y;
		float share = length > 0.0f ? stock::clamp ( ( toward.x * along.x + toward.y * along.y ) / length, 0.0f, 1.0f ) : 0.0f;
		float across = toward.x - along.x * share;
		float up = toward.y - along.y * share;

		best = stock::min ( best, across * across + up * up );

		if ( ( from.y > at.y ) != ( points [ i ].y > at.y ) && at.x < from.x + along.x * toward.y / along.y )
			inside = !inside;

	}

	return inside ? 0.0f : stock::sqrt ( best );

}

bool content::gleaming_shadowed ( const guest_cast& cast ) {

	for ( const guest_part& one : cast.parts )
		if ( !one.gone && gleaming_known ( one ) && casting_real ( one, "m_ShadowIntensity", nullptr, 0.0 ) > 0.0 )
			return true;

	return false;

}

void content::gleaming_shade ( guest_turn& turn, const guest_stand& stand, uint64_t key ) {

	const guest_part* found = nullptr;
	bool drawn = false;
	bool solid = false;

	turn.shadeless = false;

	if ( !turn.shaded )
		return;

	for ( int32_t at : stand.others ) {

		const guest_part& part = turn.cast.parts [ at ];
		bool on = casting_whole ( part, "m_Enabled", nullptr, 1 ) != 0;

		found = on && gleaming_casts ( part ) ? &part : found;
		drawn = drawn || ( on && part.type == STAMPING_KIND );
		solid = solid || ( on && leveling_collides ( part ) );

	}

	bool casts = found && casting_whole ( *found, "m_CastsShadows", nullptr, 1 ) != 0 && casting_whole ( *found, "m_ShadowCastingSource", nullptr, 1 ) != 0;

	turn.shadeless = !casts || drawn;

	if ( casts && drawn )
		turning_number ( turn, key, "shadow_2d.from", 0.0 );
	else if ( solid )
		gleaming_rest ( turn, key );

}

void content::gleaming_rest ( guest_turn& turn, uint64_t key ) {

	if ( turn.shadeless )
		turning_number ( turn, key, "shadow_2d.from", 2.0 );

}