#include "play/keeping/keeping.h"
#include "content/kinds/kinds.h"
#include "content/links/links.h"
#include "content/packs/mounting/mounting.h"
#include "graphics/pictures/pictures.h"
#include "image/decoding/decoding.h"
#include "models/loading/loading.h"
#include "models/model/model.h"
#include "os/time/clock/clock.h"
#include "sound/formats/reading/reading.h"
#include "sound/songs/notes/notes.h"
#include "sound/sources/clip/clip.h"
#include "sound/sources/sets/sets.h"
#include "sound/tones/tone/tone.h"
#include "sound/tracked/module/module.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"
#include "world/assets/assets.h"

constinit const content::held_kind play::keeping_pictures = { keeping_picture_make, nullptr, keeping_picture_drop };
constinit const content::held_kind play::keeping_models = { keeping_model_make, keeping_model_twin, keeping_model_drop };
constinit const content::held_kind play::keeping_sounds = { keeping_sound_make, nullptr, keeping_sound_drop };
constinit const content::held_kind play::keeping_lists = { keeping_list_make, nullptr, keeping_list_drop };

bool play::keeping_picture_make ( const stock::text& path, content::held_made& out ) {

	graphics::picture_load* made = stock::create < graphics::picture_load > ( stock::memory_tag::ASSETS );

	made->path = path;
	made->fine = graphics::pictures_load ( path, PICTURES_FULL_SIDE, made->width, made->height, made->pixels );
	out.data = made;

	if ( !made->fine )
		out.why = stock::writer ( ).add ( path ).add ( " is not a picture Lathe reads" ).take ( );

	return made->fine;

}

void play::keeping_picture_drop ( void* data ) {

	stock::destroy ( static_cast < graphics::picture_load* > ( data ) );

}

bool play::keeping_model_make ( const stock::text& path, content::held_made& out ) {

	models::model* made = stock::create < models::model > ( stock::memory_tag::ASSETS );
	bool fine = models::model_load ( path, *made, out.why );

	out.data = made;
	out.takes = made->clips.empty ( ) && made->skins.empty ( ) ? 1 : 2;

	return fine;

}

void* play::keeping_model_twin ( const void* data ) {

	models::model* made = stock::create < models::model > ( stock::memory_tag::ASSETS );

	*made = *static_cast < const models::model* > ( data );

	return made;

}

void play::keeping_model_drop ( void* data ) {

	stock::destroy ( static_cast < models::model* > ( data ) );

}

bool play::keeping_sound_make ( const stock::text& path, content::held_made& out ) {

	stock::list < uint8_t > bytes;

	if ( content::mounting_load ( path, bytes ) != os::file_error::NONE )
		return false;

	if ( sound::notes_known ( path ) || sound::tracked_known ( path ) )
		return true;

	sound::clip* made = stock::create < sound::clip > ( stock::memory_tag::SOUND );

	out.data = made;

	return sound::reading_clip ( bytes.data ( ), bytes.count ( ), *made, out.why );

}

void play::keeping_sound_drop ( void* data ) {

	stock::destroy ( static_cast < sound::clip* > ( data ) );

}

bool play::keeping_list_make ( const stock::text& path, content::held_made& out ) {

	stock::list < uint8_t > bytes;
	stock::list < content::link_mention > mentions;
	int64_t size = 0;

	if ( content::mounting_size ( path, size ) != os::file_error::NONE || size > KEEPING_FILE_MOST || content::mounting_load ( path, bytes ) != os::file_error::NONE )
		return false;

	content::links_mentions ( bytes.data ( ), bytes.count ( ), false, mentions );

	stock::text here = stock::path_parent ( path );

	for ( const content::link_mention& mention : mentions ) {

		const content::held_kind* kind = mention.words.ends ( KEEPING_SCENE ) ? nullptr : keeping_kind ( mention.words );

		for ( stock::text folder = here; kind && !folder.empty ( ); folder = stock::path_parent ( folder ) ) {

			stock::text whole = stock::path_join ( folder, mention.words );

			if ( content::mounting_exists ( keeping_file ( whole ) ) ) {

				content::held_need need;

				need.path = whole;
				need.kind = kind;
				out.needs.push ( need );

				break;

			}

			if ( stock::path_parent ( folder ) == folder )
				break;

		}

	}

	return true;

}

void play::keeping_list_drop ( void* data ) {

	LATHE_CHECK ( data == nullptr );

}

stock::text play::keeping_file ( const stock::text& path ) {

	stock::text file;
	stock::text part;

	image::decoding_split ( path, file, part );

	return file;

}

const content::held_kind* play::keeping_kind ( const stock::text& path ) {

	stock::text file = keeping_file ( path );
	content::asset_kind kind = content::kinds_of ( file );

	if ( kind == content::asset_kind::PICTURE )
		return &keeping_pictures;

	if ( kind == content::asset_kind::MODEL )
		return &keeping_models;

	if ( sound::sets_known ( file ) || sound::tone_known ( file ) )
		return &keeping_lists;

	if ( kind == content::asset_kind::SOUND )
		return &keeping_sounds;

	content::link_role role = content::links_role ( file );

	if ( role == content::link_role::OTHER )
		return &perusing_kind;

	return role == content::link_role::DATA ? &keeping_lists : nullptr;

}

uint32_t play::keeping_ask ( void* keeper, world::world& in, uint64_t key, lathe::asset_verb verb ) {

	keeping_state& state = *static_cast < keeping_state* > ( keeper );
	const void* owner = state.heard;

	if ( verb == lathe::asset_verb::LEFT )
		return static_cast < uint32_t > ( content::holding_left ( owner ) );

	stock::text path ( world::assets_path ( in, key ) );

	if ( path.empty ( ) )
		return static_cast < uint32_t > ( lathe::asset_state::MISSING );

	stock::text full = hearing_path ( *state.heard, path );
	const content::held_kind* kind = keeping_kind ( path );
	content::held_state now = content::held_state::ABSENT;

	if ( verb == lathe::asset_verb::DROP )
		perusing_forget ( state.files, full );

	if ( !kind )
		return static_cast < uint32_t > ( content::mounting_exists ( full ) ? lathe::asset_state::READY : lathe::asset_state::MISSING );

	if ( verb == lathe::asset_verb::DROP )
		content::holding_let_go ( full, owner, os::clock_now ( ) );
	else if ( verb == lathe::asset_verb::LOAD )
		now = content::holding_ask ( full, *kind, owner );
	else
		now = content::holding_state ( full );

	switch ( now ) {

		case content::held_state::WAITING:
			return static_cast < uint32_t > ( lathe::asset_state::LOADING );

		case content::held_state::READY:
			return static_cast < uint32_t > ( lathe::asset_state::READY );

		case content::held_state::FAILED:
			return static_cast < uint32_t > ( lathe::asset_state::MISSING );

		default:
			return static_cast < uint32_t > ( lathe::asset_state::ABSENT );

	}

}

const uint8_t* play::keeping_read ( void* keeper, world::world& in, uint64_t key, int64_t& size ) {

	keeping_state& state = *static_cast < keeping_state* > ( keeper );
	stock::text path ( world::assets_path ( in, key ) );

	size = 0;

	if ( path.empty ( ) )
		return nullptr;

	return perusing_read ( state.files, hearing_path ( *state.heard, path ), keeping_kind ( path ) == &perusing_kind, size );

}

void play::keeping_frame ( ) {

	content::holding_tick ( os::clock_now ( ) );

}