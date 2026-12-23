#include "world/streams/streams.h"
#include "world/cells/cells.h"
#include "world/layouts/own/own.h"
#include "world/lines/lines.h"
#include "world/schedule/schedule.h"
#include "stock/codecs/hashing/hashing.h"

stock::random_state world::stream_start ( const world& in, const stock::text& system, entity one ) {

	lathe::random_settings settings;
	lathe::net_entity shared;
	own_net_part part;
	stream_owner owner = stream_owner::SYSTEM;
	uint64_t key = 0;

	cells_resource ( in, in.types.random_settings, settings );

	if ( cells_read ( in, one, in.types.net_entity, shared ) && shared.id != 0 ) {

		owner = stream_owner::NETWORK_ID;
		key = shared.id;

	} else if ( cells_read ( in, one, in.types.net_part, part ) && part.id != 0 ) {

		owner = stream_owner::NETWORK_ID;
		key = part.id;

	} else if ( entities_alive ( in.entities, one ) ) {

		owner = stream_owner::SCENE_ID;
		key = scene_key ( in, one );

	}

	const uint64_t words [ 4 ] = { settings.seed, static_cast < uint64_t > ( schedule_tick_number ( in ) ), static_cast < uint64_t > ( owner ), key };

	return stock::random_seeded ( stock::hash_bytes ( words, sizeof ( words ) ), stock::hash_of ( system ) );

}