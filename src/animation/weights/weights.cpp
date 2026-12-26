#include "animation/weights/weights.h"
#include "animation/bones/bones.h"
#include "world/links/transforms/transforms.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/exponential/exponential.h"

void animation::weights_unpack ( const skin_vertex& one, float* raw ) {

	for ( int32_t s = 0; s < SKINS_BONES; s++ )
		raw [ s ] = 0.0f;

	for ( int32_t k = 0; k < SKINS_INFLUENCES; k++ )
		if ( one.slots [ k ] < SKINS_BONES )
			raw [ one.slots [ k ] ] += static_cast < float > ( one.weights [ k ] ) / static_cast < float > ( SKINS_WHOLE );

}

void animation::weights_pack ( const float* raw, skin_vertex& out ) {

	int32_t picked [ SKINS_INFLUENCES ] = { -1, -1, -1, -1 };
	int32_t count = 0;
	double total = 0.0;

	out = skin_vertex ( );

	for ( int32_t k = 0; k < SKINS_INFLUENCES; k++ ) {

		int32_t best = -1;

		for ( int32_t s = 0; s < SKINS_BONES; s++ ) {

			bool taken = false;

			for ( int32_t j = 0; j < count; j++ )
				taken = taken || picked [ j ] == s;

			if ( taken || !( raw [ s ] > 0.0f ) || !stock::is_finite ( raw [ s ] ) )
				continue;

			if ( best < 0 || raw [ s ] > raw [ best ] )
				best = s;

		}

		if ( best < 0 )
			break;

		picked [ count++ ] = best;
		total += static_cast < double > ( raw [ best ] );

	}

	if ( count == 0 || !( total > 0.0 ) )
		return;

	uint32_t given = 0;
	double rests [ SKINS_INFLUENCES ] = { };

	for ( int32_t k = 0; k < count; k++ ) {

		double exact = static_cast < double > ( raw [ picked [ k ] ] ) / total * static_cast < double > ( SKINS_WHOLE );
		uint32_t whole = static_cast < uint32_t > ( stock::floor ( exact ) );

		out.slots [ k ] = static_cast < uint8_t > ( picked [ k ] );
		out.weights [ k ] = static_cast < uint16_t > ( whole );
		rests [ k ] = exact - static_cast < double > ( whole );
		given += whole;

	}

	while ( given < SKINS_WHOLE ) {

		int32_t best = 0;

		for ( int32_t k = 1; k < count; k++ )
			if ( rests [ k ] > rests [ best ] )
				best = k;

		out.weights [ best ]++;
		rests [ best ] = -1.0;
		given++;

	}

}

float animation::weights_of ( const skin_vertex& one, int32_t slot ) {

	float raw [ SKINS_BONES ] = { };

	weights_unpack ( one, raw );

	return slot >= 0 && slot < SKINS_BONES ? raw [ slot ] : 0.0f;

}

void animation::weights_mix ( const stock::list < skin_vertex >& vertices, const web_share& share, skin_vertex& out ) {

	float shared [ SKINS_BONES ] = { };

	for ( int32_t k = 0; k < 3; k++ ) {

		float theirs [ SKINS_BONES ] = { };

		weights_unpack ( vertices [ share.from [ k ] ], theirs );

		for ( int32_t s = 0; s < SKINS_BONES; s++ )
			shared [ s ] += theirs [ s ] * share.part [ k ];

	}

	weights_pack ( shared, out );

}

void animation::weights_rest_points ( const world::world& in, world::entity one, const skin_data& data, stock::list < double >& out ) {

	affine_2d place = affine_placed ( world::transforms_world ( in, one ) );
	float size [ 2 ] = { };
	float pivot [ 2 ] = { };
	int32_t count = skins_count ( data );

	out.clear ( );
	skins_sprite ( in, one, size, pivot );

	for ( int32_t i = 0; i < count; i++ ) {

		float x = 0.0f;
		float y = 0.0f;
		float u = 0.0f;
		float v = 0.0f;
		double wx = 0.0;
		double wy = 0.0;

		skins_place ( data, size, pivot, i, x, y, u, v );
		affine_point ( place, static_cast < double > ( x ), static_cast < double > ( y ), wx, wy );
		out.push ( wx );
		out.push ( wy );

	}

}

bool animation::weights_auto ( world::world& in, world::entity one, uint32_t columns, uint32_t rows, float falloff, stock::list < skin_vertex >& out, stock::text& why ) {

	skin_data data;
	stock::list < double > points;
	double segments [ SKINS_BONES ] [ 4 ] = { };
	bool any = false;

	out.clear ( );

	if ( !skins_read ( in, one, data, why ) )
		return false;

	bool grid = columns != 0 || rows != 0;

	if ( grid && ( columns < 1 || rows < 1 || columns > SKINS_GRID_MOST || rows > SKINS_GRID_MOST ) ) {

		why = stock::text ( "the grid is 1 to 64 cells each way" );

		return false;

	}

	if ( grid ) {

		data.own = false;
		data.columns = columns;
		data.rows = rows;

	}

	for ( int32_t s = 0; s < SKINS_BONES; s++ ) {

		if ( !data.bones [ s ].valid ( ) )
			continue;

		affine_2d place = bones_place ( in, data.bones [ s ] );

		segments [ s ] [ 0 ] = place.x;
		segments [ s ] [ 1 ] = place.y;
		bones_tip ( in, data.bones [ s ], segments [ s ] [ 2 ], segments [ s ] [ 3 ] );
		any = true;

	}

	if ( !any ) {

		why = stock::text ( "the skin follows no bones; bind it to some first" );

		return false;

	}

	weights_rest_points ( in, one, data, points );

	float power = stock::clamp ( falloff, 1.0f, 16.0f );

	for ( int32_t i = 0; i < points.count ( ) / 2; i++ ) {

		float raw [ SKINS_BONES ] = { };
		skin_vertex made;

		for ( int32_t s = 0; s < SKINS_BONES; s++ ) {

			if ( !data.bones [ s ].valid ( ) )
				continue;

			float distance = bones_distance ( points [ i * 2 ], points [ i * 2 + 1 ], segments [ s ] [ 0 ], segments [ s ] [ 1 ], segments [ s ] [ 2 ], segments [ s ] [ 3 ] );

			raw [ s ] = 1.0f / stock::pow ( distance + WEIGHTS_NEAR, power );

		}

		weights_pack ( raw, made );
		out.push ( made );

	}

	return true;

}

void animation::weights_lean ( skin_vertex& one, int32_t slot, float amount ) {

	float raw [ SKINS_BONES ] = { };
	float others = 0.0f;

	if ( slot < 0 || slot >= SKINS_BONES )
		return;

	weights_unpack ( one, raw );

	for ( int32_t s = 0; s < SKINS_BONES; s++ )
		if ( s != slot )
			others += raw [ s ];

	float wanted = stock::clamp ( raw [ slot ] + amount, 0.0f, 1.0f );

	if ( !( others > 0.0f ) && wanted < 1.0f )
		wanted = raw [ slot ] > 0.0f ? 1.0f : wanted;

	for ( int32_t s = 0; s < SKINS_BONES && others > 0.0f; s++ )
		if ( s != slot )
			raw [ s ] *= ( 1.0f - wanted ) / others;

	raw [ slot ] = wanted;
	weights_pack ( raw, one );

}

void animation::weights_smooth ( stock::list < skin_vertex >& vertices, const stock::list < int32_t >& near, int32_t index, float amount ) {

	float mine [ SKINS_BONES ] = { };
	float shared [ SKINS_BONES ] = { };

	weights_unpack ( vertices [ index ], mine );

	for ( int32_t other : near ) {

		float theirs [ SKINS_BONES ] = { };

		weights_unpack ( vertices [ other ], theirs );

		for ( int32_t s = 0; s < SKINS_BONES; s++ )
			shared [ s ] += theirs [ s ];

	}

	if ( near.empty ( ) )
		return;

	float blend = stock::clamp ( amount, 0.0f, 1.0f );

	for ( int32_t s = 0; s < SKINS_BONES; s++ )
		mine [ s ] += ( shared [ s ] / static_cast < float > ( near.count ( ) ) - mine [ s ] ) * blend;

	weights_pack ( mine, vertices [ index ] );

}

bool animation::weights_stroke ( stock::list < skin_vertex >& vertices, const stock::list < double >& points, const skin_data& data, int32_t slot, double x, double y, double radius, float amount, bool smooth ) {

	bool changed = false;
	stock::list < int32_t > near_by;
	int32_t count = stock::min ( stock::min ( vertices.count ( ), points.count ( ) / 2 ), skins_count ( data ) );

	if ( !( radius > 0.0 ) || count == 0 )
		return false;

	for ( int32_t i = 0; i < count; i++ ) {

		double dx = points [ i * 2 ] - x;
		double dy = points [ i * 2 + 1 ] - y;
		double distance = stock::sqrt ( dx * dx + dy * dy );

		if ( distance > radius )
			continue;

		float near = static_cast < float > ( 1.0 - distance / radius );
		float strength = amount * near * near;
		skin_vertex before = vertices [ i ];

		if ( smooth )
			skins_near ( data, i, near_by );

		if ( smooth )
			weights_smooth ( vertices, near_by, i, strength < 0.0f ? -strength : strength );
		else
			weights_lean ( vertices [ i ], slot, strength );

		for ( int32_t k = 0; k < SKINS_INFLUENCES; k++ )
			changed = changed || before.slots [ k ] != vertices [ i ].slots [ k ] || before.weights [ k ] != vertices [ i ].weights [ k ];

	}

	return changed;

}