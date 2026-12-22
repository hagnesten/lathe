#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/containers/shared/shared.h"
#include "stock/math/vectors/vectors.h"
#include "stock/strings/text/text.h"
#include "stock/threading/atomic/atomic.h"
#include "physics/geometry/hulls/hulls.h"
#include "physics/geometry/meshes/meshes.h"
#include "physics/geometry/splits/splits.h"
#include "physics/soft/filling/filling.h"
#include "physics/soft/weaving/weaving.h"

#define FORMING_FORMS_MOST 256

namespace play {

	enum class forming_kind : uint8_t {

		GROUND = 0,
		WRAP = 1,
		PIECES = 2

	};

	struct forming_want {

		forming_kind kind = forming_kind::GROUND;
		physics::split_settings split;

		bool operator== ( const forming_want& other ) const = default;

	};

	struct forming_model {

		stock::text full;
		bool failed = false;
		stock::text problem;
		uint64_t hash = 0;
		stock::list < stock::vector3 > points;
		stock::list < stock::vector2 > pictures;
		stock::list < int32_t > corners;

	};

	struct forming_form {

		uint64_t hash = 0;
		stock::vector3 scale;
		forming_want want;
		stock::text problem;
		stock::shared < physics::mesh > ground;
		stock::list < physics::hull > solids;

	};

	enum class soft_kind : uint8_t {

		CLOTH = 0,
		BALL = 1,
		BOX = 2,
		MODEL = 3

	};

	struct forming_weave {

		soft_kind kind = soft_kind::CLOTH;
		stock::vector3 size;
		int32_t columns = 1;
		int32_t rows = 1;
		stock::vector3 scale;
		physics::fabric how;
		physics::jelly inside;

		bool operator== ( const forming_weave& other ) const = default;

	};

	struct forming_cloth {

		uint64_t model = 0;
		uint64_t shape = 0;
		uint64_t torn = 0;
		forming_weave want;
		stock::text problem;
		stock::shared < physics::soft_form > form;

	};

	struct forming_shelf {

		stock::list < forming_model > models;
		stock::list < forming_form > forms;
		stock::list < forming_cloth > cloths;

	};

	struct forming_hold {

		stock::spin guard;
		stock::atomic < uint32_t > version;
		forming_shelf* open = nullptr;

	};

	extern forming_hold forming_now;

	uint32_t forming_version ( );

	uint64_t forming_hash ( const char* path );

	bool forming_find ( const char* path, stock::vector3 scale, const forming_want& want, forming_form& out );

	void forming_take ( const forming_model& from, stock::vector3 scale, const forming_want& want, forming_form& out );

	bool forming_find_cloth ( const char* path, const forming_weave& want, forming_cloth& out );

	bool forming_tear_cloth ( const physics::soft_rips& rips, forming_cloth& cloth );

	bool forming_known_cloth ( forming_cloth& out );

	void forming_keep_cloth ( const forming_cloth& made );

	void forming_fill_body ( const forming_model* from, forming_cloth& made );

	void forming_weave_cloth ( const forming_model* from, forming_cloth& made );

	void forming_forget ( const char* path );

	void forming_close ( );

	const forming_model& forming_model_of ( const char* path );

	void forming_read ( forming_model& made );

	void forming_make ( const forming_model& from, forming_form& made );

	void forming_split ( const forming_model& from, forming_form& made );

}