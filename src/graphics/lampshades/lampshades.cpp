#include "graphics/lampshades/lampshades.h"
#include "graphics/meshes/meshes.h"
#include "graphics/skies/skies.h"
#include "content/kinds/kinds.h"
#include "content/packs/mounting/mounting.h"
#include "image/convert/convert.h"
#include "image/decoding/decoding.h"
#include "image/luminaire/luminaire.h"
#include "image/resize/resize.h"
#include "stock/math/inverse_trigonometry/inverse_trigonometry.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "tools/profiler/marks/marks.h"

void graphics::lampshades_want ( mesh_drawer& drawer, stock::name path ) {

	if ( path.empty ( ) )
		return;

	int32_t spare = -1;

	for ( int32_t i = 0; i < drawer.lampshades.count ( ); i++ ) {

		if ( drawer.lampshades [ i ].path == path ) {

			drawer.lampshades [ i ].wanted = true;

			return;

		}

		if ( !drawer.lampshades [ i ].wanted )
			spare = i;

	}

	lampshade made;

	made.path = path;
	made.wanted = true;

	if ( drawer.lampshades.count ( ) < LAMPSHADES_MOST )
		drawer.lampshades.push ( made );
	else if ( spare >= 0 )
		drawer.lampshades [ spare ] = made;

}

void graphics::lampshades_gather ( mesh_drawer& drawer, const mesh_light& light ) {

	lampshades_want ( drawer, light.sun_shade );

	for ( const mesh_lamp& lamp : light.lamps )
		lampshades_want ( drawer, lamp.shade );

}

bool graphics::lampshades_read ( const stock::text& path, lampshade& into, image::picture& out ) {

	stock::list < uint8_t > bytes;
	image::picture read;
	image::picture plain;
	stock::text why;

	into.profile = content::kinds_of ( path ) == content::asset_kind::PROFILE;

	if ( !content::mounting_fits ( path, DECODING_FILE_MOST, into.profile ? "a light profile" : "a picture", into.problem ) )
		return false;

	if ( content::mounting_load ( path, bytes ) != os::file_error::NONE ) {

		into.problem = stock::text ( stock::writer ( ).add ( into.path.get ( ) ).add ( " cannot be read" ).get ( ) );

		return false;

	}

	if ( into.profile ) {

		image::luminaire profile;

		if ( !image::luminaire_read ( reinterpret_cast < const char* > ( bytes.data ( ) ), bytes.count ( ), profile ) || !image::luminaire_picture ( profile, LAMPSHADES_SIDE, out ) ) {

			into.problem = stock::text ( stock::writer ( ).add ( into.path.get ( ) ).add ( ": " ).add ( profile.problem ).get ( ) );

			return false;

		}

		into.mean = image::luminaire_mean ( out );
		into.ahead = image::luminaire_mean ( out, true );
		into.tilts = profile.tilts;
		into.shares = profile.shares;

		return true;

	}

	if ( image::decoding_read ( bytes.data ( ), bytes.count ( ), nullptr, read, why ) && image::convert ( read, image::layout::RGBA32F, plain ) && image::recode ( plain, false ) && image::premultiply ( plain ) && image::resize ( plain, LAMPSHADES_SIDE, LAMPSHADES_SIDE, image::filter::BILINEAR, out ) )
		return true;

	into.problem = stock::text ( stock::writer ( ).add ( into.path.get ( ) ).add ( " is not a picture or a light profile Lathe reads" ).get ( ) );

	return false;

}

bool graphics::lampshades_room ( mesh_drawer& drawer ) {

	int32_t room = stock::max ( drawer.lampshade_room, LAMPSHADES_ROOM );

	while ( room < drawer.lampshades.count ( ) )
		room *= 2;

	if ( room == drawer.lampshade_room )
		return true;

	gpu::texture_desc desc;

	desc.kind = gpu::texture_kind::FLAT_ARRAY;
	desc.width = LAMPSHADES_SIDE;
	desc.height = LAMPSHADES_SIDE;
	desc.mips = LAMPSHADES_LEVELS;
	desc.layers = room;
	desc.pixels = gpu::format::RGBA16_FLOAT;
	desc.uses |= GPU_TEXTURE_COLOR_TARGET;
	desc.name = "lampshades";

	gpu::texture made = gpu::texture_make ( drawer.on, desc );

	if ( !made.value )
		return false;

	meshes_lamp_sets_drop ( drawer );
	gpu::texture_destroy ( drawer.on, drawer.lampshade_pictures );
	drawer.lampshade_pictures = made;
	drawer.lampshade_room = room;

	for ( lampshade& one : drawer.lampshades )
		one.loaded = false;

	return true;

}

bool graphics::lampshades_load ( mesh_drawer& drawer, gpu::commands list ) {

	if ( drawer.lampshades.empty ( ) )
		return true;

	if ( !lampshades_room ( drawer ) )
		return false;

	bool fine = true;

	for ( int32_t i = 0; i < drawer.lampshades.count ( ); i++ ) {

		lampshade& one = drawer.lampshades [ i ];

		one.live = one.wanted && living_live ( one.path );
		one.wanted = false;

		if ( living_live ( one.path ) || one.loaded || !one.problem.empty ( ) )
			continue;

		tools::mark_scope loading ( one.path.get ( ), tools::mark_group::LOAD );
		image::picture whole;
		stock::list < image::picture > levels;

		if ( !lampshades_read ( meshes_path ( drawer, stock::text ( one.path.get ( ) ) ), one, whole ) ) {

			notes_say ( drawer.said, one.problem );

			continue;

		}

		fine = fine && image::mip_chain ( whole, image::filter::BOX, levels ) && levels.count ( ) == LAMPSHADES_LEVELS;

		for ( int32_t level = 0; fine && level < LAMPSHADES_LEVELS; level++ )
			fine = skies_upload ( list, drawer.lampshade_pictures, level, levels [ level ], i );

		one.loaded = fine;

	}

	return fine;

}

int32_t graphics::lampshades_reload ( mesh_drawer& drawer, const stock::text& path ) {

	int32_t done = 0;

	for ( lampshade& one : drawer.lampshades ) {

		if ( !( stock::path_normalize ( meshes_path ( drawer, stock::text ( one.path.get ( ) ) ) ) == path ) )
			continue;

		one.loaded = false;
		one.problem = stock::text ( );
		done++;

	}

	return done;

}

int32_t graphics::lampshades_find ( const mesh_drawer& drawer, stock::name path ) {

	for ( int32_t i = 0; !path.empty ( ) && i < drawer.lampshades.count ( ); i++ )
		if ( drawer.lampshades [ i ].path == path )
			return drawer.lampshades [ i ].loaded ? i : -1;

	return -1;

}

void graphics::lampshades_lamp ( const mesh_drawer& drawer, const mesh_lamp& lamp, float* row ) {

	int32_t at = lampshades_find ( drawer, lamp.shade );

	if ( at < 0 )
		return;

	const lampshade& one = drawer.lampshades [ at ];
	float slot = static_cast < float > ( at + 1 );
	bool panel = lamp.kind == MESH_LAMP_PANEL;

	if ( panel && lamp.form > MESH_LAMP_DISC )
		return;

	if ( panel )
		row [ 21 ] = one.profile ? -slot : slot;
	else
		row [ 19 ] = one.profile || lamp.kind == MESH_LAMP_POINT ? -slot : slot;

	if ( !one.profile )
		return;

	float leaning = stock::acos ( stock::clamp ( -lamp.toward [ 1 ], -1.0f, 1.0f ) ) * 180.0f / stock::pi_float;
	float strength = image::luminaire_tilted ( one.tilts, one.shares, leaning );

	if ( panel ) {

		row [ 11 ] = lamp.spread > 0.0f ? strength * 0.25f / stock::max ( one.ahead, 0.0001f ) : strength;

		return;

	}

	if ( lamp.spread > 0.0f )
		strength *= lamp.spread / one.mean;

	for ( int32_t c = 0; c < 3; c++ )
		row [ 4 + c ] *= strength;

}

float graphics::lampshades_sun ( const mesh_drawer& drawer, const mesh_light& light, float* head ) {

	int32_t at = lampshades_find ( drawer, light.sun_shade );

	if ( at < 0 || drawer.lampshades [ at ].profile )
		return 0.0f;

	stock::vector3 across = { light.sun_across [ 0 ], light.sun_across [ 1 ], light.sun_across [ 2 ] };
	stock::vector3 up = stock::cross ( across, stock::normalize ( stock::vector3 { light.sun [ 0 ], light.sun [ 1 ], light.sun [ 2 ] } ) );
	double off [ 3 ] = { light.origin [ 0 ] - light.sun_place [ 0 ], light.origin [ 1 ] - light.sun_place [ 1 ], light.origin [ 2 ] - light.sun_place [ 2 ] };
	double wide = static_cast < double > ( stock::max ( light.sun_tile [ 0 ], 0.001f ) );
	double high = static_cast < double > ( stock::max ( light.sun_tile [ 1 ], 0.001f ) );
	double right = off [ 0 ] * static_cast < double > ( across.x ) + off [ 1 ] * static_cast < double > ( across.y ) + off [ 2 ] * static_cast < double > ( across.z );
	double above = off [ 0 ] * static_cast < double > ( up.x ) + off [ 1 ] * static_cast < double > ( up.y ) + off [ 2 ] * static_cast < double > ( up.z );

	for ( int32_t i = 0; i < 3; i++ )
		head [ ( MESH_LIGHT_SUN_ACROSS + i ) * 4 + 3 ] = static_cast < float > ( static_cast < double > ( light.sun_across [ i ] ) / wide );

	head [ MESH_LIGHT_SUN_TALL * 4 + 3 ] = static_cast < float > ( wide / high );
	head [ MESH_LIGHT_OUTPUT * 4 + 2 ] = static_cast < float > ( stock::fraction ( right / wide + 0.5 ) );
	head [ MESH_LIGHT_OUTPUT * 4 + 3 ] = static_cast < float > ( stock::fraction ( 0.5 - above / high ) );

	return static_cast < float > ( at + 1 );

}

void graphics::lampshades_end ( mesh_drawer& drawer ) {

	gpu::texture_destroy ( drawer.on, drawer.lampshade_pictures );

}