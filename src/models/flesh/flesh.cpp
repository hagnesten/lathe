#include "models/flesh/flesh.h"
#include "models/outfits/wearing/wearing.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

uint64_t models::flesh_fits ( const model& of ) {

	uint64_t hash = stock::hash_bytes ( of.indices.data ( ), static_cast < int64_t > ( of.indices.count ( ) ) * 4 );

	for ( const model_bind& bind : of.binds ) {

		hash = stock::hash_bytes ( bind.position, sizeof ( bind.position ), hash );
		hash = stock::hash_bytes ( bind.joints, sizeof ( bind.joints ), hash );
		hash = stock::hash_bytes ( bind.weights, sizeof ( bind.weights ), hash );

	}

	return hash;

}

int32_t models::flesh_values ( int32_t hidden, int32_t shapes ) {

	return hidden * ( FLESH_INPUTS + 1 + shapes );

}

float models::flesh_bend ( float value ) {

	return value / ( 1.0f + stock::abs ( value ) );

}

stock::quaternion models::flesh_turn ( stock::quaternion local, stock::quaternion rest ) {

	stock::quaternion turn = stock::normalize ( local * stock::conjugate ( rest ) );

	return turn.w < 0.0f ? stock::quaternion { -turn.x, -turn.y, -turn.z, -turn.w } : turn;

}

void models::flesh_inputs ( stock::quaternion turn, float wide, float* out ) {

	float size = stock::sqrt ( turn.x * turn.x + turn.y * turn.y + turn.z * turn.z );
	float most = stock::sin ( stock::min ( wide, stock::pi_float ) * 0.5f );
	float scale = size > most ? most / size * 2.0f : 2.0f;

	out [ 0 ] = turn.x * scale;
	out [ 1 ] = turn.y * scale;
	out [ 2 ] = turn.z * scale;

}

void models::flesh_answer ( const float* values, int32_t hidden, int32_t shapes, const float* inputs, float* out ) {

	for ( int32_t s = 0; s < shapes; s++ )
		out [ s ] = 0.0f;

	for ( int32_t h = 0; h < hidden; h++ ) {

		const float* one = values + h * ( FLESH_INPUTS + 1 + shapes );
		float sum = one [ FLESH_INPUTS ];

		for ( int32_t i = 0; i < FLESH_INPUTS; i++ )
			sum += one [ i ] * inputs [ i ];

		float lit = flesh_bend ( sum ) - flesh_bend ( one [ FLESH_INPUTS ] );

		for ( int32_t s = 0; s < shapes; s++ )
			out [ s ] += one [ FLESH_INPUTS + 1 + s ] * lit;

	}

}

int32_t models::flesh_shapes ( const flesh& of ) {

	int32_t count = 0;

	for ( const flesh_region& region : of.regions )
		count += region.shapes.count ( );

	return count;

}

void models::flesh_weights ( const flesh& of, const stock::list < int32_t >& joints, const stock::list < model_node >& nodes, const stock::list < stock::transform >& locals, stock::list < float >& out ) {

	for ( int32_t r = 0; r < of.regions.count ( ); r++ ) {

		const flesh_region& region = of.regions [ r ];
		int32_t joint = r < joints.count ( ) ? joints [ r ] : -1;
		float inputs [ FLESH_INPUTS ] = { };
		float weights [ FLESH_SHAPES_MOST ] = { };

		if ( joint >= 0 && joint < locals.count ( ) ) {

			flesh_inputs ( flesh_turn ( locals [ joint ].rotation, nodes [ joint ].rest.rotation ), region.wide, inputs );
			flesh_answer ( region.values.data ( ), region.hidden, region.shapes.count ( ), inputs, weights );

		}

		for ( int32_t s = 0; s < region.shapes.count ( ); s++ )
			out.push ( weights [ s ] );

	}

}

void models::flesh_joints ( const flesh& of, const stock::list < model_node >& nodes, stock::list < int32_t >& out ) {

	out.clear ( );
	out.fill ( of.regions.count ( ), -1 );

	for ( int32_t r = 0; r < of.regions.count ( ); r++ )
		for ( int32_t n = 0; n < nodes.count ( ) && out [ r ] < 0; n++ )
			if ( nodes [ n ].name == of.regions [ r ].joint )
				out [ r ] = n;

}

void models::flesh_morphs ( const flesh& of, int32_t node, stock::list < model_morph >& out ) {

	int32_t target = 0;

	for ( const flesh_region& region : of.regions ) {

		for ( const flesh_shape& shape : region.shapes ) {

			model_morph made;

			made.node = node;
			made.target = target++;
			made.count = region.points.count ( );
			made.bound = true;
			made.points = region.points;
			made.positions.resize ( shape.moves.count ( ) );
			made.normals.resize ( shape.turns.count ( ) );

			for ( int32_t i = 0; i < shape.moves.count ( ); i++ )
				made.positions [ i ] = static_cast < float > ( shape.moves [ i ] ) * shape.scale;

			for ( int32_t i = 0; i < shape.turns.count ( ); i++ )
				made.normals [ i ] = static_cast < float > ( shape.turns [ i ] ) * shape.turning;

			out.push ( stock::move ( made ) );

		}

	}

}

void models::flesh_write ( const flesh& from, stock::pack_writer& to ) {

	to.u32 ( FLESH_MARK );
	to.u32 ( FLESH_VERSION );
	to.u64 ( from.fits );
	to.varint ( static_cast < uint64_t > ( from.regions.count ( ) ) );

	for ( const flesh_region& region : from.regions ) {

		int32_t before = 0;

		to.varint ( static_cast < uint64_t > ( region.joint.size ( ) ) );
		to.raw ( region.joint.get ( ), region.joint.size ( ) );
		to.varint ( static_cast < uint64_t > ( region.points.count ( ) ) );

		for ( int32_t point : region.points ) {

			to.varint ( static_cast < uint64_t > ( point - before ) );
			before = point;

		}

		to.varint ( static_cast < uint64_t > ( region.shapes.count ( ) ) );
		to.varint ( static_cast < uint64_t > ( region.hidden ) );
		to.f32 ( region.most );
		to.f32 ( region.left );
		to.f32 ( region.wide );

		for ( float value : region.values )
			to.f32 ( value );

		for ( const flesh_shape& shape : region.shapes ) {

			to.f32 ( shape.scale );
			to.f32 ( shape.turning );

			for ( int16_t move : shape.moves )
				to.u16 ( static_cast < uint16_t > ( move ) );

			for ( int16_t turn : shape.turns )
				to.u16 ( static_cast < uint16_t > ( turn ) );

		}

	}

	to.finish ( );

}

bool models::flesh_read ( stock::pack_reader& from, int32_t vertices, flesh& out, stock::text& why ) {

	bool known = from.u32 ( ) == FLESH_MARK && from.u32 ( ) == FLESH_VERSION;

	if ( !known ) {

		why = stock::text ( "it is not a flesh file this version reads" );

		return false;

	}

	out.fits = from.u64 ( );

	uint64_t regions = from.varint ( );

	if ( regions > FLESH_REGIONS_MOST )
		from.failed = true;

	for ( uint64_t r = 0; r < regions && !from.failed; r++ ) {

		flesh_region made;

		if ( !flesh_read_region ( from, vertices, made ) )
			from.failed = true;

		out.regions.push ( stock::move ( made ) );

	}

	if ( !from.failed )
		return true;

	why = stock::text ( "the flesh file is cut short or damaged" );

	return false;

}

bool models::flesh_read_region ( stock::pack_reader& from, int32_t vertices, flesh_region& out ) {

	char name [ 256 ] = { };
	uint64_t letters = from.varint ( );

	if ( letters == 0 || letters >= sizeof ( name ) || !from.raw ( name, static_cast < int32_t > ( letters ) ) )
		return false;

	out.joint = stock::text ( name );

	uint64_t points = from.varint ( );
	uint64_t at = 0;

	if ( points > static_cast < uint64_t > ( vertices ) || points > static_cast < uint64_t > ( from.left_bytes ( ) ) )
		return false;

	for ( uint64_t p = 0; p < points; p++ ) {

		at += from.varint ( );

		if ( from.failed || at >= static_cast < uint64_t > ( vertices ) )
			return false;

		out.points.push ( static_cast < int32_t > ( at ) );

	}

	uint64_t shapes = from.varint ( );
	uint64_t hidden = from.varint ( );

	if ( from.failed || shapes > FLESH_SHAPES_MOST || hidden > FLESH_HIDDEN_MOST )
		return false;

	out.hidden = static_cast < int32_t > ( hidden );
	out.most = from.f32 ( );
	out.left = from.f32 ( );
	out.wide = from.f32 ( );

	if ( !stock::is_finite ( out.most ) || !stock::is_finite ( out.left ) || !( out.wide >= 0.0f ) )
		return false;

	for ( int32_t v = 0; v < flesh_values ( out.hidden, static_cast < int32_t > ( shapes ) ); v++ ) {

		float value = from.f32 ( );

		if ( !stock::is_finite ( value ) )
			return false;

		out.values.push ( value );

	}

	for ( uint64_t s = 0; s < shapes; s++ ) {

		flesh_shape made;

		made.scale = from.f32 ( );
		made.turning = from.f32 ( );

		if ( from.failed || !stock::is_finite ( made.scale ) || !stock::is_finite ( made.turning ) || static_cast < uint64_t > ( from.left_bytes ( ) ) < points * 12 )
			return false;

		for ( uint64_t i = 0; i < points * 3; i++ )
			made.moves.push ( static_cast < int16_t > ( from.u16 ( ) ) );

		for ( uint64_t i = 0; i < points * 3; i++ )
			made.turns.push ( static_cast < int16_t > ( from.u16 ( ) ) );

		out.shapes.push ( stock::move ( made ) );

	}

	return !from.failed;

}

stock::text models::flesh_path ( const stock::text& model ) {

	stock::text bare = outfits_bare ( model );

	return stock::path_join ( stock::path_parent ( bare ), stock::writer ( ).add ( stock::path_stem ( bare ) ).add ( FLESH_ENDING ).take ( ) );

}

bool models::flesh_load ( const uint8_t* bytes, int32_t size, const model& of, flesh& out, stock::text& why ) {

	stock::pack_reader reader ( bytes, size );

	if ( !flesh_read ( reader, of.binds.count ( ), out, why ) )
		return false;

	if ( out.fits == flesh_fits ( of ) )
		return true;

	why = stock::text ( "the model has changed since its flesh was made; make it again" );

	return false;

}