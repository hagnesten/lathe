#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/shared/shared.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "physics/geometry/hulls/hulls.h"
#include "physics/geometry/meshes/meshes.h"

#define FORMING_FORMS_MOST 256

namespace play {

	struct forming_model {

		stock::text full;
		bool failed = false;
		stock::text problem;
		uint64_t hash = 0;
		stock::list < stock::vector3 > points;
		stock::list < int32_t > corners;

	};

	struct forming_form {

		uint64_t hash = 0;
		stock::vector3 scale;
		bool wrapped = false;
		stock::text problem;
		stock::shared < physics::mesh > ground;
		stock::shared < physics::hull > solid;

	};

	struct forming_shelf {

		stock::list < forming_model > models;
		stock::list < forming_form > forms;

	};

	struct forming_hold {

		stock::spin guard;
		stock::atomic < uint32_t > version;
		forming_shelf* open = nullptr;

	};

	extern forming_hold forming_now;

	uint32_t forming_version ( );

	uint64_t forming_hash ( const char* path );

	bool forming_find ( const char* path, stock::vector3 scale, bool wrapped, forming_form& out );

	void forming_forget ( const char* path );

	void forming_close ( );

	const forming_model& forming_model_of ( const char* path );

	void forming_read ( forming_model& made );

	void forming_make ( const forming_model& from, forming_form& made );

}