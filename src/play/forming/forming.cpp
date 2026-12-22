#include "play/forming/forming.h"
#include "animation/skeletal/shelf/shelf.h"
#include "models/loading/loading.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/memory/allocator/allocator.h"

constinit play::forming_hold play::forming_now;

uint32_t play::forming_version ( ) {

	return forming_now.version.load ( );

}

uint64_t play::forming_hash ( const char* path ) {

	stock::spin_hold held ( forming_now.guard );

	return forming_model_of ( path ).hash;

}

bool play::forming_find ( const char* path, stock::vector3 scale, bool wrapped, forming_form& out ) {

	stock::spin_hold held ( forming_now.guard );
	const forming_model& model = forming_model_of ( path );

	out = forming_form ( );

	if ( model.failed ) {

		out.problem = model.problem;

		return false;

	}

	stock::list < forming_form >& forms = forming_now.open->forms;

	for ( const forming_form& one : forms ) {

		if ( one.hash == model.hash && one.scale == scale && one.wrapped == wrapped ) {

			out = one;

			return one.problem.empty ( );

		}

	}

	out.hash = model.hash;
	out.scale = scale;
	out.wrapped = wrapped;
	forming_make ( model, out );

	if ( forms.count ( ) == FORMING_FORMS_MOST ) {

		int32_t kept = 0;

		for ( forming_form& one : forms )
			if ( one.ground.holders ( ) > 1 )
				forms [ kept++ ] = one;

		forms.cut ( kept );

	}

	forms.push ( out );

	return out.problem.empty ( );

}

void play::forming_forget ( const char* path ) {

	stock::text full = animation::shelf_path ( path );
	stock::spin_hold held ( forming_now.guard );

	for ( int32_t i = 0; forming_now.open && i < forming_now.open->models.count ( ); i++ ) {

		if ( forming_now.open->models [ i ].full != full )
			continue;

		forming_now.open->models.remove ( i );
		forming_now.version.add ( 1 );

		return;

	}

}

void play::forming_close ( ) {

	stock::spin_hold held ( forming_now.guard );

	if ( forming_now.open )
		stock::destroy ( forming_now.open );

	forming_now.open = nullptr;

}

const play::forming_model& play::forming_model_of ( const char* path ) {

	stock::text full = animation::shelf_path ( path );

	if ( !forming_now.open )
		forming_now.open = stock::create < forming_shelf > ( stock::memory_tag::ASSETS );

	for ( const forming_model& one : forming_now.open->models )
		if ( one.full == full )
			return one;

	forming_model& made = forming_now.open->models.emplace ( );

	made.full = full;
	forming_read ( made );

	return made;

}

void play::forming_read ( forming_model& made ) {

	models::model data;

	made.failed = !models::model_load ( made.full, data, made.problem );

	if ( made.failed )
		return;

	made.points.reserve ( data.vertices.count ( ) );
	made.corners.reserve ( data.indices.count ( ) );

	for ( const models::model_vertex& one : data.vertices )
		made.points.push ( { one.position [ 0 ], one.position [ 1 ], one.position [ 2 ] } );

	for ( uint32_t one : data.indices )
		made.corners.push ( static_cast < int32_t > ( one ) );

	made.hash = stock::hash_bytes ( made.points.data ( ), static_cast < int64_t > ( made.points.count ( ) ) * sizeof ( stock::vector3 ) );
	made.hash = stock::hash_bytes ( made.corners.data ( ), static_cast < int64_t > ( made.corners.count ( ) ) * 4, made.hash );

}

void play::forming_make ( const forming_model& from, forming_form& made ) {

	stock::list < stock::vector3 > points;
	physics::mesh ground;
	physics::hull solid;

	points.reserve ( from.points.count ( ) );

	for ( stock::vector3 point : from.points )
		points.push ( point * made.scale );

	if ( made.wrapped ) {

		if ( physics::hulls_wrap ( points.data ( ), points.count ( ), solid, made.problem ) )
			made.solid = stock::shared < physics::hull > ( stock::move ( solid ), stock::memory_tag::ASSETS );

		return;

	}

	stock::list < int32_t > corners = from.corners;

	if ( made.scale.x * made.scale.y * made.scale.z < 0.0f )
		for ( int32_t i = 0; i + 2 < corners.count ( ); i += 3 )
			stock::swap ( corners [ i + 1 ], corners [ i + 2 ] );

	if ( physics::meshes_build ( points.data ( ), points.count ( ), corners.data ( ), corners.count ( ) / 3, ground, made.problem ) )
		made.ground = stock::shared < physics::mesh > ( stock::move ( ground ), stock::memory_tag::ASSETS );

}