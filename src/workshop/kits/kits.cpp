#include "workshop/kits/kits.h"
#include "workshop/leaping/leaping.h"
#include "workshop/motoring/motoring.h"
#include "workshop/roaming/roaming.h"
#include "workshop/strolling/strolling.h"
#include "workshop/trailing/trailing.h"
#include "stock/strings/writer/writer.h"

const workshop::starter_kit& workshop::kits_at ( int32_t which ) {

	const starter_kit* kits [ KITS_COUNT ] = { &strolling_kit, &trailing_kit, &motoring_kit, &leaping_kit, &roaming_kit };

	return *kits [ which >= 0 && which < KITS_COUNT ? which : 0 ];

}

const workshop::starter_kit* workshop::kits_find ( const stock::text& key ) {

	for ( int32_t i = 0; i < KITS_COUNT; i++ )
		if ( key == kits_at ( i ).key )
			return &kits_at ( i );

	return nullptr;

}

stock::text workshop::kits_keys ( ) {

	stock::writer out;

	for ( int32_t i = 0; i < KITS_COUNT; i++ )
		out.add ( i > 0 ? ", " : "" ).add ( kits_at ( i ).key );

	return out.take ( );

}