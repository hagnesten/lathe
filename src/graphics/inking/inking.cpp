#include "graphics/inking/inking.h"
#include "graphics/pictures/pictures.h"
#include "content/packs/mounting/mounting.h"
#include "ink/painting/painting.h"
#include "ink/svg/svg.h"
#include "os/threading/address_wait/address_wait.h"
#include "stock/math/scalar/scalar.h"
#include "stock/essentials/basics/basics.h"

bool graphics::inking_fits ( const stock::text& path ) {

	return path.size ( ) > 4 && stock::equal_folded ( path.get ( ) + path.size ( ) - 4, ".svg" );

}

int32_t graphics::inking_side ( float asked, int32_t have ) {

	int32_t side = INKING_LEAST;

	while ( side < INKING_MOST && static_cast < float > ( side ) < asked )
		side = side % 3 == 0 ? side / 3 * 4 : side / 2 * 3;

	return side > have || side * INKING_SHRINK < have ? side : have;

}

void graphics::inking_ask ( picture_slot& slot, float width, float height, const float* window ) {

	if ( !slot.inked )
		return;

	float across = window && window [ 2 ] > 0.0f ? window [ 2 ] : 1.0f;
	float down = window && window [ 3 ] > 0.0f ? window [ 3 ] : 1.0f;

	slot.asked = stock::max ( slot.asked, stock::max ( stock::abs ( width ) / across, stock::abs ( height ) / down ) );

}

void graphics::inking_ask_mesh ( picture_slot& slot, const float* points, const float* corners, int32_t count, float scale ) {

	if ( !slot.inked )
		return;

	for ( int32_t i = 0; i + 1 < count; i++ ) {

		if ( i % 3 == 2 )
			continue;

		float px = points [ i * 2 + 2 ] - points [ i * 2 ];
		float py = points [ i * 2 + 3 ] - points [ i * 2 + 1 ];
		float ux = corners [ i * 2 + 2 ] - corners [ i * 2 ];
		float uy = corners [ i * 2 + 3 ] - corners [ i * 2 + 1 ];
		float far = stock::sqrt ( ux * ux + uy * uy );

		if ( far > 0.0001f )
			slot.asked = stock::max ( slot.asked, stock::sqrt ( px * px + py * py ) * scale / far );

	}

}

void graphics::inking_run ( void* given ) {

	ink_desk& desk = *static_cast < ink_desk* > ( given );
	uint32_t seen = 0;

	while ( desk.stopping.load ( ) == 0 ) {

		if ( desk.turn.load ( ) == seen ) {

			os::address_wait ( desk.turn, seen );

			continue;

		}

		seen = desk.turn.load ( );

		if ( desk.stopping.load ( ) == 0 )
			inking_draw ( desk );

	}

}

void graphics::inking_draw ( ink_desk& desk ) {

	ink_order& order = desk.order;
	stock::list < uint8_t > bytes;
	stock::text why;

	order.fine = desk.held_file == order.file && desk.held_version == order.version && !desk.held.items.empty ( );

	if ( !order.fine ) {

		order.fine = content::mounting_load ( order.file, bytes, &why ) == os::file_error::NONE && ink::svg_read ( bytes.data ( ), bytes.count ( ), desk.held, why );
		desk.held_file = order.file;
		desk.held_version = order.version;

	}

	if ( order.fine ) {

		ink::svg_fit ( desk.held, order.side, order.width, order.height );
		order.pixels.resize ( order.width * order.height * 4 );
		order.fine = ink::painting_run ( desk.held, order.width, order.height, order.pixels.data ( ) );

	}

	desk.finished.store ( 1 );

}

void graphics::inking_start ( picture_cache& cache, picture_slot& slot, int32_t side ) {

	if ( !cache.desk ) {

		os::thread_settings how;

		how.name = "lathe drawings";
		cache.desk = stock::create < ink_desk > ( stock::memory_tag::ASSETS );
		cache.desk->alone = cache.at_once || !cache.desk->worker.start ( inking_run, cache.desk, how );

	}

	ink_desk& desk = *cache.desk;

	desk.order.key = slot.path;
	desk.order.file = pictures_file ( slot.path );
	desk.order.version = slot.version;
	desk.order.side = side;
	desk.busy = true;
	desk.finished.store ( 0 );

	if ( desk.alone ) {

		inking_draw ( desk );

		return;

	}

	desk.turn.add ( 1 );
	os::address_wake_one ( desk.turn );

}

void graphics::inking_take ( picture_cache& cache, gpu::device on ) {

	ink_order& order = cache.desk->order;
	const int32_t* at = cache.places.find ( order.key );

	cache.desk->busy = false;

	if ( !at || cache.slots [ *at ].version != order.version )
		return;

	picture_slot& slot = cache.slots [ *at ];

	if ( !order.fine ) {

		slot.inked = false;

		return;

	}

	pictures_fill ( cache, on, slot, order.width, order.height, stock::move ( order.pixels ) );
	pictures_settle ( cache, on, slot );
	slot.drawn = order.side;

}

void graphics::inking_follow ( picture_cache& cache, gpu::device on ) {

	if ( cache.desk && cache.desk->busy ) {

		if ( cache.desk->finished.load ( ) == 0 )
			return;

		inking_take ( cache, on );

	}

	for ( picture_slot& slot : cache.slots ) {

		if ( !slot.inked || slot.failed || !( slot.asked > 0.0f ) )
			continue;

		int32_t side = inking_side ( slot.asked, slot.drawn );

		slot.asked = 0.0f;

		if ( side == slot.drawn || ( cache.desk && cache.desk->busy ) )
			continue;

		inking_start ( cache, slot, side );

		if ( cache.desk->alone )
			inking_take ( cache, on );

	}

}

bool graphics::inking_wanting ( const picture_cache& cache ) {

	for ( const picture_slot& slot : cache.slots )
		if ( slot.inked && !slot.failed && slot.asked > 0.0f && inking_side ( slot.asked, slot.drawn ) != slot.drawn )
			return true;

	return false;

}

void graphics::inking_stop ( picture_cache& cache ) {

	if ( !cache.desk )
		return;

	if ( !cache.desk->alone ) {

		cache.desk->stopping.store ( 1 );
		cache.desk->turn.add ( 1 );
		os::address_wake_one ( cache.desk->turn );
		cache.desk->worker.join ( );

	}

	stock::destroy ( cache.desk );
	cache.desk = nullptr;

}