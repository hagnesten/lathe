#pragma once

#include "gpu/reference/objects/objects.h"
#include "gpu/rays/rays.h"
#include "shade/processor/state/state.h"
#include "stock/math/rays/rays.h"

namespace gpu {

	struct reference_ray_mesh {

		stock::list < stock::vector3 > points;
		stock::list < stock::ray_triangle > triangles;
		stock::ray_tree tree;

	};

	struct reference_ray_item {

		const reference_ray_mesh* mesh = nullptr;
		stock::vector3 back [ 3 ] = { };
		stock::vector3 from;
		stock::ray_box box;

	};

	struct reference_rays {

		reference_ray_mesh mesh;
		stock::list < reference_ray_item > items;

	};

	struct reference_ray_meeting {

		const reference_ray_mesh& mesh;
		stock::vector3 from;
		stock::vector3 way;
		stock::ray_hit& hit;
		bool any = false;

		bool operator ( ) ( int32_t triangle );

	};

	void* reference_ray_mesh_make ( void* native, const ray_mesh_native& from, const char* name, int64_t& scratch_bytes );

	void* reference_ray_scene_make ( void* native, int32_t most, const char* name, int64_t& scratch_bytes );

	void reference_rays_drop ( void* native, void* object );

	void reference_ray_mesh_build ( void* native, void* list, void* object, const ray_mesh_native& from, void* scratch );

	void reference_ray_item_write ( const ray_item_native& item, uint8_t* into );

	void reference_ray_scene_build ( void* native, void* list, void* object, void* items, int64_t offset, int32_t count, void* scratch );

	void reference_ray_mesh_run ( reference_rays& into, const ray_mesh_native& from );

	void reference_ray_scene_run ( reference_rays& into, const uint8_t* items, int32_t count );

	void reference_ray_trace ( const void* context, const shade::processor_ray& ray, shade::processor_ray_hit& hit );

}