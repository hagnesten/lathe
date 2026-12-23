#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "stock/math/vectors/vectors.h"
#include "models/model/model.h"
#include "models/flesh/flesh.h"
#include "models/outfits/listing/listing.h"
#include "models/outfits/wearing/wearing.h"
#include "animation/skeletal/skeletons/skeletons.h"
#include "animation/skeletal/anatomy/anatomy.h"
#include "animation/skeletal/touching/touching.h"
#include "animation/skeletal/faces/faces.h"
#include "animation/skeletal/mirroring/mirroring.h"
#include "animation/skeletal/packing/packing.h"
#include "animation/skeletal/machines/machines.h"
#include "animation/skeletal/motions/motions.h"

#define SHELF_MODELS_MOST 256
#define SHELF_MODELS_FULL 192
#define SHELF_FILE_MOST 268435456
#define SHELF_MACHINES_MOST 256
#define SHELF_RAGDOLLS_MOST 256
#define SHELF_WIRINGS_MOST 256
#define SHELF_ROVINGS_MOST 256
#define SHELF_STANCES_MOST 256
#define SHELF_LEAN 0.5f
#define SHELF_ROOT_MOST 2048

namespace animation {

	struct shelf_bone {

		int32_t joint = -1;
		int32_t child = -1;
		stock::vector3 low;
		stock::vector3 high;
		int32_t points = 0;

	};

	struct shelf_face {

		face_map map;
		stock::list < face_reach > from;
		bool own = false;

	};

	struct shelf_model {

		stock::text path;
		stock::text full;
		bool failed = false;
		stock::text problem;
		skeleton bones;
		stock::list < models::model_clip > clips;
		pose rest;
		stock::list < packed_clip > packed;
		stock::list < pose > held;
		stock::list < models::model_skin > skins;
		stock::list < shelf_bone > sizes;
		stock::list < stock::matrix4 > rest_worlds;
		int32_t motion_root = -1;
		anatomy body;
		touch_shape shape;
		stock::list < mirror_link > mirrors;
		stock::text body_full;
		uint64_t body_stamp = 0;
		stock::text body_problem;
		stock::list < shelf_face > faces;
		int32_t clips_own = 0;
		stock::list < float > clip_lengths;
		motion_set motions;
		stock::text motions_full;
		uint64_t motions_stamp = 0;
		stock::text motions_problem;
		models::flesh flesh;
		stock::text flesh_full;
		uint64_t flesh_stamp = 0;
		stock::text flesh_problem;
		models::outfit outfit;
		models::outfit_worn worn;
		stock::text outfit_problem;

	};

	struct shelf_source {

		stock::text full;
		uint64_t stamp = 0;

	};

	struct shelf_machine {

		stock::text path;
		stock::text full;
		bool failed = false;
		stock::text problem;
		machine made;
		stock::list < shelf_source > sources;

	};

	struct shelf_ragdoll;

	struct shelf_wiring;

	struct shelf_roving;

	struct shelf_stances;

	struct shelf {

		stock::text root;
		packing_limits limits;
		stock::list < shelf_model* > models;
		stock::list < shelf_machine* > machines;
		stock::list < shelf_ragdoll* > ragdolls;
		stock::list < shelf_wiring* > wirings;
		stock::list < shelf_roving* > rovings;
		stock::list < shelf_stances* > stances;

	};

	struct shelf_hold {

		shelf* open = nullptr;
		stock::spin guard;
		char root [ SHELF_ROOT_MOST ] = { };
		int32_t root_size = 0;

	};

	extern shelf_hold shelf_now;

	void shelf_open ( const stock::text& root );

	void shelf_close ( );

	void shelf_drop ( );

	bool shelf_root_keep ( const stock::text& root );

	void shelf_root ( const stock::text& root );

	shelf& shelf_get ( );

	stock::text shelf_full ( const char* path );

	stock::text shelf_beside ( const stock::text& path, const char* ending );

	bool shelf_body ( const stock::text& full, const skeleton& bones, anatomy& out, uint64_t& stamp, stock::text& why );

	bool shelf_motions ( const stock::text& full, motion_set& out, uint64_t& stamp, stock::text& why );

	bool shelf_flesh ( const models::model& from, shelf_model& made );

	bool shelf_face_fit ( const anatomy& body, const skeleton& from, int32_t head, const stock::list < models::model_clip >& clips, const skeleton& to, face_plan& out, shelf_face& face, stock::text& why );

	bool shelf_borrow ( const shelf_model& into, const anatomy& body, const stock::text& path, stock::list < models::model_clip >& out, shelf_face& face, stock::text& why );

	void shelf_clips_borrow ( shelf_model& made );

	const shelf_face* shelf_face_find ( const shelf_model& in, const char* path );

	stock::text shelf_path ( const char* path );

	const shelf_model* shelf_model_find ( const char* path );

	bool shelf_model_load ( shelf_model& made );

	void shelf_sizes ( const models::model& from, shelf_model& made );

	int32_t shelf_motion_root ( const shelf_model& made );

	bool shelf_moves ( const shelf_model& made, int32_t joint );

	const shelf_machine* shelf_machine_find ( const char* path );

	bool shelf_machine_read ( const char* path, int32_t depth, machine& out, stock::list < shelf_source >& sources, stock::text& why );

	bool shelf_machine_save ( const char* path, const machine& made, stock::text& why );

	const shelf_ragdoll* shelf_ragdoll_find ( const shelf_model& model, const char* path );

	template < typename type, typename wanted >
	void shelf_remove ( stock::list < type* >& from, wanted unwanted ) {

		int32_t at = 0;

		for ( type* one : from ) {

			if ( unwanted ( *one ) ) {

				stock::destruct ( one );
				stock::release ( one );

				continue;

			}

			from [ at++ ] = one;

		}

		from.cut ( at );

	}

	void shelf_forget ( const char* path );

	void shelf_spare ( const stock::list < stock::text >& worn );

	bool shelf_refresh ( const char* path );

	int32_t shelf_clip_find ( const shelf_model& in, const char* name );

	int32_t shelf_track_find ( const packed_clip& in, int32_t node, int32_t path );

}