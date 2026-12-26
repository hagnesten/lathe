#include "models/fbx/hiding/hiding.h"
#include "models/fbx/curves/curves.h"
#include "models/fbx/skins/skins.h"
#include "stock/strings/writer/writer.h"

bool models::fbx_hide ( fbx_file& file, model& out, stock::text& why ) {

	stock::list < uint8_t > shut;
	int32_t blinking = 0;
	int32_t levels = 0;
	int32_t twisting = 0;
	int32_t patches = 0;

	file.hidden.fill ( out.nodes.count ( ), 0 );

	for ( int32_t object : file.models )
		levels += fbx_levels_is ( file, object ) ? fbx_levels_hide ( file, object ) : 0;

	shut = file.hidden;

	for ( int32_t n = 0; n < out.nodes.count ( ); n++ ) {

		fbx_showing shown;

		if ( !fbx_showing_read ( file, file.models [ n ], shown, why ) )
			return false;

		bool seen = fbx_object_real ( file, file.models [ n ], "Visibility", 1.0 ) > 0.0;

		blinking += shown.ever && shown.gone ? 1 : 0;
		shut [ n ] = shut [ n ] || ( !seen && !shown.ever ) ? 1 : 0;

	}

	for ( int32_t n = 0; n < out.nodes.count ( ); n++ ) {

		bool gone = shut [ n ] || fbx_object_whole ( file, file.models [ n ], "Show", 1 ) == 0;
		bool follows = true;
		int32_t depth = 0;

		for ( int32_t at = n; at >= 0 && !gone && depth < MODEL_DEPTH_MOST; depth++ ) {

			int32_t up = out.nodes [ at ].parent;

			follows = follows && fbx_object_whole ( file, file.models [ at ], "Visibility Inheritance", 1 ) != 0;
			gone = up >= 0 && ( file.hidden [ up ] == 1 || ( follows && shut [ up ] ) );
			at = up;

		}

		if ( gone && !file.hidden [ n ] )
			file.hidden [ n ] = 2;

	}

	for ( int32_t o = 0; o < file.objects.count ( ); o++ ) {

		twisting += file.objects [ o ].kind == fbx_class::SKIN && fbx_skin_twists ( file, o ) ? 1 : 0;
		patches += file.objects [ o ].kind == fbx_class::PATCH ? 1 : 0;

	}

	fbx_remark ( out, patches, " patch surface left out because Lathe does not read that kind", " patch surfaces left out because Lathe does not read that kind" );
	fbx_remark ( out, twisting, " skin bent by blending matrices though the file asks for dual quaternions", " skins bent by blending matrices though the file asks for dual quaternions" );
	fbx_remark ( out, blinking, " node is shown all the time though the file hides it for a while", " nodes are shown all the time though the file hides them for a while" );
	fbx_remark ( out, levels, " coarser detail level left out", " coarser detail levels left out" );

	return true;

}

bool models::fbx_showing_read ( const fbx_file& file, int32_t object, fbx_showing& out, stock::text& why ) {

	for ( int32_t at = file.objects [ object ].first_down; at >= 0; at = file.links [ at ].next_down ) {

		int32_t holder = file.links [ at ].child;

		if ( file.objects [ holder ].kind != fbx_class::CURVE_NODE || !fbx_link_named ( file, at, "Visibility" ) )
			continue;

		for ( int32_t down = file.objects [ holder ].first_down; down >= 0; down = file.links [ down ].next_down ) {

			fbx_curve curve;

			if ( file.objects [ file.links [ down ].child ].kind != fbx_class::CURVE )
				continue;

			if ( !fbx_curve_load ( file, file.links [ down ].child, curve, why ) )
				return false;

			for ( int32_t k = 0; k < curve.keys; k++ ) {

				bool seen = fbx_real_at ( file.document, curve.values, k ) > 0.0;

				out.ever = out.ever || seen;
				out.gone = out.gone || !seen;

			}

		}

	}

	return true;

}

bool models::fbx_levels_is ( const fbx_file& file, int32_t object ) {

	return fbx_object_subclass ( file, object, "LodGroup" ) || fbx_object_subclass ( file, object, "LODGroup" ) || fbx_down ( file, object, fbx_class::LEVELS ) >= 0;

}

int32_t models::fbx_levels_hide ( fbx_file& file, int32_t object ) {

	int32_t met = 0;

	for ( int32_t at = file.objects [ object ].first_down; at >= 0; at = file.links [ at ].next_down ) {

		const fbx_object& child = file.objects [ file.links [ at ].child ];

		if ( child.kind != fbx_class::MODEL || file.links [ at ].element >= 0 )
			continue;

		if ( met++ > 0 )
			file.hidden [ child.node ] = 1;

	}

	return met > 0 ? met - 1 : 0;

}

void models::fbx_remark ( model& out, int32_t count, const char* one, const char* many ) {

	if ( count > 0 )
		out.remark = stock::writer ( ).add ( out.remark ).add ( out.remark.empty ( ) ? "" : "; " ).number ( count ).add ( count == 1 ? one : many ).take ( );

}