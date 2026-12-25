#pragma once

#include "graphics/stills/scenes/scenes.h"
#include "image/picture/picture.h"
#include "jobs/loops/loops.h"
#include "jobs/pool/pool.h"
#include "stock/math/vectors/vectors.h"
#include "stock/numbers/random/random.h"
#include "stock/threading/atomic/atomic.h"

#define PATHS_ACROSS 33
#define PATHS_SURE_BOUNCES 3
#define PATHS_NUDGE 0.0001f
#define PATHS_LEAST_ROUGH 0.04f

namespace graphics {

	struct path_settings {

		int32_t width = 1920;
		int32_t height = 1080;
		int32_t samples = 256;
		int32_t bounces = 8;
		uint64_t seed = 1;
		const stock::atomic < int32_t >* stopping = nullptr;

	};

	struct path_place {

		stock::vector3 at;
		stock::vector3 behind;
		stock::vector3 faces;
		stock::vector3 normal;
		stock::vector3 seen;
		still_surface surface;
		stock::vector3 again;
		float mirrors = 0.5f;
		bool inside = false;

	};

	struct path_light {

		stock::vector3 toward;
		stock::vector3 color;
		float away = RAYS_FAR;
		uint32_t casters = 0;

	};

	struct path_step {

		stock::vector3 way;
		stock::vector3 share;
		bool mirrored = false;

	};

	struct path_rows {

		const still_scene* scene = nullptr;
		const path_settings* how = nullptr;
		const stock::vector2* strengths = nullptr;
		image::picture* into = nullptr;
		bool matte = false;

		void operator ( ) ( const jobs::piece& part ) const;

	};

	struct path_nearest {

		const still_scene& scene;
		stock::vector3 from;
		stock::vector3 way;
		stock::ray_hit& hit;
		stock::random_state& random;

		bool operator ( ) ( int32_t triangle );

	};

	struct path_blocked {

		const still_scene& scene;
		stock::vector3 from;
		stock::vector3 way;
		uint32_t casters = 0;
		stock::ray_hit& hit;
		stock::random_state& random;

		bool operator ( ) ( int32_t triangle );

	};

	float paths_most ( stock::vector3 of );

	void paths_across ( stock::vector3 n, stock::vector3& x, stock::vector3& y );

	stock::vector3 paths_fresnel ( const still_surface& surface, float along );

	stock::vector3 paths_shade ( const path_place& place, stock::vector3 toward );

	stock::vector3 paths_sky ( const mesh_light& light, stock::vector3 way, bool matte );

	stock::vector3 paths_sun_disc ( const mesh_light& light, stock::vector3 way );

	bool paths_open ( const still_scene& scene, const path_place& place, const path_light& light, stock::random_state& random );

	float paths_lamp_fade ( const mesh_lamp& lamp, stock::vector3 toward, float away );

	bool paths_lamp_point ( const mesh_lamp& lamp, stock::vector3 at, stock::random_state& random, path_light& out );

	stock::vector3 paths_direct ( const still_scene& scene, const path_place& place, stock::random_state& random );

	stock::vector3 paths_bumped ( const still_scene& scene, const stock::ray_triangle& one, const stock::ray_hit& hit, stock::vector2 uv, stock::vector3 smooth );

	bool paths_through ( const path_place& place, stock::random_state& random, path_step& out );

	stock::vector3 paths_half ( stock::vector3 seen, float rough, stock::random_state& random );

	bool paths_turn ( const path_place& place, stock::random_state& random, path_step& out );

	bool paths_meet ( const still_scene& scene, const stock::vector2* strengths, stock::vector3 from, stock::vector3 way, stock::random_state& random, path_place& out );

	stock::vector3 paths_follow ( const path_rows& of, stock::vector3 from, stock::vector3 way, stock::random_state& random );

	void paths_strengths ( stock::vector2* out );

	bool paths_draw ( const still_scene& scene, const path_settings& how, jobs::pool& on, image::picture& out );

}