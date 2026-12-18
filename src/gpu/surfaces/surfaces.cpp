#include "gpu/surfaces/surfaces.h"
#include "gpu/device/device.h"

gpu::surface gpu::surface_make ( device on, const surface_desc& desc ) {

	device_record* record = device_find ( on );
	surface made;

	if ( !record || !desc.window || desc.images < 2 || desc.images > GPU_SURFACE_IMAGES_MOST )
		return made;

	surface_record kept;
	stock::text reason;

	kept.desc = desc;
	kept.desc.name = nullptr;
	kept.native = record->calls->surface_make ( record->native, desc, kept.facts, reason );

	if ( !kept.native )
		return made;

	made.value = record->surfaces.add ( kept );
	surface_adopt ( on, *record->surfaces.find ( made.value ) );

	return made;

}

void gpu::surface_adopt ( device on, surface_record& kept ) {

	device_record* record = device_find ( on );

	for ( texture& old : kept.images ) {

		texture_destroy ( on, old );
		old = texture ( );

	}

	for ( int32_t i = 0; i < kept.facts.count; i++ ) {

		texture_record image;

		image.desc.kind = texture_kind::FLAT;
		image.desc.pixels = kept.facts.pixels;
		image.desc.width = kept.facts.width;
		image.desc.height = kept.facts.height;
		image.desc.uses = GPU_TEXTURE_COLOR_TARGET | GPU_TEXTURE_COPY_SOURCE | GPU_TEXTURE_COPY_TARGET;
		image.desc.name = nullptr;
		image.name = stock::text ( "surface image" );
		image.native = kept.facts.objects [ i ];
		image.borrowed = true;
		kept.images [ i ].value = record->textures.add ( image );

		view_desc whole;

		whole.of = kept.images [ i ];

		view opened = view_make ( on, whole );
		view_record* inner = record->views.find ( opened.value );

		if ( inner )
			inner->internal = true;

		record->textures.find ( kept.images [ i ].value )->whole = opened;

	}

	kept.current = -1;
	kept.made_frame = record->frame;

}

void gpu::surface_destroy ( device on, surface which ) {

	device_record* record = device_find ( on );
	surface_record* found = record ? record->surfaces.find ( which.value ) : nullptr;

	if ( !found )
		return;

	record->calls->wait_idle ( record->native );

	for ( texture& old : found->images )
		texture_destroy ( on, old );

	graves_settle ( *record, true );
	record->calls->surface_drop ( record->native, found->native );
	record->surfaces.remove ( which.value );

}

gpu::texture gpu::surface_acquire ( device on, surface which ) {

	device_record* record = device_find ( on );
	surface_record* found = record ? record->surfaces.find ( which.value ) : nullptr;

	if ( !found || !record->in_frame )
		return texture ( );

	if ( found->current >= 0 )
		return found->images [ found->current ];

	bool remade = false;
	int32_t index = record->calls->surface_acquire ( record->native, found->native, found->facts, remade );

	if ( remade )
		surface_adopt ( on, *found );

	if ( index < 0 || index >= found->facts.count )
		return texture ( );

	found->current = index;

	return found->images [ index ];

}

gpu::format gpu::surface_format ( device on, surface which ) {

	device_record* record = device_find ( on );
	surface_record* found = record ? record->surfaces.find ( which.value ) : nullptr;

	return found ? found->facts.pixels : format::UNDEFINED;

}

int32_t gpu::surface_width ( device on, surface which ) {

	device_record* record = device_find ( on );
	surface_record* found = record ? record->surfaces.find ( which.value ) : nullptr;

	return found ? found->facts.width : 0;

}

int32_t gpu::surface_height ( device on, surface which ) {

	device_record* record = device_find ( on );
	surface_record* found = record ? record->surfaces.find ( which.value ) : nullptr;

	return found ? found->facts.height : 0;

}

gpu::present_mode gpu::surface_mode ( device on, surface which ) {

	device_record* record = device_find ( on );
	surface_record* found = record ? record->surfaces.find ( which.value ) : nullptr;

	return found ? found->facts.mode : present_mode::SYNC;

}

void gpu::surfaces_present ( device on ) {

	device_record* record = device_find ( on );

	if ( !record )
		return;

	void* objects [ 16 ] = { };
	int32_t indices [ 16 ] = { };
	int32_t count = 0;

	record->surfaces.each ( [ & ] ( uint32_t, surface_record& each ) {

		if ( each.current < 0 || count >= 16 )
			return;

		objects [ count ] = each.native;
		indices [ count ] = each.current;
		count++;
		each.current = -1;

	} );

	if ( count > 0 )
		record->calls->surfaces_present ( record->native, objects, indices, count );

}

const char* gpu::present_mode_name ( present_mode mode ) {

	const char* names [ 4 ] = { "sync", "mailbox", "immediate", "adaptive" };

	return names [ static_cast < int32_t > ( mode ) ];

}