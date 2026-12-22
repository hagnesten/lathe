#include "models/fbx/curves/curves.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/writer/writer.h"

void models::fbx_range_add ( const fbx_document& from, const fbx_curve& curve, fbx_range& range ) {

	int64_t early = fbx_whole_at ( from, curve.times, 0 );
	int64_t late = fbx_whole_at ( from, curve.times, curve.keys - 1 );

	range.first = range.keyed ? stock::min ( range.first, early ) : early;
	range.last = range.keyed ? stock::max ( range.last, late ) : late;
	range.keyed = true;

}

bool models::fbx_curve_load ( const fbx_file& file, int32_t curve, fbx_curve& out, stock::text& why ) {

	const fbx_document& from = file.document;
	int32_t element = file.objects [ curve ].element;
	const fbx_value* refs = fbx_array_of ( from, element, "KeyAttrRefCount" );

	out = fbx_curve ( );
	out.times = fbx_array_of ( from, element, "KeyTime" );
	out.values = fbx_array_of ( from, element, "KeyValueFloat" );
	out.flags = fbx_array_of ( from, element, "KeyAttrFlags" );
	out.data = fbx_array_of ( from, element, "KeyAttrDataFloat" );

	int32_t keys = fbx_array_count ( out.times );
	int32_t attrs = fbx_array_count ( refs );

	if ( keys != fbx_array_count ( out.values ) ) {

		why = stock::text ( stock::writer ( ).add ( "an animation curve has " ).number ( keys ).add ( " key times and " ).number ( fbx_array_count ( out.values ) ).add ( " values" ).get ( ) );

		return false;

	}

	int32_t attr = 0;
	int64_t used = 0;

	for ( int32_t k = 0; k < keys; k++ ) {

		if ( k > 0 && fbx_whole_at ( from, out.times, k ) < fbx_whole_at ( from, out.times, k - 1 ) ) {

			why = stock::text ( "an animation curve's keys go back in time" );

			return false;

		}

		while ( attr < attrs && used >= fbx_whole_at ( from, refs, attr ) ) {

			attr++;
			used = 0;

		}

		out.attrs.push ( attr < attrs ? attr : ( fbx_array_count ( out.flags ) > 0 ? fbx_array_count ( out.flags ) - 1 : -1 ) );
		used++;

		int32_t flags = fbx_curve_flags ( from, out, k );

		out.cubic = out.cubic || ( flags & FBX_KEY_CUBIC ) != 0;
		out.stepped = out.stepped && ( k == keys - 1 || ( flags & FBX_KEY_CONSTANT ) != 0 );

	}

	out.keys = keys;

	return true;

}

int32_t models::fbx_curve_flags ( const fbx_document& from, const fbx_curve& curve, int32_t key ) {

	int32_t attr = key >= 0 && key < curve.attrs.count ( ) ? curve.attrs [ key ] : -1;

	return attr >= 0 && attr < fbx_array_count ( curve.flags ) ? static_cast < int32_t > ( fbx_whole_at ( from, curve.flags, attr ) ) : FBX_KEY_LINEAR;

}

double models::fbx_curve_value ( const fbx_document& from, const fbx_curve& curve, int64_t time ) {

	int32_t keys = curve.keys;

	if ( keys == 0 )
		return 0.0;

	if ( keys == 1 || time <= fbx_whole_at ( from, curve.times, 0 ) )
		return fbx_real_at ( from, curve.values, 0 );

	if ( time >= fbx_whole_at ( from, curve.times, keys - 1 ) )
		return fbx_real_at ( from, curve.values, keys - 1 );

	int32_t low = 0;
	int32_t high = keys - 1;

	while ( high - low > 1 ) {

		int32_t half = low + ( high - low ) / 2;

		if ( fbx_whole_at ( from, curve.times, half ) <= time )
			low = half;
		else
			high = half;

	}

	int64_t early = fbx_whole_at ( from, curve.times, low );
	int64_t late = fbx_whole_at ( from, curve.times, high );
	double before = fbx_real_at ( from, curve.values, low );
	double after = fbx_real_at ( from, curve.values, high );
	int32_t flags = fbx_curve_flags ( from, curve, low );

	if ( ( flags & FBX_KEY_CONSTANT ) != 0 )
		return ( flags & FBX_KEY_NEXT ) != 0 ? after : before;

	if ( late <= early )
		return after;

	double s = static_cast < double > ( time - early ) / static_cast < double > ( late - early );

	if ( ( flags & FBX_KEY_CUBIC ) == 0 )
		return before + ( after - before ) * s;

	int32_t attr = curve.attrs [ low ];
	double gap = static_cast < double > ( late - early ) / static_cast < double > ( FBX_TICKS_PER_SECOND );
	double leaving = attr >= 0 ? fbx_real_at ( from, curve.data, attr * 4 ) : 0.0;
	double arriving = attr >= 0 ? fbx_real_at ( from, curve.data, attr * 4 + 1 ) : 0.0;
	double s2 = s * s;
	double s3 = s2 * s;

	leaving = stock::is_finite ( leaving ) ? leaving : 0.0;
	arriving = stock::is_finite ( arriving ) ? arriving : 0.0;

	return ( 2.0 * s3 - 3.0 * s2 + 1.0 ) * before + ( s3 - 2.0 * s2 + s ) * gap * leaving + ( -2.0 * s3 + 3.0 * s2 ) * after + ( s3 - s2 ) * gap * arriving;

}