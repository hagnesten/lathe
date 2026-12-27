#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "content/settings/defaults/defaults.h"
#include "models/model/model.h"

#define FITTING_FAN_MOST 512
#define FITTING_FAR_SMALL 64
#define FITTING_FAR_LARGE 128

namespace models {

	enum class fitting_origin : uint8_t {

		FILE,
		CENTER,
		BASE

	};

	struct fitting {

		float scale = 1.0f;
		stock::quaternion turn;
		fitting_origin origin = fitting_origin::FILE;
		float smooth = -1.0f;
		bool over = false;
		bool clips = true;
		float share = 1.0f;
		bool join = false;
		int32_t round = 0;
		bool faces = false;
		bool flakes = false;
		int32_t far = 0;

	};

	struct fitting_face {

		stock::vector3 facing;
		float angles [ 3 ] = { 0.0f, 0.0f, 0.0f };

	};

	struct fitting_split {

		stock::vector3 normal;
		int32_t next = -1;
		int32_t made = -1;

	};

	fitting fitting_of ( const stock::list < content::settled_setting >& settled );

	void fitting_apply ( model& made, const fitting& wanted );

	void fitting_place ( model& made, float scale, stock::quaternion turn, stock::vector3 offset );

	void fitting_place_nodes ( model& made, float scale, stock::quaternion turn, stock::vector3 offset );

	void fitting_place_channel ( model_channel& channel, bool root, float scale, stock::quaternion turn, stock::vector3 offset );

	void fitting_turn_over ( model& made );

	bool fitting_smooth ( model& made, float degrees );

	void fitting_faces ( const model& made, stock::list < fitting_face >& out );

	const float* fitting_position ( const model& made, int32_t vertex );

	int32_t fitting_order ( const model& made, int32_t a, int32_t b );

	void fitting_groups ( const model& made, stock::list < int32_t >& groups, stock::list < int32_t >& firsts, stock::list < int32_t >& corners );

	stock::vector3 fitting_normal ( const stock::list < fitting_face >& faces, const int32_t* corners, int32_t count, int32_t face, float limit );

	void fitting_spread ( model& made, const stock::list < int32_t >& sources, const stock::list < int32_t >& starts );

	void fitting_tangents ( model& made );

	stock::vector3 fitting_read ( const float* from );

	void fitting_write ( float* to, stock::vector3 value );

	void fitting_stretch ( stock::matrix4& at, float scale );

}