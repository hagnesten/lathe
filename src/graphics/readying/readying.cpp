#include "graphics/readying/readying.h"
#include "graphics/liquids/liquids.h"
#include "graphics/meshes/meshes.h"
#include "graphics/priming/priming.h"
#include "graphics/reliefs/reliefs.h"
#include "graphics/splats/laying/laying.h"

void graphics::ready_work::operator ( ) ( const jobs::piece& part ) const {

	for ( int64_t i = part.begin; i < part.end; i++ ) {

		paint_program& one = ( *programs ) [ static_cast < int32_t > ( i ) ];

		paints_compile ( *root, paint_ask ( one.asked ), paint_use::MESH, one );

	}

}

void graphics::readying_programs ( mesh_drawer& drawer, const stock::list < models::material >& looks ) {

	stock::list < paint_program > programs;

	for ( const models::material& look : looks ) {

		bool known = !paints_needed ( look ) || paints_find ( drawer, look ) >= 0;

		for ( const paint_program& one : programs )
			known = known || paints_same ( one.asked, paints_ask ( look ) );

		if ( known )
			continue;

		paint_program made;

		made.asked = paints_ask ( look );
		made.asked.traced = drawer.met != nullptr;
		made.asked.walked = drawer.walks;
		programs.push ( stock::move ( made ) );

	}

	if ( programs.empty ( ) )
		return;

	ready_work work;
	jobs::pool crew;

	work.programs = &programs;
	work.root = &drawer.content_root;

	if ( programs.count ( ) > 1 && crew.start ( ) )
		jobs::parallel_for ( crew, programs.count ( ), 1, work );
	else
		work ( { 0, 0, programs.count ( ) } );

	crew.stop ( );

	for ( paint_program& one : programs )
		paints_add ( drawer, one );

}

void graphics::readying_plains ( mesh_drawer& drawer, const models::material& look, stock::list < ready_plain >& out ) {

	if ( drawer.met_over )
		out.push ( { drawer.met_over, true, liquid_faces::ALL } );

	if ( drawer.met_over && !models::material_solid ( look ) )
		out.push ( { drawer.met_over } );

	if ( models::material_solid ( look ) ) {

		out.push ( { &drawer.opaque } );
		out.push ( { &drawer.standing.mesh } );
		out.push ( { &drawer.skinned.mesh } );
		out.push ( { &drawer.opaque, true, liquid_faces::ALL } );

		if ( drawer.met )
			out.push ( { drawer.met } );

		return;

	}

	bool adds = look.blend == models::material_blend::ADD;

	for ( int32_t side = static_cast < int32_t > ( look.sides ); side <= static_cast < int32_t > ( models::material_sides::BOTH ); side++ ) {

		sampled_pipeline& plain = adds ? drawer.shine [ side ] : drawer.glass [ side ];

		out.push ( { &plain } );
		out.push ( { adds ? &drawer.skinned.shine [ side ] : &drawer.skinned.glass [ side ] } );
		out.push ( { &plain, true, liquid_faces::BACKS } );
		out.push ( { &plain, true, liquid_faces::FRONTS } );

		if ( !drawer.mixes || adds || look.glass > 0.0f )
			continue;

		out.push ( { &drawer.mixed [ side ] } );
		out.push ( { &drawer.skinned.mixed [ side ] } );

	}

}

void graphics::readying_pipelines ( mesh_drawer& drawer, const models::material& look, const ready_wish& wish ) {

	stock::list < ready_plain > plains;
	int32_t paint = paints_file ( drawer, look );

	readying_plains ( drawer, look, plains );

	for ( const ready_plain& one : plains ) {

		if ( one.plain->traced && drawer.samples != 1 )
			continue;

		if ( !one.liquid )
			paints_take ( drawer, paint, *one.plain );
		else if ( wish.liquids )
			liquids_take ( drawer, paint, *one.plain, one.faces );

	}

	for ( int32_t kind = 0; kind < HOLES_KINDS && paint >= 0 && drawer.paints [ paint ].hole.value; kind++ )
		holes_take ( drawer, paint, static_cast < hole_kind > ( kind ) );

	if ( wish.decals )
		sampling_take ( drawer.on, decals_look ( drawer, paint ).own, drawer.samples );

	if ( wish.splats )
		laying_prepare ( drawer );

}

bool graphics::readying_make ( mesh_drawer& drawer, const ready_wish& wish ) {

	stock::list < models::material > looks;

	for ( int32_t blend = 0; blend <= static_cast < int32_t > ( models::material_blend::ADD ); blend++ ) {

		models::material bare;

		bare.blend = static_cast < models::material_blend > ( blend );
		looks.push ( bare );

	}

	if ( wish.thin )
		looks.push ( meshes_thin_look ( ) );

	for ( const stock::text& path : wish.materials ) {

		models::material read;
		stock::list < stock::text > files;
		stock::text why;

		if ( models::material_load ( drawer.content_root, path, read, files, why ) )
			looks.push ( stock::move ( read ) );

	}

	drawer.mixes = drawer.mixes || wish.mixed;
	priming_finish ( drawer );
	readying_programs ( drawer, looks );

	if ( ( wish.reliefs && !reliefs_ready ( drawer ) ) || ( wish.trails && !ribbons_ready ( drawer ) ) )
		return false;

	for ( const living_item& one : wish.living )
		living_take ( drawer, one, 0.0 );

	for ( const herd_item& one : wish.herds )
		herding_take ( drawer, one, 0.0 );

	stock::list < int32_t > wanted = wish.samples;
	int32_t before = drawer.samples;

	for ( const models::material& look : looks )
		if ( models::material_spreads ( look ) && wanted.find ( 1 ) < 0 )
			wanted.push ( 1 );

	for ( int32_t samples : wanted ) {

		if ( !meshes_samples ( drawer, sampling_fit ( drawer.on, samples ) ) )
			return false;

		if ( wish.reliefs && ( !sampling_take ( drawer.on, drawer.reliefs.card, drawer.samples ).value || !sampling_take ( drawer.on, drawer.reliefs.deep, drawer.samples ).value ) )
			return false;

		if ( wish.trails && !ribbons_take ( drawer ) )
			return false;

		for ( const models::material& look : looks )
			readying_pipelines ( drawer, look, wish );

	}

	return meshes_samples ( drawer, before );

}