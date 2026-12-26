#include "content/guests/coating/coating.h"
#include "image/decoding/decoding.h"
#include "image/png/png.h"
#include "image/transfer/transfer.h"
#include "os/files/files/files.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

stock::text content::coating_place ( const stock::text& relative ) {

	return stock::writer ( ).add ( relative.get ( ), relative.size ( ) - stock::path_extension ( relative ).size ( ) - 1 ).add ( MATERIAL_ENDING ).take ( );

}

stock::text content::coating_path ( guest_company& company, const guest_link& link, const stock::text& prefix ) {

	const guest_file* file = census_find ( company.census, link.id );
	sheet* held = nullptr;
	stock::text why;

	if ( !file || file->kind != guest_kind::MATERIAL || !casting_sheet ( company, *file, held, why ) )
		return stock::text ( );

	return stock::writer ( ).add ( prefix ).add ( coating_place ( file->relative ) ).take ( );

}

bool content::coating_read ( guest_company& company, int32_t file, const stock::text& prefix, guest_coat& out ) {

	const guest_file& from = company.census.files [ file ];
	sheet* held = nullptr;

	if ( !casting_sheet ( company, from, held, out.why ) ) {

		out.why = stock::writer ( ).add ( from.relative ).add ( ": " ).add ( out.why ).take ( );
		return false;

	}

	guest_paint read = { company, *held, prefix, out };

	for ( const sheet_page& page : held->pages )
		if ( read.body < 0 && page.type == COATING_KIND )
			read.body = held->nodes [ page.root ].first;

	if ( read.body < 0 ) {

		out.why = stock::writer ( ).add ( from.relative ).add ( ": it holds no material" ).take ( );
		return false;

	}

	read.saved = sheets_child ( *held, read.body, "m_SavedProperties" );
	read.shader = casting_link ( *held, sheets_child ( *held, read.body, "m_Shader" ) );
	read.built = read.shader.id == guest_id { 0ull, COATING_BUILT_IN };

	const guest_file* parent = census_find ( company.census, casting_link ( *held, sheets_child ( *held, read.body, "m_Parent" ) ).id );

	if ( parent && parent != &from && parent->kind == guest_kind::MATERIAL )
		out.made.from = stock::writer ( ).add ( prefix ).add ( coating_place ( parent->relative ) ).take ( );

	if ( census_find ( company.census, read.shader.id ) )
		out.notes.push ( stock::text ( "shaders of the project's own; their materials keep the usual colors, pictures and numbers" ) );

	coating_surface ( read );
	coating_clear ( read );

	if ( coating_is_flat ( read ) ) {

		coating_flat ( read );

	} else {

		coating_finish ( read );
		coating_glow ( read );

	}

	return true;

}

void content::coating_surface ( guest_paint& read ) {

	const char* channels [ 4 ] = { "r", "g", "b", "a" };
	const char* axes [ 2 ] = { "x", "y" };
	int32_t color = coating_either ( read, "m_Colors", "_BaseColor", "_Color" );
	int32_t base = coating_either ( read, "m_TexEnvs", "_BaseMap", "_MainTex" );
	int32_t bumps = coating_find ( read, "m_TexEnvs", "_BumpMap" );
	int32_t tint = coating_find ( read, "m_Colors", "_TintColor" );
	double strength = coating_real ( read, "_BumpScale", 1.0 );
	bool sparks = read.built && read.shader.file < COATING_SPARKS_PLAIN && read.shader.file >= 200;

	if ( sparks && tint >= 0 )
		color = tint;

	if ( color >= 0 ) {

		float values [ 4 ] = { };

		for ( int32_t k = 0; k < 4; k++ )
			values [ k ] = static_cast < float > ( sheets_real ( read.held, sheets_child ( read.held, color, channels [ k ] ), 1.0 ) * ( color == tint ? 2.0 : 1.0 ) );

		coating_set ( read.out.made, "color", values, 4 );

	}

	coating_picture ( read, base, "picture" );
	coating_picture ( read, bumps, "bumps" );

	if ( strength != 1.0 )
		coating_number ( read.out.made, "bump_scale", strength );

	if ( base >= 0 ) {

		int32_t scale = sheets_child ( read.held, base, "m_Scale" );
		int32_t offset = sheets_child ( read.held, base, "m_Offset" );
		float across [ 2 ] = { };
		float along [ 2 ] = { };

		for ( int32_t k = 0; k < 2; k++ ) {

			across [ k ] = static_cast < float > ( sheets_real ( read.held, sheets_child ( read.held, scale, axes [ k ] ), 1.0 ) );
			along [ k ] = static_cast < float > ( sheets_real ( read.held, sheets_child ( read.held, offset, axes [ k ] ), 0.0 ) );

		}

		along [ 1 ] = 1.0f - across [ 1 ] - along [ 1 ];

		if ( across [ 0 ] != 1.0f || across [ 1 ] != 1.0f )
			coating_set ( read.out.made, "tiling", across, 2 );

		if ( along [ 0 ] != 0.0f || along [ 1 ] != 0.0f )
			coating_set ( read.out.made, "offset", along, 2 );

	}

	if ( coating_file ( read, coating_find ( read, "m_TexEnvs", "_ParallaxMap" ) ) )
		read.out.notes.push ( stock::text ( "height pictures of materials" ) );

	if ( coating_file ( read, coating_find ( read, "m_TexEnvs", "_DetailAlbedoMap" ) ) || coating_file ( read, coating_find ( read, "m_TexEnvs", "_DetailNormalMap" ) ) )
		read.out.notes.push ( stock::text ( "detail pictures of materials" ) );

}

void content::coating_clear ( guest_paint& read ) {

	double mode = coating_real ( read, "_Mode", 0.0 );
	bool newer = !read.built && coating_find ( read, "m_Floats", "_Surface" ) >= 0;
	bool cut = newer ? coating_real ( read, "_AlphaClip", 0.0 ) > 0.0 : mode == 1.0;
	bool clear = newer ? coating_real ( read, "_Surface", 0.0 ) > 0.0 : mode >= 2.0;
	bool add = newer ? clear && coating_real ( read, "_Blend", 0.0 ) == 2.0 : mode == 4.0;
	int64_t shader = read.built ? read.shader.file : 0;
	models::material& made = read.out.made;

	if ( shader >= COATING_FLAT_FIRST && shader <= COATING_FLAT_LAST ) {

		cut = shader == COATING_FLAT_CUT;
		clear = shader == COATING_FLAT_CLEAR;
		add = false;

	} else if ( ( shader >= 200 && shader < 210 ) || shader == 10720 || shader == 10721 ) {

		cut = false;
		clear = true;
		add = shader == 200 || shader == 202 || shader == 10720;

	}

	if ( clear )
		coating_choice ( made, "blend", static_cast < int32_t > ( add ? models::material_blend::ADD : models::material_blend::SEE_THROUGH ) );

	if ( cut )
		coating_number ( made, "cutout", coating_real ( read, "_Cutoff", 0.5 ) );

	if ( coating_real ( read, "_Cull", 2.0 ) == 0.0 )
		coating_choice ( made, "sides", static_cast < int32_t > ( models::material_sides::BOTH ) );

	if ( !clear && !cut )
		made.color [ 3 ] = 1.0f;

}

void content::coating_finish ( guest_paint& read ) {

	int32_t base = coating_either ( read, "m_TexEnvs", "_BaseMap", "_MainTex" );
	int32_t shade = coating_find ( read, "m_TexEnvs", "_OcclusionMap" );
	bool newer = !read.built && coating_find ( read, "m_Floats", "_Smoothness" ) >= 0;
	bool shiny = read.built ? read.shader.file == COATING_SHINY : coating_real ( read, "_WorkflowMode", 1.0 ) == 0.0;
	const guest_file* metal = shiny ? nullptr : coating_file ( read, coating_find ( read, "m_TexEnvs", "_MetallicGlossMap" ) );
	const guest_file* smooth = coating_real ( read, "_SmoothnessTextureChannel", 0.0 ) == 1.0 ? coating_file ( read, base ) : metal;
	const guest_file* open = coating_file ( read, shade );
	double glossy = coating_real ( read, newer ? "_Smoothness" : "_Glossiness", 0.5 );
	double strength = coating_real ( read, "_OcclusionStrength", 1.0 );
	models::material& made = read.out.made;

	if ( shiny )
		read.out.notes.push ( stock::text ( "colors of the shine of materials set up by it" ) );

	if ( metal || smooth ) {

		read.out.mix.metal = metal ? metal->path : stock::text ( );
		read.out.mix.smooth = smooth ? smooth->path : stock::text ( );
		read.out.mix.shade = open ? open->path : stock::text ( );
		read.out.mix.scale = static_cast < float > ( stock::clamp ( newer ? glossy : coating_real ( read, "_GlossMapScale", 1.0 ), 0.0, 1.0 ) );
		coating_number ( made, "metal", metal ? 1.0 : shiny ? 0.0 : coating_real ( read, "_Metallic", 0.0 ) );
		coating_number ( made, "rough", 1.0 );

	} else {

		if ( !shiny && coating_find ( read, "m_Floats", "_Metallic" ) >= 0 )
			coating_number ( made, "metal", coating_real ( read, "_Metallic", 0.0 ) );

		if ( coating_find ( read, "m_Floats", newer ? "_Smoothness" : "_Glossiness" ) >= 0 )
			coating_number ( made, "rough", 1.0 - stock::clamp ( glossy, 0.0, 1.0 ) );

		coating_picture ( read, shade, "shade" );

	}

	if ( open && strength != 1.0 )
		coating_number ( made, "shade_strength", strength );

}

void content::coating_glow ( guest_paint& read ) {

	const char* channels [ 3 ] = { "r", "g", "b" };
	int32_t color = coating_find ( read, "m_Colors", "_EmissionColor" );
	float values [ 4 ] = { 0.0f, 0.0f, 0.0f, 1.0f };
	float most = 1.0f;

	if ( color < 0 || !coating_keyword ( read, "_EMISSION" ) )
		return;

	for ( int32_t k = 0; k < 3; k++ ) {

		values [ k ] = static_cast < float > ( stock::max ( sheets_real ( read.held, sheets_child ( read.held, color, channels [ k ] ), 0.0 ), 0.0 ) );
		most = stock::max ( most, values [ k ] );

	}

	if ( values [ 0 ] + values [ 1 ] + values [ 2 ] == 0.0f )
		return;

	for ( int32_t k = 0; k < 3; k++ )
		values [ k ] = static_cast < float > ( image::linear_to_srgb ( static_cast < double > ( values [ k ] / most ) ) );

	coating_set ( read.out.made, "glow", values, 4 );

	if ( most > 1.0f )
		coating_number ( read.out.made, "glow_strength", static_cast < double > ( most ) );

	coating_picture ( read, coating_find ( read, "m_TexEnvs", "_EmissionMap" ), "glow_picture" );

}

void content::coating_flat ( guest_paint& read ) {

	models::material& made = read.out.made;
	const float shown [ 4 ] = { made.color [ 0 ], made.color [ 1 ], made.color [ 2 ], 1.0f };
	const float black [ 4 ] = { 0.0f, 0.0f, 0.0f, made.color [ 3 ] };

	read.out.flat = true;
	coating_set ( made, "glow", shown, 4 );
	coating_set ( made, "color", black, 4 );
	coating_number ( made, "metal", 1.0 );
	coating_number ( made, "rough", 1.0 );
	coating_picture ( read, coating_either ( read, "m_TexEnvs", "_BaseMap", "_MainTex" ), "glow_picture" );

}

bool content::coating_is_flat ( const guest_paint& read ) {

	int64_t file = read.shader.file;

	if ( read.shader.id == guest_id { COATING_UNLIT_HIGH, COATING_UNLIT_LOW } )
		return true;

	return read.built && ( ( file >= COATING_FLAT_FIRST && file <= COATING_FLAT_LAST ) || ( file >= 200 && file < 210 ) || file == COATING_SPARKS_PLAIN || file == 10720 || file == 10721 );

}

bool content::coating_keyword ( const guest_paint& read, const char* word ) {

	stock::text older = sheets_text ( read.held, sheets_child ( read.held, read.body, "m_ShaderKeywords" ) );
	int32_t list = sheets_child ( read.held, read.body, "m_ValidKeywords" );
	int32_t size = stock::length ( word );

	for ( int32_t at = older.find ( word, 0 ); at >= 0; at = older.find ( word, at + 1 ) )
		if ( ( at == 0 || older [ at - 1 ] == ' ' ) && ( at + size == older.size ( ) || older [ at + size ] == ' ' ) )
			return true;

	for ( int32_t at = list < 0 ? SHEETS_NONE : read.held.nodes [ list ].first; at >= 0; at = read.held.nodes [ at ].next )
		if ( sheets_text ( read.held, at ) == word )
			return true;

	return false;

}

int32_t content::coating_find ( const guest_paint& read, const char* list, const char* name ) {

	int32_t from = sheets_child ( read.held, read.saved, list );

	for ( int32_t at = from < 0 ? SHEETS_NONE : read.held.nodes [ from ].first; at >= 0; at = read.held.nodes [ at ].next ) {

		int32_t value = read.held.nodes [ at ].first;

		if ( value >= 0 && sheets_named ( read.held, value, name ) )
			return value;

	}

	return SHEETS_NONE;

}

int32_t content::coating_either ( const guest_paint& read, const char* list, const char* newer, const char* older ) {

	int32_t first = coating_find ( read, list, read.built ? older : newer );

	return first >= 0 ? first : coating_find ( read, list, read.built ? newer : older );

}

double content::coating_real ( const guest_paint& read, const char* name, double otherwise ) {

	return sheets_real ( read.held, coating_find ( read, "m_Floats", name ), otherwise );

}

const content::guest_file* content::coating_file ( guest_paint& read, int32_t node ) {

	guest_link link = casting_link ( read.held, sheets_child ( read.held, node, "m_Texture" ) );
	const guest_file* found = link.file == 0 ? nullptr : census_find ( read.company.census, link.id );

	return found && found->asset == asset_kind::PICTURE ? found : nullptr;

}

void content::coating_picture ( guest_paint& read, int32_t node, const char* field ) {

	const guest_file* file = coating_file ( read, node );
	int32_t index = models::material_field_find ( field );

	if ( !file && casting_link ( read.held, sheets_child ( read.held, node, "m_Texture" ) ).file != 0 )
		read.out.notes.push ( stock::text ( "pictures of materials that Lathe does not read or the project does not have" ) );

	if ( !file || index < 0 )
		return;

	models::material_path ( read.out.made, models::material_fields [ index ] ) = stock::writer ( ).add ( read.prefix ).add ( file->relative ).take ( );
	read.out.made.set |= 1ull << index;

}

void content::coating_set ( models::material& into, const char* field, const float* values, int32_t count ) {

	int32_t index = models::material_field_find ( field );

	if ( index < 0 )
		return;

	const models::material_field& to = models::material_fields [ index ];
	float* cells = reinterpret_cast < float* > ( reinterpret_cast < uint8_t* > ( &into ) + to.offset );

	for ( int32_t i = 0; i < stock::min ( count, to.count ); i++ )
		cells [ i ] = stock::is_finite ( values [ i ] ) ? stock::clamp ( values [ i ], to.least, to.most ) : to.least;

	into.set |= 1ull << index;

}

void content::coating_number ( models::material& into, const char* field, double value ) {

	float held = static_cast < float > ( value );

	coating_set ( into, field, &held, 1 );

}

void content::coating_choice ( models::material& into, const char* field, int32_t value ) {

	int32_t index = models::material_field_find ( field );

	if ( index < 0 )
		return;

	stock::bytes_copy ( reinterpret_cast < uint8_t* > ( &into ) + models::material_fields [ index ].offset, &value, 4 );
	into.set |= 1ull << index;

}

bool content::coating_mix ( const guest_mix& from, stock::list < uint8_t >& out, stock::text& why ) {

	image::picture metal;
	image::picture smooth;
	image::picture shade;
	image::picture made;
	bool same = from.metal == from.smooth;

	if ( !from.metal.empty ( ) && !coating_open ( from.metal, metal, why ) )
		return false;

	if ( !from.smooth.empty ( ) && !same && !coating_open ( from.smooth, smooth, why ) )
		return false;

	if ( !from.shade.empty ( ) && !coating_open ( from.shade, shade, why ) )
		return false;

	const image::picture& glossy = same ? metal : smooth;
	int32_t wide = stock::max ( metal.width, glossy.width );
	int32_t high = stock::max ( metal.height, glossy.height );

	if ( !image::size_allowed ( wide, high ) || !made.create ( wide, high, image::layout::RGB8 ) ) {

		why = stock::text ( "there is not enough memory for the picture of its finish" );
		return false;

	}

	made.srgb = false;

	for ( int32_t y = 0; y < high; y++ ) {

		uint8_t* row = made.row ( y );

		for ( int32_t x = 0; x < wide; x++ ) {

			float of_metal [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
			float of_smooth [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
			float of_shade [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };

			coating_at ( metal, x, y, wide, high, of_metal );
			coating_at ( glossy, x, y, wide, high, of_smooth );
			coating_at ( shade, x, y, wide, high, of_shade );

			const float values [ 3 ] = { of_shade [ 1 ], 1.0f - of_smooth [ 3 ] * from.scale, of_metal [ 0 ] };

			for ( int32_t k = 0; k < 3; k++ )
				row [ x * 3 + k ] = static_cast < uint8_t > ( stock::clamp ( values [ k ], 0.0f, 1.0f ) * 255.0f + 0.5f );

		}

	}

	if ( image::png_write ( made, out ) )
		return true;

	why = stock::text ( "the picture of its finish cannot be written" );

	return false;

}

bool content::coating_open ( const stock::text& path, image::picture& out, stock::text& why ) {

	stock::list < uint8_t > bytes;

	if ( os::file_load ( path, bytes ) == os::file_error::NONE && image::decoding_plain ( bytes.data ( ), bytes.count ( ), out, why ) )
		return true;

	why = stock::writer ( ).add ( stock::path_name ( path ) ).add ( " cannot be read" ).add ( why.empty ( ) ? "" : ": " ).add ( why ).take ( );

	return false;

}

void content::coating_at ( const image::picture& from, int32_t x, int32_t y, int32_t wide, int32_t high, float out [ 4 ] ) {

	if ( !from.empty ( ) )
		from.read ( static_cast < int32_t > ( static_cast < int64_t > ( x ) * from.width / wide ), static_cast < int32_t > ( static_cast < int64_t > ( y ) * from.height / high ), out );

}