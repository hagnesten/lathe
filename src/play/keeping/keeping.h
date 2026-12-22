#pragma once

#include "stock/essentials/integers/integers.h"
#include "stock/strings/text/text.h"
#include "content/holding/holding.h"
#include "play/hearing/hearing.h"
#include "play/perusing/perusing.h"
#include "sdk/lathe/lathe.h"
#include "world/world/world.h"

#define KEEPING_FILE_MOST 67108864ll
#define KEEPING_SCENE ".scene"

namespace play {

	struct keeping_state {

		const hearing_state* heard = nullptr;
		perusal files;

	};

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

	uint32_t keeping_ask ( void* keeper, world::world& in, uint64_t key, lathe::asset_verb verb );

	const uint8_t* keeping_read ( void* keeper, world::world& in, uint64_t key, int64_t& size );

	void keeping_frame ( );

}