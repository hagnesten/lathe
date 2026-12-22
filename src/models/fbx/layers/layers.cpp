#include "models/fbx/layers/layers.h"
#include "models/fbx/nodes/nodes.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/quaternions/quaternions.h"
#include "stock/math/scalar/scalar.h"

bool models::fbx_layers ( const fbx_file& file, int32_t stack, stock::list < fbx_motion_layer >& out, stock::text& why ) {

	bool alone = false;

	out.clear ( );

	for ( int32_t at = file.objects [ stack ].first_down; at >= 0; at = file.links [ at ].next_down )
		alone = alone || ( file.objects [ file.links [ at ].child ].kind == fbx_class::LAYER && fbx_object_whole ( file, file.links [ at ].child, "Solo", 0 ) != 0 );

	for ( int32_t at = file.objects [ stack ].first_down; at >= 0; at = file.links [ at ].next_down ) {

		int32_t object = file.links [ at ].child;
		fbx_motion_layer made;

		if ( file.objects [ object ].kind != fbx_class::LAYER || fbx_object_whole ( file, object, "Mute", 0 ) != 0 || ( alone && fbx_object_whole ( file, object, "Solo", 0 ) == 0 ) )
			continue;

		if ( out.count ( ) >= FBX_LAYERS_MOST ) {

			why = stock::text ( "an animation stack has more layers than Lathe takes" );

			return false;

		}

		made.object = object;
		made.added = !out.empty ( ) && fbx_object_whole ( file, object, "BlendMode", 0 ) == 0;
		made.turns_by_angle = fbx_object_whole ( file, object, "RotationAccumulationMode", 0 ) == 1;
		made.sizes_by_sum = fbx_object_whole ( file, object, "ScaleAccumulationMode", 0 ) == 1;
		made.weight = stock::clamp ( fbx_object_real ( file, object, "Weight", FBX_LAYER_FULL ) / FBX_LAYER_FULL, 0.0, 1.0 );

		if ( !fbx_layer_fade ( file, made, why ) )
			return false;

		out.push ( stock::move ( made ) );

	}

	return true;

}

bool models::fbx_layer_fade ( const fbx_file& file, fbx_motion_layer& layer, stock::text& why ) {

	for ( int32_t at = file.objects [ layer.object ].first_down; at >= 0; at = file.links [ at ].next_down ) {

		int32_t holder = file.links [ at ].child;

		if ( file.objects [ holder ].kind != fbx_class::CURVE_NODE || !fbx_link_named ( file, at, "Weight" ) )
			continue;

		for ( int32_t down = file.objects [ holder ].first_down; down >= 0; down = file.links [ down ].next_down ) {

			int32_t curve = file.links [ down ].child;

			if ( file.objects [ curve ].kind != fbx_class::CURVE || !fbx_link_named ( file, down, "d|Weight" ) )
				continue;

			if ( !fbx_curve_load ( file, curve, layer.fade, why ) )
				return false;

			layer.fading = layer.fade.keys > 0;

		}

	}

	return true;

}

double models::fbx_layer_weight ( const fbx_document& from, const fbx_motion_layer& layer, int64_t time ) {

	double percent = layer.fading ? fbx_curve_value ( from, layer.fade, time ) : 0.0;

	return layer.fading && stock::is_finite ( percent ) ? stock::clamp ( percent / FBX_LAYER_FULL, 0.0, 1.0 ) : layer.weight;

}

double models::fbx_layer_mix ( const fbx_motion_layer& layer, double weight, double under, double over ) {

	if ( layer.added )
		return under + over * weight;

	return weight == 1.0 ? over : under + ( over - under ) * weight;

}

double models::fbx_layer_mix_size ( const fbx_motion_layer& layer, double weight, double under, double over ) {

	if ( layer.sizes_by_sum || ( !layer.added && ( weight == 1.0 || under <= 0.0 || over <= 0.0 ) ) )
		return fbx_layer_mix ( layer, weight, under, over );

	if ( layer.added )
		return over > 0.0 ? under * stock::pow ( over, weight ) : under * ( 1.0 + ( over - 1.0 ) * weight );

	return stock::pow ( under, 1.0 - weight ) * stock::pow ( over, weight );

}

void models::fbx_layer_mix_turn ( const fbx_motion_layer& layer, double weight, int32_t order, const double* over, double* turn ) {

	if ( layer.turns_by_angle || ( !layer.added && weight == 1.0 ) ) {

		for ( int32_t k = 0; k < 3; k++ )
			turn [ k ] = fbx_layer_mix ( layer, weight, turn [ k ], over [ k ] );

		return;

	}

	stock::quaternion under = stock::from_matrix ( stock::upper ( fbx_euler ( turn, order ) ) );
	stock::quaternion above = stock::from_matrix ( stock::upper ( fbx_euler ( over, order ) ) );
	float share = static_cast < float > ( weight );
	stock::quaternion mixed = layer.added ? under * stock::slerp ( stock::quaternion ( ), above, share ) : stock::slerp ( under, above, share );

	fbx_degrees ( stock::rotation ( mixed ), order, turn );

}

void models::fbx_degrees ( const stock::matrix4& turn, int32_t order, double* out ) {

	const int32_t orders [ 6 ] [ 3 ] = { { 0, 1, 2 }, { 0, 2, 1 }, { 1, 2, 0 }, { 1, 0, 2 }, { 2, 0, 1 }, { 2, 1, 0 } };
	int32_t pick = order >= 0 && order < 6 ? order : 0;
	int32_t first = orders [ pick ] [ 0 ];
	int32_t second = orders [ pick ] [ 1 ];
	int32_t third = orders [ pick ] [ 2 ];
	double sign = second == ( first + 1 ) % 3 ? 1.0 : -1.0;
	double cells [ 3 ] [ 3 ] = { };

	for ( int32_t c = 0; c < 3; c++ ) {

		cells [ 0 ] [ c ] = turn.columns [ c ].x;
		cells [ 1 ] [ c ] = turn.columns [ c ].y;
		cells [ 2 ] [ c ] = turn.columns [ c ].z;

	}

	double flat = stock::sqrt ( cells [ first ] [ first ] * cells [ first ] [ first ] + cells [ second ] [ first ] * cells [ second ] [ first ] );

	out [ second ] = stock::atan2 ( -sign * cells [ third ] [ first ], flat ) / stock::radians_per_degree;

	if ( flat > FBX_LAYER_POLE ) {

		out [ first ] = stock::atan2 ( sign * cells [ third ] [ second ], cells [ third ] [ third ] ) / stock::radians_per_degree;
		out [ third ] = stock::atan2 ( sign * cells [ second ] [ first ], cells [ first ] [ first ] ) / stock::radians_per_degree;

		return;

	}

	out [ first ] = stock::atan2 ( -sign * cells [ second ] [ third ], cells [ second ] [ second ] ) / stock::radians_per_degree;
	out [ third ] = 0.0;

}