#include "graphics/stills/developing/developing.h"

#include "graphics/canvas/canvas.h"
#include "graphics/skies/skies.h"
#include "graphics/stills/gathering/gathering.h"
#include "graphics/stills/scenes/scenes.h"
#include "stock/memory/allocator/allocator.h"

void graphics::developing_scene ( const still_order& order, const scene_view& view, const stock::text& root, const still_shot& shot, still_scene& scene, path_settings& how ) {

	how.width = shot.width;
	how.height = shot.height;
	how.samples = order.samples;
	how.bounces = order.bounces;
	scene.root = root;
	scenes_begin ( scene, view.light, view.view_projection );
	scene.clear = { view.clear [ 0 ], view.clear [ 1 ], view.clear [ 2 ] };

	for ( const mesh_item& item : view.items ) {

		if ( !item.laid ) {

			scenes_item ( scene, item );

			continue;

		}

		mesh_item plain = item;

		plain.file = item.laid_from;
		scenes_item ( scene, plain );

	}

	if ( view.standing )
		scenes_batch ( scene, *view.standing );

}

void graphics::developing_problems ( still_order& order, const still_scene& scene ) {

	for ( const stock::text& problem : scene.problems )
		order.problems.push ( problem );

}

bool graphics::developing_trace ( still_order& order, const scene_view& view, const stock::text& root, still_shot& into ) {

	still_scene scene;
	path_settings how;

	developing_scene ( order, view, root, into, scene, how );

	bool fine = scenes_end ( scene ) && paths_draw ( scene, how, *order.crew, into.light );

	developing_problems ( order, scene );

	return fine;

}

bool graphics::developing_begin ( still_order& order, const scene_view& view, const stock::text& root, still_shot& into ) {

	into.gathering = stock::create < still_gathering > ( );
	developing_scene ( order, view, root, into, into.gathering->scene, into.gathering->how );

	bool fine = scenes_end ( into.gathering->scene ) && into.light.create ( into.width, into.height, image::layout::RGBA32F );

	developing_problems ( order, into.gathering->scene );

	return fine && gathering_start ( *into.gathering );

}

bool graphics::developing_show ( gpu::device on, gpu::commands list, still_shot& shot ) {

	if ( !shot.shown.value ) {

		gpu::texture_desc desc;

		desc.width = shot.width;
		desc.height = shot.height;
		desc.pixels = gpu::format::RGBA16_FLOAT;
		desc.uses = GPU_TEXTURE_SAMPLED | GPU_TEXTURE_COPY_TARGET | GPU_TEXTURE_COPY_SOURCE;
		desc.name = "traced light";
		shot.shown = gpu::texture_make ( on, desc );

	}

	return shot.shown.value && skies_upload ( list, shot.shown, 0, shot.light );

}

bool graphics::developing_take ( still_order& order, gpu::device on, gpu::commands list, const scene_view& view, const stock::text& root, int32_t width, int32_t height, gpu::texture& light ) {

	for ( still_shot& one : order.shots ) {

		if ( one.camera != view.camera || one.width != width || one.height != height )
			continue;

		bool newer = one.gathering && gathering_read ( *one.gathering, one.seen, one.light );
		bool fine = ( one.shown.value && !newer ) || developing_show ( on, list, one );

		light = one.shown;

		return fine;

	}

	still_shot& made = order.shots.push ( still_shot ( ) );

	made.camera = view.camera;
	made.width = width;
	made.height = height;

	bool fine = ( order.slowly ? developing_begin ( order, view, root, made ) : developing_trace ( order, view, root, made ) ) && developing_show ( on, list, made );

	light = made.shown;

	return fine;

}

int32_t graphics::developing_gathered ( const still_order& order ) {

	int32_t least = order.shots.empty ( ) ? 0 : order.samples;

	for ( const still_shot& one : order.shots )
		least = stock::min ( least, one.seen );

	return least;

}

bool graphics::developing_done ( const still_order& order ) {

	return developing_gathered ( order ) >= order.samples;

}

void graphics::developing_copy ( const still_order& from, still_order& out ) {

	out.samples = from.samples;
	out.bounces = from.bounces;
	out.crew = from.crew;

	for ( const still_shot& one : from.shots ) {

		still_shot& made = out.shots.push ( still_shot ( ) );

		made.camera = one.camera;
		made.width = one.width;
		made.height = one.height;
		made.light = one.light;

	}

}

void graphics::developing_end ( still_order& order, gpu::device on ) {

	for ( still_shot& one : order.shots ) {

		if ( one.shown.value )
			gpu::texture_destroy ( on, one.shown );

		stock::destroy ( one.gathering );

	}

	order.shots.clear ( );

}