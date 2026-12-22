#include "graphics/readying/readying.h"
#include "graphics/liquids/liquids.h"
#include "graphics/meshes/meshes.h"
#include "graphics/reliefs/reliefs.h"

void graphics::ready_work::operator ( ) ( const jobs::piece& part ) const {

	for ( int64_t i = part.begin; i < part.end; i++ ) {

		paint_program& one = ( *programs ) [ static_cast < int32_t > ( i ) ];

		paints_compile ( *root, stock::text ( one.code ), one.layered, false, one );

	}

}

void graphics::readying_programs ( mesh_drawer& drawer, const stock::list < models::material >& looks ) {

	stock::list < paint_program > programs;

	for ( const models::material& look : looks ) {

		bool known = !paints_needed ( look ) || paints_find ( drawer, look ) >= 0;

		for ( const paint_program& one : programs )
			known = known || ( one.code == look.code && one.layered == models::material_layered ( look ) );

		if ( known )
			continue;

		paint_program made;

		made.code = look.code;
		made.layered = models::material_layered ( look );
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

void graphics::readying_pipelines ( mesh_drawer& drawer, const models::material& look, bool liquids ) {

	int32_t paint = paints_file ( drawer, look );

	if ( models::material_solid ( look ) ) {

		sampled_pipeline* drawn [ 3 ] = { &drawer.opaque, &drawer.standing.mesh, &drawer.skinned.mesh };

		for ( sampled_pipeline* one : drawn )
			paints_take ( drawer, paint, *one );

		if ( liquids )
			liquids_take ( drawer, paint, drawer.opaque, liquid_faces::ALL );

		return;

	}

	bool adds = look.blend == models::material_blend::ADD;

	for ( int32_t side = static_cast < int32_t > ( look.sides ); side <= static_cast < int32_t > ( models::material_sides::BOTH ); side++ ) {

		sampled_pipeline& plain = adds ? drawer.shine [ side ] : drawer.glass [ side ];

		paints_take ( drawer, paint, plain );
		paints_take ( drawer, paint, adds ? drawer.skinned.shine [ side ] : drawer.skinned.glass [ side ] );

		if ( !liquids )
			continue;

		liquids_take ( drawer, paint, plain, liquid_faces::BACKS );
		liquids_take ( drawer, paint, plain, liquid_faces::FRONTS );

	}

}

bool graphics::readying_make ( mesh_drawer& drawer, const ready_wish& wish ) {

	stock::list < models::material > looks;

	looks.push ( models::material ( ) );

	for ( const stock::text& path : wish.materials ) {

		models::material read;
		stock::list < stock::text > files;
		stock::text why;

		if ( models::material_load ( drawer.content_root, path, read, files, why ) )
			looks.push ( stock::move ( read ) );

	}

	readying_programs ( drawer, looks );

	if ( wish.reliefs && !reliefs_ready ( drawer ) )
		return false;

	int32_t before = drawer.samples;

	for ( int32_t samples : wish.samples ) {

		if ( !meshes_samples ( drawer, sampling_fit ( drawer.on, samples ) ) )
			return false;

		if ( wish.reliefs && ( !sampling_take ( drawer.on, drawer.reliefs.card, drawer.samples ).value || !sampling_take ( drawer.on, drawer.reliefs.deep, drawer.samples ).value ) )
			return false;

		for ( const models::material& look : looks )
			readying_pipelines ( drawer, look, wish.liquids );

	}

	return meshes_samples ( drawer, before );

}