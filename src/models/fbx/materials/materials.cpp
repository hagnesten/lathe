#include "models/fbx/materials/materials.h"
#include "models/fbx/attributes/attributes.h"
#include "models/fbx/modern/modern.h"
#include "content/packs/mounting/mounting.h"
#include "stock/codecs/base64/base64.h"
#include "stock/math/scalar/scalar.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

float models::fbx_unit ( double value ) {

	return value > 0.0 ? ( value < 1.0 ? static_cast < float > ( value ) : 1.0f ) : 0.0f;

}

void models::fbx_look_read ( fbx_file& file, int32_t material, model& made, fbx_look& out ) {

	double diffuse [ 3 ] = { 1.0, 1.0, 1.0 };
	double glowing [ 3 ] = { 0.0, 0.0, 0.0 };
	double mirror [ 3 ] = { 0.0, 0.0, 0.0 };
	double clear [ 3 ] = { 1.0, 1.0, 1.0 };

	out = fbx_look ( );
	out.name = fbx_object_name ( file, material );

	if ( !fbx_object_vector ( file, material, "DiffuseColor", diffuse, false ) )
		fbx_object_vector ( file, material, "Diffuse", diffuse, true );

	double lit = fbx_object_real ( file, material, "DiffuseFactor", 1.0 );

	for ( int32_t k = 0; k < 3; k++ )
		out.color [ k ] = fbx_unit ( diffuse [ k ] * lit );

	int32_t opacity = fbx_object_property ( file, material, "Opacity", true );

	if ( opacity >= 0 ) {

		out.color [ 3 ] = fbx_unit ( fbx_real_of ( file.document, opacity, 4, 1.0 ) );

	} else {

		double transparency = fbx_object_real ( file, material, "TransparencyFactor", 0.0 );

		if ( fbx_object_vector ( file, material, "TransparentColor", clear, true ) )
			transparency *= ( clear [ 0 ] + clear [ 1 ] + clear [ 2 ] ) / 3.0;

		out.color [ 3 ] = fbx_unit ( 1.0 - transparency );

	}

	if ( !fbx_object_vector ( file, material, "EmissiveColor", glowing, true ) && !fbx_object_vector ( file, material, "Emissive", glowing, true ) )
		fbx_object_vector ( file, material, "EmissiveColor", glowing, false );

	double glow_factor = fbx_object_real ( file, material, "EmissiveFactor", 1.0 );

	for ( int32_t k = 0; k < 3; k++ )
		out.glow [ k ] = static_cast < float > ( stock::max ( glowing [ k ] * glow_factor, 0.0 ) );

	int32_t shine = fbx_object_property ( file, material, "ShininessExponent", false );

	if ( shine < 0 )
		shine = fbx_object_property ( file, material, "Shininess", false );

	if ( shine >= 0 ) {

		double power = stock::max ( fbx_real_of ( file.document, shine, 4, 20.0 ), 0.0 );

		out.rough = fbx_unit ( 1.0 - stock::sqrt ( stock::is_finite ( power ) ? power : 0.0 ) / 10.0 );

	} else {

		out.rough = 1.0f;

	}

	fbx_object_vector ( file, material, "ReflectionColor", mirror, false );

	if ( stock::max ( mirror [ 0 ], stock::max ( mirror [ 1 ], mirror [ 2 ] ) ) > 0.0 )
		out.metal = fbx_unit ( fbx_object_real ( file, material, "ReflectionFactor", 0.0 ) );

	int32_t base = fbx_texture_for ( file, material, "DiffuseColor" );
	int32_t bumpy = fbx_texture_for ( file, material, "NormalMap" );
	int32_t glow_map = fbx_texture_for ( file, material, "EmissiveColor" );

	if ( base < 0 )
		base = fbx_texture_for ( file, material, "Diffuse" );

	if ( bumpy < 0 )
		bumpy = fbx_texture_for ( file, material, "Bump" );

	if ( glow_map < 0 )
		glow_map = fbx_texture_for ( file, material, "EmissiveFactor" );

	out.image = fbx_image ( file, base, made );
	out.bumps = fbx_image ( file, bumpy, made );
	out.glow_image = fbx_image ( file, glow_map, made );

	if ( out.bumps >= 0 ) {

		double bump = fbx_object_real ( file, material, "BumpFactor", 1.0 );

		out.bump_scale = bump > 0.0 ? static_cast < float > ( bump ) : 1.0f;

	}

	if ( out.image >= 0 )
		out.color [ 0 ] = out.color [ 1 ] = out.color [ 2 ] = fbx_unit ( lit );

	if ( out.glow_image >= 0 )
		out.glow [ 0 ] = out.glow [ 1 ] = out.glow [ 2 ] = static_cast < float > ( stock::max ( glow_factor, 0.0 ) );

	fbx_modern_read ( file, material, fbx_in_watts ( file ), made, out );

}

void models::fbx_look_apply ( const fbx_look& look, model_part& part ) {

	part.material = look.name;
	part.metal = look.metal;
	part.rough = look.rough;
	part.bump_scale = look.bump_scale;
	part.image = look.image;
	part.bumps = look.bumps;
	part.glow_image = look.glow_image;
	part.finish = look.finish;
	part.shade_image = look.shade_image;
	part.cutout = look.cutout;

	for ( int32_t k = 0; k < 4; k++ )
		part.color [ k ] = look.color [ k ];

	for ( int32_t k = 0; k < 3; k++ )
		part.glow [ k ] = look.glow [ k ];

}

int32_t models::fbx_texture_for ( const fbx_file& file, int32_t material, const char* slot ) {

	int32_t found = fbx_down_named ( file, material, fbx_class::TEXTURE, slot );

	return found >= 0 ? found : fbx_down ( file, fbx_down_named ( file, material, fbx_class::LAYERED, slot ), fbx_class::TEXTURE );

}

int32_t models::fbx_image ( fbx_file& file, int32_t texture, model& made ) {

	if ( texture < 0 || texture >= file.objects.count ( ) )
		return -1;

	if ( file.objects [ texture ].image != -2 )
		return file.objects [ texture ].image;

	int32_t video = fbx_down ( file, texture, fbx_class::VIDEO );
	model_image found;
	stock::text relative;
	stock::text path;

	file.objects [ texture ].image = -1;

	if ( video >= 0 && file.objects [ video ].image != -2 ) {

		file.objects [ texture ].image = file.objects [ video ].image;

		return file.objects [ texture ].image;

	}

	if ( video >= 0 && fbx_embedded ( file, video, found.bytes ) ) {

		stock::text named;

		fbx_file_names ( file, video, relative, named );
		found.name = !relative.empty ( ) ? relative : !named.empty ( ) ? stock::path_name ( named ) : fbx_object_name ( file, video );

	} else if ( fbx_texture_place ( file, texture, false, relative, path ) ) {

		for ( int32_t i = 0; i < made.images.count ( ); i++ ) {

			if ( made.images [ i ].name == relative ) {

				file.objects [ texture ].image = i;

				if ( video >= 0 )
					file.objects [ video ].image = i;

				return i;

			}

		}

		if ( !fbx_bytes_read ( path, found.bytes ) )
			found.bytes.clear ( );

		found.name = relative;

	}

	if ( found.bytes.empty ( ) ) {

		if ( video >= 0 )
			file.objects [ video ].image = -1;

		return -1;

	}

	int32_t index = made.images.count ( );

	found.source = index;
	made.images.push ( stock::move ( found ) );
	file.objects [ texture ].image = index;

	if ( video >= 0 )
		file.objects [ video ].image = index;

	return index;

}

bool models::fbx_embedded ( const fbx_file& file, int32_t video, stock::list < uint8_t >& out ) {

	const fbx_document& from = file.document;
	int32_t content = fbx_child ( from, file.objects [ video ].element, "Content" );
	const fbx_value* first = fbx_value_of ( from, content, 0 );

	out.clear ( );

	if ( !first )
		return false;

	if ( first->kind == fbx_kind::BYTES ) {

		out.add ( from.letters.data ( ) + first->from, first->count );

		return !out.empty ( );

	}

	stock::writer joined;

	for ( int32_t k = 0; k < from.elements [ content ].value_count; k++ ) {

		const fbx_value* piece = fbx_value_of ( from, content, k );

		if ( piece && piece->kind == fbx_kind::TEXT )
			joined.add ( reinterpret_cast < const char* > ( from.letters.data ( ) + piece->from ), piece->count );

	}

	if ( joined.empty ( ) || !stock::base64_read ( joined.get ( ), joined.size ( ), out ) ) {

		out.clear ( );

		return false;

	}

	return !out.empty ( );

}

void models::fbx_file_names ( const fbx_file& file, int32_t object, stock::text& relative, stock::text& named ) {

	const fbx_document& from = file.document;
	int32_t element = file.objects [ object ].element;
	int32_t full = fbx_child ( from, element, "FileName" );

	if ( full < 0 )
		full = fbx_child ( from, element, "Filename" );

	relative = fbx_slashes ( fbx_text_of ( from, fbx_child ( from, element, "RelativeFilename" ), 0 ) );
	named = fbx_slashes ( fbx_text_of ( from, full, 0 ) );

	if ( named.empty ( ) )
		named = fbx_slashes ( fbx_text_of ( from, fbx_property_in ( from, fbx_child ( from, element, "Properties70" ), "Path" ), 4 ) );

}

stock::text models::fbx_slashes ( const stock::text& path ) {

	stock::writer made;

	for ( int32_t i = 0; i < path.size ( ); i++ )
		made.letter ( path [ i ] == '\\' ? '/' : path [ i ] );

	return made.take ( );

}

bool models::fbx_texture_place ( const fbx_file& file, int32_t texture, bool inside, stock::text& relative, stock::text& path ) {

	int32_t video = fbx_down ( file, texture, fbx_class::VIDEO );
	stock::text names [ 4 ];
	stock::text fulls [ 2 ];

	if ( file.folder.empty ( ) )
		return false;

	fbx_file_names ( file, texture, names [ 0 ], fulls [ 0 ] );

	if ( video >= 0 )
		fbx_file_names ( file, video, names [ 1 ], fulls [ 1 ] );

	names [ 2 ] = fulls [ 0 ].empty ( ) ? stock::text ( ) : stock::path_name ( fulls [ 0 ] );
	names [ 3 ] = fulls [ 1 ].empty ( ) ? stock::text ( ) : stock::path_name ( fulls [ 1 ] );

	for ( const stock::text& one : names ) {

		if ( one.empty ( ) || stock::path_is_absolute ( one ) || one.find ( ":" ) >= 0 )
			continue;

		stock::text place = stock::path_join ( file.folder, one );

		if ( content::mounting_exists ( place ) && !os::file_is_folder ( place ) ) {

			relative = one;
			path = place;

			return true;

		}

	}

	for ( int32_t k = 0; k < 2 && !inside; k++ ) {

		if ( fulls [ k ].empty ( ) || !stock::path_is_absolute ( fulls [ k ] ) || !content::mounting_exists ( fulls [ k ] ) || os::file_is_folder ( fulls [ k ] ) )
			continue;

		relative = fulls [ k ];
		path = fulls [ k ];

		return true;

	}

	return false;

}

bool models::fbx_bytes_read ( const stock::text& path, stock::list < uint8_t >& out ) {

	int64_t size = 0;

	out.clear ( );

	return content::mounting_size ( path, size ) == os::file_error::NONE && size > 0 && size <= FBX_IMAGE_MOST && content::mounting_load ( path, out ) == os::file_error::NONE;

}