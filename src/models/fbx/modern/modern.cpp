#include "models/fbx/modern/modern.h"
#include "stock/math/scalar/scalar.h"

const models::fbx_modern_name models::fbx_modern_values [ FBX_MODERN_VALUES ] = {

	{ fbx_modern::COLOR, "3dsMax|Parameters|base_color" },
	{ fbx_modern::COLOR, "3dsMax|main|basecolor" },
	{ fbx_modern::COLOR, "3dsMax|main|base_color" },
	{ fbx_modern::COLOR, "Maya|base_color" },
	{ fbx_modern::COLOR, "Maya|baseColor" },
	{ fbx_modern::COLOR_WEIGHT, "3dsMax|Parameters|base_weight" },
	{ fbx_modern::COLOR_WEIGHT, "3dsMax|Parameters|base" },
	{ fbx_modern::COLOR_WEIGHT, "Maya|base" },
	{ fbx_modern::METAL, "3dsMax|Parameters|metalness" },
	{ fbx_modern::METAL, "3dsMax|main|metalness" },
	{ fbx_modern::METAL, "Maya|metallic" },
	{ fbx_modern::METAL, "Maya|metalness" },
	{ fbx_modern::ROUGH, "3dsMax|Parameters|roughness", "3dsMax|Parameters|roughness_inv", true },
	{ fbx_modern::ROUGH, "3dsMax|Parameters|specular_roughness" },
	{ fbx_modern::ROUGH, "3dsMax|main|roughness" },
	{ fbx_modern::ROUGH, "3dsMax|main|glossiness", nullptr, true },
	{ fbx_modern::ROUGH, "Maya|roughness" },
	{ fbx_modern::ROUGH, "Maya|specularRoughness" },
	{ fbx_modern::GLOW, "3dsMax|Parameters|emit_color" },
	{ fbx_modern::GLOW, "3dsMax|Parameters|emission_color" },
	{ fbx_modern::GLOW, "3dsMax|main|emit_color" },
	{ fbx_modern::GLOW, "Maya|emissive" },
	{ fbx_modern::GLOW, "Maya|emissionColor" },
	{ fbx_modern::GLOW_WEIGHT, "3dsMax|Parameters|emission" },
	{ fbx_modern::GLOW_WEIGHT, "Maya|emissive_intensity" },
	{ fbx_modern::GLOW_WEIGHT, "Maya|emission" }

};

const models::fbx_modern_name models::fbx_modern_pictures [ FBX_MODERN_PICTURES ] = {

	{ fbx_modern::COLOR, "3dsMax|Parameters|base_color_map" },
	{ fbx_modern::COLOR, "3dsMax|Parameters|base_color.shader" },
	{ fbx_modern::COLOR, "3dsMax|Parameters|base_color" },
	{ fbx_modern::COLOR, "3dsMax|main|base_color_map" },
	{ fbx_modern::COLOR, "Maya|TEX_color_map", "Maya|use_color_map" },
	{ fbx_modern::COLOR, "Maya|baseColor" },
	{ fbx_modern::METAL, "3dsMax|Parameters|metalness_map" },
	{ fbx_modern::METAL, "3dsMax|Parameters|metalness.shader" },
	{ fbx_modern::METAL, "3dsMax|Parameters|metalness" },
	{ fbx_modern::METAL, "3dsMax|main|metalness_map" },
	{ fbx_modern::METAL, "Maya|TEX_metallic_map", "Maya|use_metallic_map" },
	{ fbx_modern::METAL, "Maya|metalness" },
	{ fbx_modern::ROUGH, "3dsMax|Parameters|roughness_map", "3dsMax|Parameters|roughness_inv", true },
	{ fbx_modern::ROUGH, "3dsMax|Parameters|specular_roughness.shader" },
	{ fbx_modern::ROUGH, "3dsMax|Parameters|specular_roughness" },
	{ fbx_modern::ROUGH, "3dsMax|main|roughness_map" },
	{ fbx_modern::ROUGH, "3dsMax|main|glossiness_map", nullptr, true },
	{ fbx_modern::ROUGH, "Maya|TEX_roughness_map", "Maya|use_roughness_map" },
	{ fbx_modern::ROUGH, "Maya|specularRoughness" },
	{ fbx_modern::GLOW, "3dsMax|Parameters|emit_color_map" },
	{ fbx_modern::GLOW, "3dsMax|Parameters|emission_color.shader" },
	{ fbx_modern::GLOW, "3dsMax|Parameters|emission_color" },
	{ fbx_modern::GLOW, "3dsMax|Parameters|emission_map" },
	{ fbx_modern::GLOW, "3dsMax|main|emit_color_map" },
	{ fbx_modern::GLOW, "Maya|TEX_emissive_map", "Maya|use_emissive_map" },
	{ fbx_modern::GLOW, "Maya|emissionColor" },
	{ fbx_modern::BUMPS, "3dsMax|Parameters|bump_map" },
	{ fbx_modern::BUMPS, "3dsMax|Parameters|normal.shader" },
	{ fbx_modern::BUMPS, "3dsMax|Parameters|normal" },
	{ fbx_modern::BUMPS, "3dsMax|main|norm_map" },
	{ fbx_modern::BUMPS, "3dsMax|main|bump_map" },
	{ fbx_modern::BUMPS, "Maya|TEX_normal_map", "Maya|use_normal_map" },
	{ fbx_modern::BUMPS, "Maya|normalCamera" },
	{ fbx_modern::SHADE, "3dsMax|main|ao_map" },
	{ fbx_modern::SHADE, "Maya|TEX_ao_map", "Maya|use_ao_map" },
	{ fbx_modern::CLEAR, "3dsMax|Parameters|cutout_map" },
	{ fbx_modern::CLEAR, "3dsMax|Parameters|opacity.shader" },
	{ fbx_modern::CLEAR, "3dsMax|Parameters|opacity" },
	{ fbx_modern::CLEAR, "3dsMax|main|opacity_map" },
	{ fbx_modern::CLEAR, "Maya|opacity" },
	{ fbx_modern::CLEAR, "Maya|TEX_opacity_map" }

};

int32_t models::fbx_modern_value ( const fbx_file& file, int32_t material, fbx_modern use, bool& over ) {

	for ( const fbx_modern_name& one : fbx_modern_values ) {

		int32_t found = one.use == use ? fbx_object_property ( file, material, one.name, true ) : -1;

		if ( found < 0 )
			continue;

		over = one.over && ( !one.gate || fbx_object_whole ( file, material, one.gate, 0 ) != 0 );

		return found;

	}

	return -1;

}

int32_t models::fbx_modern_picture ( const fbx_file& file, int32_t material, fbx_modern use, bool& over ) {

	for ( const fbx_modern_name& one : fbx_modern_pictures ) {

		int32_t found = one.use == use ? fbx_texture_for ( file, material, one.name ) : -1;

		if ( found < 0 || ( one.gate && !one.over && fbx_object_real ( file, material, one.gate, 1.0 ) == 0.0 ) )
			continue;

		over = one.over && ( !one.gate || fbx_object_whole ( file, material, one.gate, 0 ) != 0 );

		return found;

	}

	return -1;

}

bool models::fbx_modern_vector ( const fbx_file& file, int32_t material, fbx_modern use, double* out ) {

	bool over = false;
	int32_t found = fbx_modern_value ( file, material, use, over );

	for ( int32_t k = 0; k < 3 && found >= 0; k++ ) {

		double value = fbx_real_of ( file.document, found, 4 + k, out [ k ] );

		out [ k ] = stock::is_finite ( value ) ? stock::max ( value, 0.0 ) : out [ k ];

	}

	return found >= 0;

}

double models::fbx_modern_real ( const fbx_file& file, int32_t material, fbx_modern use, double fallback ) {

	bool over = false;
	int32_t found = fbx_modern_value ( file, material, use, over );
	double value = fbx_real_of ( file.document, found, 4, fallback );

	if ( found < 0 || !stock::is_finite ( value ) )
		return fallback;

	return over ? 1.0 - value : value;

}

void models::fbx_modern_read ( fbx_file& file, int32_t material, bool blender, model& made, fbx_look& out ) {

	double color [ 3 ] = { 1.0, 1.0, 1.0 };
	double glow [ 3 ] = { 0.0, 0.0, 0.0 };
	double weight = fbx_modern_real ( file, material, fbx_modern::COLOR_WEIGHT, 1.0 );
	double strength = fbx_modern_real ( file, material, fbx_modern::GLOW_WEIGHT, 1.0 );
	bool over = false;
	int32_t base = fbx_image ( file, fbx_modern_picture ( file, material, fbx_modern::COLOR, over ), made );
	int32_t bumps = fbx_image ( file, fbx_modern_picture ( file, material, fbx_modern::BUMPS, over ), made );
	int32_t shade = fbx_image ( file, fbx_modern_picture ( file, material, fbx_modern::SHADE, over ), made );
	int32_t lit = fbx_image ( file, fbx_modern_picture ( file, material, fbx_modern::GLOW, over ), made );

	if ( fbx_modern_vector ( file, material, fbx_modern::COLOR, color ) || base >= 0 ) {

		out.image = base >= 0 ? base : out.image;

		for ( int32_t k = 0; k < 3; k++ )
			out.color [ k ] = fbx_unit ( ( out.image >= 0 ? 1.0 : color [ k ] ) * weight );

	}

	out.metal = fbx_unit ( fbx_modern_real ( file, material, fbx_modern::METAL, out.metal ) );
	out.rough = fbx_unit ( fbx_modern_real ( file, material, fbx_modern::ROUGH, out.rough ) );

	if ( fbx_modern_vector ( file, material, fbx_modern::GLOW, glow ) || lit >= 0 ) {

		out.glow_image = lit >= 0 ? lit : out.glow_image;

		for ( int32_t k = 0; k < 3; k++ )
			out.glow [ k ] = static_cast < float > ( stock::max ( ( out.glow_image >= 0 ? 1.0 : glow [ k ] ) * strength, 0.0 ) );

	}

	if ( bumps >= 0 ) {

		out.bumps = bumps;
		out.bump_scale = 1.0f;

	}

	if ( shade >= 0 )
		out.shade_image = shade;

	fbx_modern_weave ( file, material, blender, made, out );

}

void models::fbx_modern_weave ( fbx_file& file, int32_t material, bool blender, model& made, fbx_look& out ) {

	weave_thread rough;
	weave_thread metal;
	weave_thread clear;
	bool over = false;
	bool cuts = false;
	int32_t roughs = fbx_modern_picture ( file, material, fbx_modern::ROUGH, rough.over );
	int32_t metals = fbx_modern_picture ( file, material, fbx_modern::METAL, metal.over );
	int32_t clears = fbx_modern_picture ( file, material, fbx_modern::CLEAR, over );

	if ( blender && roughs < 0 )
		roughs = fbx_texture_for ( file, material, "ShininessExponent" );

	if ( blender && metals < 0 )
		metals = fbx_texture_for ( file, material, "ReflectionFactor" );

	const char* const named [ ] = { "TransparentColor", "TransparencyFactor", "Opacity" };

	for ( const char* one : named )
		clears = clears >= 0 ? clears : fbx_texture_for ( file, material, one );

	rough.image = fbx_image ( file, roughs, made );
	metal.image = fbx_image ( file, metals, made );
	clear.image = fbx_image ( file, clears, made );
	out.finish = weaving_finish ( made, rough, metal );

	if ( out.finish >= 0 && rough.image >= 0 )
		out.rough = 1.0f;

	if ( out.finish >= 0 && metal.image >= 0 )
		out.metal = 1.0f;

	if ( clear.image < 0 )
		return;

	out.image = weaving_cover ( made, out.image, clear, cuts );
	out.color [ 3 ] = 1.0f;

	if ( cuts )
		out.cutout = WEAVE_CUT;

}