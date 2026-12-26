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

		why = stock::writer ( ).add ( "an animation curve has " ).number ( keys ).add ( " key times and " ).number ( fbx_array_count ( out.values ) ).add ( " values" ).take ( );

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

double models::fbx_curve_datum ( const fbx_document& from, const fbx_curve& curve, int32_t key, int32_t part ) {

	int32_t attr = key >= 0 && key < curve.attrs.count ( ) ? curve.attrs [ key ] : -1;
	double value = attr >= 0 ? fbx_real_at ( from, curve.data, attr * 4 + part ) : 0.0;

	return stock::is_finite ( value ) ? value : 0.0;

}

double models::fbx_curve_share ( const fbx_document& from, const fbx_curve& curve, int32_t key, bool left ) {

	double value = fbx_curve_datum ( from, curve, key, 2 );
	uint32_t bits = value >= 1.0 && value < 4294967296.0 ? static_cast < uint32_t > ( value ) : stock::float_bits ( static_cast < float > ( value ) );
	uint32_t half = left ? bits >> 16 : bits & 0xffff;

	if ( ( fbx_curve_flags ( from, curve, key ) & ( left ? FBX_KEY_HEAVY_LEFT : FBX_KEY_HEAVY_RIGHT ) ) == 0 )
		return 1.0 / 3.0;

	return stock::clamp ( static_cast < double > ( half ) / FBX_KEY_WEIGHT, 0.0001, 1.0 );

}

double models::fbx_curve_tension ( const fbx_document& from, const fbx_curve& curve, int32_t key, bool left ) {

	double tension = fbx_curve_datum ( from, curve, key, 0 );
	double skew = fbx_curve_datum ( from, curve, key, 1 );
	double bias = fbx_curve_datum ( from, curve, key, 2 );
	int32_t before = stock::max ( key - 1, 0 );
	int32_t after = stock::min ( key + 1, curve.keys - 1 );
	double value = fbx_real_at ( from, curve.values, key );
	double early = value - fbx_real_at ( from, curve.values, before );
	double late = fbx_real_at ( from, curve.values, after ) - value;
	double span = static_cast < double > ( fbx_whole_at ( from, curve.times, after ) - fbx_whole_at ( from, curve.times, before ) ) / static_cast < double > ( FBX_TICKS_PER_SECOND );
	double turned = left ? -skew : skew;
	double slope = ( 1.0 - tension ) * ( ( 1.0 + bias ) * ( 1.0 + turned ) * early + ( 1.0 - bias ) * ( 1.0 - turned ) * late );

	if ( before == key || after == key )
		slope = ( 1.0 - tension ) * ( early + late );

	return span > 0.0 && stock::is_finite ( slope ) ? slope / span : 0.0;

}

double models::fbx_curve_bend ( double near, double far, double part ) {

	double back = 1.0 - part;

	return 3.0 * back * back * part * near + 3.0 * back * part * part * far + part * part * part;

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

	double gap = static_cast < double > ( late - early ) / static_cast < double > ( FBX_TICKS_PER_SECOND );
	bool eased = ( flags & FBX_KEY_TENSION ) != 0;
	bool next_eased = ( fbx_curve_flags ( from, curve, high ) & ( FBX_KEY_CUBIC | FBX_KEY_TENSION ) ) == ( FBX_KEY_CUBIC | FBX_KEY_TENSION );
	double leaving = eased ? fbx_curve_tension ( from, curve, low, false ) : fbx_curve_datum ( from, curve, low, 0 );
	double arriving = next_eased || eased ? fbx_curve_tension ( from, curve, high, true ) : fbx_curve_datum ( from, curve, low, 1 );
	double near = eased ? 1.0 / 3.0 : fbx_curve_share ( from, curve, low, false );
	double far = eased ? 1.0 / 3.0 : fbx_curve_share ( from, curve, low, true );

	if ( !eased && ( flags & ( FBX_KEY_HEAVY_LEFT | FBX_KEY_HEAVY_RIGHT ) ) != 0 ) {

		double least = 0.0;
		double most = 1.0;

		for ( int32_t i = 0; i < FBX_KEY_HALVINGS; i++ ) {

			double half = ( least + most ) * 0.5;

			( fbx_curve_bend ( near, 1.0 - far, half ) < s ? least : most ) = half;

		}

		s = ( least + most ) * 0.5;

	}

	double back = 1.0 - s;

	return back * back * back * before + 3.0 * back * back * s * ( before + leaving * gap * near ) + 3.0 * back * s * s * ( after - arriving * gap * far ) + s * s * s * after;

}