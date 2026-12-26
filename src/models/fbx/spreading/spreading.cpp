#include "models/fbx/spreading/spreading.h"
#include "models/fbx/geometry/geometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

bool models::fbx_spread ( fbx_file& file, int32_t object, const fbx_net& net, stock::text& why ) {

	const char* const layers [ 5 ] = { "LayerElementNormal", "LayerElementUV", "LayerElementColor", "LayerElementTangent", "LayerElementBinormal" };
	fbx_document& into = file.document;
	int32_t element = file.objects [ object ].element;
	const stock::list < int64_t > none;
	stock::list < double > uvs;
	stock::list < double > colors;

	int32_t placed = net.under >= 0 && fbx_child ( into, element, layers [ 1 ] ) < 0 ? net.under : element;
	int32_t tinted = net.under >= 0 && fbx_child ( into, element, layers [ 2 ] ) < 0 ? net.under : element;

	if ( !fbx_spread_layer ( file, placed, net, layers [ 1 ], "UV", "UVIndex", 2, uvs, why ) || !fbx_spread_layer ( file, tinted, net, layers [ 2 ], "Colors", "ColorIndex", 4, colors, why ) )
		return false;

	if ( !fbx_spread_skins ( file, object, net, why ) || !fbx_spread_shapes ( file, object, net, why ) )
		return false;

	for ( int32_t i = 0; uvs.count ( ) < net.spots.count ( ) * 2; i++ ) {

		uvs.push ( ( net.spots [ i ].u - net.sides [ 0 ].first ) / ( net.sides [ 0 ].last - net.sides [ 0 ].first ) );
		uvs.push ( ( net.spots [ i ].v - net.sides [ 1 ].first ) / ( net.sides [ 1 ].last - net.sides [ 1 ].first ) );

	}

	for ( const char* name : layers )
		fbx_spread_hide ( into, element, name );

	bool fine = fbx_surface_list ( into, element, "Vertices", net.places, none );

	fine = fine && fbx_surface_list ( into, element, "PolygonVertexIndex", stock::list < double > ( ), net.corners );
	fine = fine && fbx_surface_layer ( into, element, layers [ 0 ], "Normals", "ByVertice", net.normals, none );
	fine = fine && fbx_surface_layer ( into, element, layers [ 1 ], "UV", "ByVertice", uvs, none );
	fine = fine && ( colors.empty ( ) || fbx_surface_layer ( into, element, layers [ 2 ], "Colors", "ByVertice", colors, none ) );

	if ( !fine )
		why = stock::text ( "it splits into more points than Lathe takes" );

	return fine;

}

bool models::fbx_spread_values ( fbx_file& file, const fbx_net& net, const stock::list < double >& given, int32_t width, stock::list < double >& out, stock::text& why ) {

	const fbx_surface_side& wide = net.sides [ 0 ];
	const fbx_surface_side& tall = net.sides [ 1 ];

	file.work += given.count ( ) + static_cast < int64_t > ( net.spots.count ( ) ) * wide.order * tall.order;

	if ( file.work > FBX_SPREAD_WORK_MOST ) {

		why = stock::text ( "it splits into more points than Lathe takes" );

		return false;

	}

	for ( const form_spot& spot : net.spots ) {

		fbx_surface_blend across;
		fbx_surface_blend along;
		double sums [ FBX_SPREAD_WIDEST ] = { };
		double whole = 0.0;

		fbx_surface_blend_at ( wide, spot.u, across );
		fbx_surface_blend_at ( tall, spot.v, along );

		for ( int32_t y = 0; y < tall.order; y++ ) {

			for ( int32_t x = 0; x < wide.order; x++ ) {

				int32_t at = ( along.first + y ) % tall.held * wide.held + ( across.first + x ) % wide.held;
				double share = along.value [ y ] * across.value [ x ] * fbx_real_at ( file.document, &net.points, at * 4 + 3 );

				whole += share;

				for ( int32_t k = 0; k < width; k++ )
					sums [ k ] += share * given [ at * width + k ];

			}

		}

		for ( int32_t k = 0; k < width; k++ )
			out.push ( whole != 0.0 ? sums [ k ] / whole : 0.0 );

	}

	return true;

}

bool models::fbx_spread_layer ( fbx_file& file, int32_t element, const fbx_net& net, const char* name, const char* data, const char* index, int32_t width, stock::list < double >& out, stock::text& why ) {

	const fbx_document& from = file.document;
	int32_t held = net.points.count / 4;
	stock::list < double > given;
	fbx_layer layer;

	fbx_layer_read ( from, element, name, data, index, width, layer );

	if ( !layer.data || layer.mapping != FBX_MAP_POINT || !fbx_layer_check ( from, layer, 0, held, 0 ) )
		return true;

	for ( int32_t i = 0; i < held; i++ ) {

		int32_t item = fbx_layer_item ( from, layer, 0, i, 0 );

		for ( int32_t k = 0; k < width; k++ )
			given.push ( item >= 0 ? fbx_real_at ( from, layer.data, item * width + k ) : 0.0 );

	}

	return fbx_spread_values ( file, net, given, width, out, why );

}

bool models::fbx_spread_given ( const fbx_file& file, int32_t element, const fbx_net& net, const char* data, int32_t width, stock::list < double >& out, stock::text& why ) {

	const fbx_document& from = file.document;
	const fbx_value* indexes = fbx_array_of ( from, element, "Indexes" );
	const fbx_value* values = fbx_array_of ( from, element, data );
	int32_t held = net.points.count / 4;
	int32_t count = fbx_array_count ( indexes );

	if ( fbx_array_count ( values ) < static_cast < int64_t > ( count ) * width ) {

		why = stock::writer ( ).number ( count ).add ( " of its points are named with " ).number ( fbx_array_count ( values ) ).add ( " numbers" ).take ( );

		return false;

	}

	out.fill ( held * width, 0.0 );

	for ( int32_t i = 0; i < count; i++ ) {

		int64_t point = fbx_whole_at ( from, indexes, i );

		if ( point < 0 || point >= held ) {

			why = stock::writer ( ).add ( "point " ).number ( point ).add ( " of " ).number ( held ).add ( " is named" ).take ( );

			return false;

		}

		for ( int32_t k = 0; k < width; k++ ) {

			double value = fbx_real_at ( from, values, i * width + k );

			out [ static_cast < int32_t > ( point ) * width + k ] = stock::is_finite ( value ) ? value : 0.0;

		}

	}

	return true;

}

bool models::fbx_spread_skins ( fbx_file& file, int32_t object, const fbx_net& net, stock::text& why ) {

	int32_t skin = fbx_down ( file, object, fbx_class::SKIN );

	for ( int32_t at = skin >= 0 ? file.objects [ skin ].first_down : -1; at >= 0; at = file.links [ at ].next_down ) {

		int32_t cluster = file.links [ at ].child;
		int32_t element = file.objects [ cluster ].element;
		stock::list < double > given;
		stock::list < double > spread;
		stock::list < double > weights;
		stock::list < int64_t > points;

		if ( file.objects [ cluster ].kind != fbx_class::CLUSTER || !fbx_array_of ( file.document, element, "Indexes" ) )
			continue;

		if ( !fbx_spread_given ( file, element, net, "Weights", 1, given, why ) || !fbx_spread_values ( file, net, given, 1, spread, why ) )
			return false;

		for ( int32_t i = 0; i < spread.count ( ); i++ )
			if ( spread [ i ] > 0.0 ) {

				points.push ( i );
				weights.push ( spread [ i ] );

			}

		if ( !fbx_spread_put ( file, element, "Indexes", stock::list < double > ( ), points, why ) || !fbx_spread_put ( file, element, "Weights", weights, stock::list < int64_t > ( ), why ) )
			return false;

	}

	return true;

}

bool models::fbx_spread_shapes ( fbx_file& file, int32_t object, const fbx_net& net, stock::text& why ) {

	for ( int32_t at = file.objects [ object ].first_down; at >= 0; at = file.links [ at ].next_down ) {

		int32_t blend = file.links [ at ].child;

		for ( int32_t down = file.objects [ blend ].kind == fbx_class::BLEND ? file.objects [ blend ].first_down : -1; down >= 0; down = file.links [ down ].next_down ) {

			int32_t channel = file.links [ down ].child;

			for ( int32_t last = file.objects [ channel ].kind == fbx_class::CHANNEL ? file.objects [ channel ].first_down : -1; last >= 0; last = file.links [ last ].next_down ) {

				int32_t shape = file.links [ last ].child;

				if ( file.objects [ shape ].kind == fbx_class::SHAPE && !fbx_spread_shape ( file, file.objects [ shape ].element, net, why ) )
					return false;

			}

		}

	}

	return true;

}

bool models::fbx_spread_shape ( fbx_file& file, int32_t element, const fbx_net& net, stock::text& why ) {

	fbx_document& into = file.document;
	const stock::list < int64_t > none;
	stock::list < double > given;
	stock::list < double > spread;
	stock::list < double > moves;
	stock::list < double > turns;
	stock::list < double > shaped;
	stock::list < int64_t > points;

	if ( !fbx_spread_given ( file, element, net, "Vertices", 3, given, why ) || !fbx_spread_values ( file, net, given, 3, spread, why ) )
		return false;

	for ( int32_t i = 0; i < net.points.count; i++ )
		shaped.push ( fbx_real_at ( into, &net.points, i ) + ( i % 4 < 3 ? given [ i / 4 * 3 + i % 4 ] : 0.0 ) );

	if ( !fbx_spread_put ( file, element, "Points", shaped, none, why ) )
		return false;

	fbx_value moved = *fbx_array_of ( into, element, "Points" );

	for ( int32_t i = 0; i < net.spots.count ( ); i++ ) {

		double normal [ 3 ] = { 0.0, 0.0, 0.0 };
		fbx_surface_spot spot;

		fbx_surface_faces ( into, moved, net.sides, net.spots [ i ], spot, normal );
		points.push ( i );

		for ( int32_t k = 0; k < 3; k++ ) {

			moves.push ( spread [ i * 3 + k ] );
			turns.push ( ( net.flips ? -normal [ k ] : normal [ k ] ) - net.normals [ i * 3 + k ] );

		}

	}

	return fbx_spread_put ( file, element, "Indexes", stock::list < double > ( ), points, why ) && fbx_spread_put ( file, element, "Vertices", moves, none, why ) && fbx_spread_put ( file, element, "Normals", turns, none, why );

}

bool models::fbx_spread_put ( fbx_file& file, int32_t element, const char* name, const stock::list < double >& reals, const stock::list < int64_t >& wholes, stock::text& why ) {

	fbx_spread_hide ( file.document, element, name );

	if ( fbx_surface_list ( file.document, element, name, reals, wholes ) )
		return true;

	why = stock::text ( "it splits into more points than Lathe takes" );

	return false;

}

void models::fbx_spread_hide ( fbx_document& into, int32_t element, const char* name ) {

	for ( int32_t at = fbx_child ( into, element, name ); at >= 0; at = fbx_child ( into, element, name ) )
		into.elements [ at ].name_size = 0;

}