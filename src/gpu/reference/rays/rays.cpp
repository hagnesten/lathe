#include "gpu/reference/rays/rays.h"
#include "gpu/reference/commands/commands.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"

bool gpu::reference_ray_meeting::operator ( ) ( int32_t triangle ) {

	if ( !stock::rays_touch ( mesh.points, mesh.triangles [ triangle ], from, way, hit ) )
		return false;

	hit.triangle = triangle;

	return any;

}

void* gpu::reference_ray_mesh_make ( void* native, const ray_mesh_native& from, const char* name, int64_t& scratch_bytes ) {

	( void ) native;
	( void ) from;
	( void ) name;

	scratch_bytes = 4;

	return stock::construct < reference_rays > ( stock::allocate ( sizeof ( reference_rays ), stock::memory_tag::GPU ) );

}

void* gpu::reference_ray_scene_make ( void* native, int32_t most, const char* name, int64_t& scratch_bytes ) {

	( void ) most;

	return reference_ray_mesh_make ( native, ray_mesh_native ( ), name, scratch_bytes );

}

void gpu::reference_rays_drop ( void* native, void* object ) {

	( void ) native;

	reference_rays* dropped = static_cast < reference_rays* > ( object );

	stock::destruct ( dropped );
	stock::release ( dropped );

}

void gpu::reference_ray_mesh_build ( void* native, void* list, void* object, const ray_mesh_native& from, void* scratch ) {

	( void ) native;
	( void ) scratch;

	reference_command& step = reference_record ( list, reference_step::RAY_MESH );

	step.first = object;
	step.mesh = from;

}

void gpu::reference_ray_item_write ( const ray_item_native& item, uint8_t* into ) {

	stock::bytes_copy ( into, &item, sizeof ( item ) );

}

void gpu::reference_ray_scene_build ( void* native, void* list, void* object, void* items, int64_t offset, int32_t count, void* scratch ) {

	( void ) native;
	( void ) scratch;

	reference_command& step = reference_record ( list, reference_step::RAY_SCENE );

	step.first = object;
	step.second = items;
	step.numbers [ 0 ] = offset;
	step.numbers [ 1 ] = count;

}

void gpu::reference_ray_mesh_run ( reference_rays& into, const ray_mesh_native& from ) {

	const uint8_t* points = static_cast < const reference_buffer* > ( from.points )->bytes.data ( ) + from.points_offset;
	const uint8_t* indices = static_cast < const reference_buffer* > ( from.indices )->bytes.data ( ) + from.indices_offset;
	int32_t index_bytes = from.wide ? 4 : 2;

	into.mesh.points.resize ( from.point_count );
	into.mesh.triangles.resize ( from.index_count / 3 );

	for ( int32_t i = 0; i < from.point_count; i++ )
		stock::bytes_copy ( &into.mesh.points [ i ], points + static_cast < int64_t > ( i ) * from.point_bytes, 12 );

	for ( int32_t i = 0; i < from.index_count; i++ ) {

		uint32_t corner = 0;

		stock::bytes_copy ( &corner, indices + static_cast < int64_t > ( i ) * index_bytes, index_bytes );
		into.mesh.triangles [ i / 3 ].corners [ i % 3 ] = static_cast < int32_t > ( corner );

	}

	stock::rays_build ( into.mesh.points, into.mesh.triangles, into.mesh.tree );

}

void gpu::reference_ray_scene_run ( reference_rays& into, const uint8_t* items, int32_t count ) {

	into.items.clear ( );

	for ( int32_t i = 0; i < count; i++ ) {

		ray_item_native from;
		reference_ray_item made;
		stock::vector3 sides [ 3 ];

		stock::bytes_copy ( &from, items + i * GPU_RAY_ITEM_BYTES, sizeof ( from ) );

		const float* at = from.place;

		for ( int32_t c = 0; c < 3; c++ )
			sides [ c ] = { at [ c ], at [ c + 4 ], at [ c + 8 ] };

		made.mesh = &static_cast < const reference_rays* > ( from.mesh )->mesh;
		made.from = { at [ 3 ], at [ 7 ], at [ 11 ] };

		for ( const stock::vector3& point : made.mesh->points )
			made.box.hold ( sides [ 0 ] * point.x + sides [ 1 ] * point.y + sides [ 2 ] * point.z + made.from );

		float size = stock::dot ( sides [ 0 ], stock::cross ( sides [ 1 ], sides [ 2 ] ) );

		for ( int32_t c = 0; c < 3; c++ )
			made.back [ c ] = stock::cross ( sides [ ( c + 1 ) % 3 ], sides [ ( c + 2 ) % 3 ] ) * ( 1.0f / size );

		into.items.push ( made );

	}

}

void gpu::reference_ray_trace ( const void* context, const shade::processor_ray& ray, shade::processor_ray_hit& hit ) {

	const reference_rays& scene = *static_cast < const reference_rays* > ( context );
	const stock::vector3 from = { ray.from [ 0 ], ray.from [ 1 ], ray.from [ 2 ] };
	const stock::vector3 way = { ray.way [ 0 ], ray.way [ 1 ], ray.way [ 2 ] };
	const stock::vector3 inverse = { 1.0f / way.x, 1.0f / way.y, 1.0f / way.z };
	stock::ray_hit best;

	best.near = ray.near;
	best.away = ray.far;

	for ( int32_t i = 0; i < scene.items.count ( ); i++ ) {

		const reference_ray_item& item = scene.items [ i ];
		float near = 0.0f;

		if ( !stock::rays_box ( item.box, from, inverse, best.away, near ) )
			continue;

		stock::vector3 gap = from - item.from;
		stock::vector3 start = { stock::dot ( item.back [ 0 ], gap ), stock::dot ( item.back [ 1 ], gap ), stock::dot ( item.back [ 2 ], gap ) };
		stock::vector3 toward = { stock::dot ( item.back [ 0 ], way ), stock::dot ( item.back [ 1 ], way ), stock::dot ( item.back [ 2 ], way ) };

		best.triangle = -1;
		stock::rays_walk ( item.mesh->tree, start, toward, best.away, reference_ray_meeting { *item.mesh, start, toward, best, ray.any } );

		if ( best.triangle < 0 )
			continue;

		hit = { i, best.triangle, best.away, best.u, best.v };

		if ( ray.any )
			return;

	}

}