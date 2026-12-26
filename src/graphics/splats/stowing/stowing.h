#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/containers/list/list.h"
#include "stock/strings/names/names.h"
#include "stock/strings/text/text.h"
#include "gpu/device/device.h"
#include "gpu/pipelines/pipelines.h"
#include "gpu/resources/resources.h"
#include "graphics/sampling/sampling.h"
#include "graphics/splats/veils/veils.h"
#include "models/splats/cloud/cloud.h"
#include "os/threading/locks/locks.h"
#include "os/threading/threads/threads.h"

#define STOWING_ORDERS 4
#define STOWING_REST 600
#define STOWING_BINDINGS 3
#define STOWING_ITEMS ( STOWING_BINDINGS + MESH_MATERIAL_PICTURES + 2 )
#define STOWING_LOOKS 3
#define STOWING_NEAR 0.9999f
#define STOWING_SAME 0.99999994f

namespace graphics {

	struct mesh_drawer;

	struct splat_item {

		stock::name file;
		float model [ 16 ] = { 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f };
		float color [ 4 ] = { 1.0f, 1.0f, 1.0f, 1.0f };
		float size = 1.0f;
		float dot = 0.0f;
		float bright = 1.0f;
		int32_t bands = 3;

	};

	struct splat_scene {

		const stock::list < splat_item >* items = nullptr;
		veil_picture* veil = nullptr;
		float width = 1.0f;
		float height = 1.0f;

	};

	enum class splat_step : int32_t {

		ASKED,
		READ,
		SENT,
		FAILED

	};

	struct splat_order {

		gpu::buffer buffer;
		gpu::bind_set set;
		uint32_t* into = nullptr;
		float toward [ 3 ] = { };
		uint64_t used = 0;
		bool wanted = false;
		bool busy = false;
		bool ready = false;

	};

	struct splat_file {

		stock::name path;
		stock::text full;
		splat_step step = splat_step::ASKED;
		bool busy = false;
		bool again = false;
		stock::text problem;
		models::splat_cloud cloud;
		stock::list < float > places;
		int32_t count = 0;
		gpu::buffer dots;
		gpu::buffer terms;
		splat_order orders [ STOWING_ORDERS ];
		int64_t used = 0;

	};

	struct splat_state {

		os::thread thread;
		os::lock guard;
		os::signal work;
		os::signal rest;
		stock::list < splat_file* > files;
		bool running = false;
		bool stopping = false;
		int64_t turn = 0;
		gpu::bind_layout layout;
		int32_t bindings [ STOWING_BINDINGS ] = { };
		uint64_t loads = 0;
		bool failed = false;
		gpu::shader vertex;
		gpu::shader pixels [ STOWING_LOOKS ];
		sampled_pipeline looks [ STOWING_LOOKS ];
		gpu::buffer corners;
		bool cornered = false;
		veil_drawer veils;

	};

	splat_file* stowing_find ( splat_state& state, stock::name path );

	bool stowing_apart ( const mesh_drawer& drawer );

	void stowing_ask ( mesh_drawer& drawer, stock::name path );

	bool stowing_upload ( mesh_drawer& drawer, gpu::commands list );

	bool stowing_send ( mesh_drawer& drawer, gpu::commands list, splat_file& one );

	void stowing_plain ( const mesh_drawer& drawer, gpu::bind_item* out );

	bool stowing_orders ( mesh_drawer& drawer, splat_file& one );

	void stowing_drop ( mesh_drawer& drawer, splat_file& one );

	void stowing_rest ( splat_state& state, splat_file& one );

	int32_t stowing_reload ( mesh_drawer& drawer, const stock::text& full );

	const splat_order* stowing_order ( mesh_drawer& drawer, splat_file& one, const float* toward );

	void stowing_load ( splat_file& one );

	void stowing_work ( void* given );

	void stowing_end ( mesh_drawer& drawer );

}