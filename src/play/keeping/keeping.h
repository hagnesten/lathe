#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "content/holding/holding.h"
#include "sdk/lathe/lathe.h"
#include "world/world/world.h"

#define KEEPING_FILE_MOST 67108864ll
#define KEEPING_SCENE ".scene"

namespace play {

	extern const content::held_kind keeping_pictures;

	extern const content::held_kind keeping_models;

	extern const content::held_kind keeping_sounds;

	extern const content::held_kind keeping_lists;

	bool keeping_picture_make ( const stock::text& path, content::held_made& out );

	void keeping_picture_drop ( void* data );

	bool keeping_model_make ( const stock::text& path, content::held_made& out );

	void* keeping_model_twin ( const void* data );

	void keeping_model_drop ( void* data );

	bool keeping_sound_make ( const stock::text& path, content::held_made& out );

	void keeping_sound_drop ( void* data );

	bool keeping_list_make ( const stock::text& path, content::held_made& out );

	void keeping_list_drop ( void* data );

	stock::text keeping_file ( const stock::text& path );

	const content::held_kind* keeping_kind ( const stock::text& path );

	uint32_t keeping_ask ( void* listener, world::world& in, uint64_t key, lathe::asset_verb verb );

	void keeping_frame ( );

}