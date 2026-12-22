#include "ship/fetching/fetching.h"
#include "os/files/files/files.h"
#include "os/files/folders/folders.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/paths/paths.h"
#include "stock/strings/writer/writer.h"

const ship::manifest_pack* ship::fetching_next ( const player_state& state, int32_t part ) {

	for ( const manifest_pack& one : state.game.packs )
		if ( content::parts_find ( state.game.parts, one.part ) == part && one.number == state.parts [ part ].packs )
			return &one;

	return nullptr;

}

int64_t ship::fetching_size ( const player_state& state, int32_t part, bool got ) {

	const player_part& there = state.parts [ part ];
	int64_t total = 0;

	for ( const manifest_pack& one : state.game.packs )
		if ( content::parts_find ( state.game.parts, one.part ) == part && ( !got || one.number < there.packs ) )
			total += one.size;

	return total + ( got && there.coming && fetching_next ( state, part ) ? there.coming->got.load ( ) : 0 );

}

stock::text ship::fetching_folder ( player_state& state ) {

	stock::text beside = stock::path_join ( state.folder, PARTS_FOLDER );
	stock::text probe = stock::path_join ( beside, FETCHING_TRY );

	if ( os::folder_ready ( beside ) && os::file_save ( probe, "", 0 ) == os::file_error::NONE ) {

		os::file_remove ( probe );

		return beside;

	}

	return state.parts_own;

}

bool ship::fetching_begin ( player_state& state, int32_t part ) {

	player_part& there = state.parts [ part ];
	const manifest_pack* next = fetching_next ( state, part );
	content::wanted_file wanted;

	if ( !next || !state.fetches )
		return false;

	there.wanted = true;
	there.told = false;

	if ( there.coming && there.coming->stage.load ( ) == static_cast < int32_t > ( content::download_stage::COMING ) )
		return true;

	stock::text folder = fetching_folder ( state );

	if ( state.game.host.empty ( ) || folder.empty ( ) ) {

		there.failed = true;
		there.wanted = false;

		return false;

	}

	if ( !there.coming )
		there.coming = stock::create < content::download > ( stock::memory_tag::ASSETS );

	wanted.path = player_pack ( folder, next->part, next->number );
	wanted.address = content::web_join ( state.game.host, stock::path_name ( wanted.path ) );
	wanted.size = next->size;
	stock::bytes_copy ( wanted.sum, next->sum, MANIFEST_SUM );
	there.asked = next->number;

	return content::download_begin ( *there.coming, wanted );

}

void ship::fetching_step ( player_state& state, stock::writer& said ) {

	for ( int32_t i = 0; i < state.parts.count ( ); i++ ) {

		player_part& there = state.parts [ i ];
		const manifest_pack* next = fetching_next ( state, i );

		if ( !there.coming || !there.wanted )
			continue;

		content::download_stage stage = static_cast < content::download_stage > ( there.coming->stage.load ( ) );

		if ( stage == content::download_stage::COMING )
			continue;

		if ( stage == content::download_stage::FAILED || ( stage == content::download_stage::READY && next && next->number == there.asked && there.told ) ) {

			there.failed = true;
			there.wanted = false;

			if ( stage == content::download_stage::FAILED )
				said.add ( said.empty ( ) ? "" : "; " ).add ( "the part " ).add ( state.game.parts [ i ].name ).add ( " did not come: " ).add ( there.coming->why );

			continue;

		}

		if ( !next )
			there.wanted = false;
		else if ( stage == content::download_stage::STOPPED || next->number > there.asked )
			fetching_begin ( state, i );
		else
			state.parts_looked = 0;

	}

}
int64_t ship::fetching_ask ( void* packer, const char* name, lathe::part_verb verb ) {

	player_state& state = *static_cast < player_state* > ( packer );
	int32_t part = content::parts_find ( state.game.parts, stock::text ( name ) );

	if ( part < 0 )
		return verb == lathe::part_verb::STATE || verb == lathe::part_verb::FETCH ? static_cast < int64_t > ( lathe::part_state::FAILED ) : 0;

	player_part& there = state.parts [ part ];

	if ( verb == lathe::part_verb::SIZE || verb == lathe::part_verb::GOT )
		return fetching_size ( state, part, verb == lathe::part_verb::GOT );

	if ( verb == lathe::part_verb::STOP ) {

		if ( there.coming )
			there.coming->stop.store ( 1 );

		there.wanted = false;
		there.failed = false;

		return 0;

	}

	if ( verb == lathe::part_verb::FETCH && !there.wanted && !there.failed )
		fetching_begin ( state, part );

	return static_cast < int64_t > ( there.wanted ? lathe::part_state::COMING : there.packs > 0 ? lathe::part_state::READY : there.failed ? lathe::part_state::FAILED : lathe::part_state::ABSENT );

}

void ship::fetching_close ( player_state& state ) {

	for ( player_part& one : state.parts )
		if ( one.coming )
			one.coming->stop.store ( 1 );

	for ( player_part& one : state.parts )
		if ( one.coming )
			stock::destroy ( one.coming );

	state.parts.clear ( );

}