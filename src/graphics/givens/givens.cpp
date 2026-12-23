#include "graphics/givens/givens.h"
#include "graphics/meshes/meshes.h"
#include "graphics/notes/notes.h"
#include "gpu/frames/frames.h"
#include "stock/codecs/hashing/hashing.h"
#include "stock/strings/writer/writer.h"

uint64_t graphics::givens_key ( const mesh_item& item ) {

	return stock::hash_bytes ( item.values, static_cast < int64_t > ( item.value_count ) * static_cast < int64_t > ( sizeof ( models::material_shared ) ), reinterpret_cast < uint64_t > ( item.material.at ) );

}

bool graphics::givens_link ( const material_slot& from, const mesh_item& item, models::material& into, stock::text& why ) {

	into = from.look;

	for ( int32_t i = 0; i < item.value_count; i++ ) {

		stock::text name ( item.values [ i ].name.get ( ) );
		int32_t field = models::material_field_find ( name.get ( ) );
		const models::material_knob* knob = models::material_knob_find ( into, name );
		bool number = field >= 0 && ( models::material_fields [ field ].kind == models::material_kind::NUMBER || models::material_fields [ field ].kind == models::material_kind::COLOR );

		if ( !number && ( !knob || knob->count == 0 ) ) {

			why = stock::writer ( ).add ( item.material.get ( ) ).add ( " has no number or color named " ).add ( name ).take ( );

			continue;

		}

		models::material tried = into;

		models::material_link_put ( tried, name, name );

		if ( models::material_special ( tried ) != models::material_special ( into ) || models::material_spreads ( tried ) != models::material_spreads ( into ) || models::material_glass ( tried ) != models::material_glass ( into ) )
			why = stock::writer ( ).add ( item.material.get ( ) ).add ( " needs " ).add ( name ).add ( " above 0 for an entity to change it" ).take ( );
		else
			into = tried;

	}

	return why.empty ( );

}

bool graphics::givens_fits ( const material_slot& slot, const mesh_item& item ) {

	if ( !( slot.origin == item.material ) || slot.given.count ( ) != item.value_count )
		return false;

	for ( int32_t i = 0; i < item.value_count; i++ )
		if ( !( slot.given [ i ].name == item.values [ i ].name ) )
			return false;

	return true;

}

void graphics::givens_begin ( mesh_drawer& drawer ) {

	stock::lookup_clear ( drawer.given_places );
	drawer.given_next = 0;

	for ( int32_t i = 0; i < drawer.givens.count ( ); i++ )
		if ( drawer.givens [ i ].key != 0 )
			stock::lookup_set ( drawer.given_places, drawer.givens [ i ].key, i );

}

void graphics::givens_take ( mesh_drawer& drawer, mesh_item& item ) {

	int32_t base = item.value_count > 0 ? materials_file ( drawer, item.material ) : -1;

	if ( base < 0 || drawer.looks [ base ].failed )
		return;

	uint64_t now = gpu::frame_number ( drawer.on );
	uint64_t key = givens_key ( item );
	int32_t at = stock::lookup_find ( drawer.given_places, key );

	if ( at < 0 ) {

		while ( drawer.given_next < drawer.givens.count ( ) && drawer.givens [ drawer.given_next ].used + 1 >= now )
			drawer.given_next++;

		at = drawer.given_next;

		if ( at == drawer.givens.count ( ) ) {

			if ( !materials_room ( drawer ) )
				return;

			given_look made;
			material_slot slot;

			made.path = stock::name ( stock::writer ( ).add ( "?" ).number ( at ).take ( ) );
			slot.path = made.path;
			materials_add ( drawer, slot );
			drawer.givens.push ( made );

		}

		material_slot& slot = drawer.looks [ materials_slot ( drawer, drawer.givens [ at ].path ) ];

		if ( !givens_fits ( slot, item ) ) {

			models::material look;
			stock::text why;

			if ( !givens_link ( drawer.looks [ materials_slot ( drawer, item.material ) ], item, look, why ) )
				notes_say ( drawer.said, why );

			materials_wear ( drawer, slot, look );
			slot.origin = item.material;

		}

		slot.given.clear ( );
		slot.given.add ( item.values, item.value_count );
		slot.sent = false;
		drawer.givens [ at ].key = key;
		stock::lookup_set ( drawer.given_places, key, at );

	}

	drawer.givens [ at ].used = now;
	item.material = drawer.givens [ at ].path;

}

void graphics::givens_forget ( mesh_drawer& drawer ) {

	for ( given_look& one : drawer.givens )
		one.key = 0;

	for ( material_slot& one : drawer.looks )
		one.origin = stock::name ( );

	stock::lookup_clear ( drawer.given_places );

}