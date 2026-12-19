#include "gpu/surfaces/surfaces.h"
#include "gpu/device/device.h"
#include "stock/essentials/basics/basics.h"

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

gpu::color_range gpu::surface_range ( device on, surface which ) {

	device_record* record = device_find ( on );
	surface_record* found = record ? record->surfaces.find ( which.value ) : nullptr;

	return found ? found->facts.range : color_range::STANDARD;

}

bool gpu::surface_metadata ( device on, surface which, const hdr_metadata& given ) {

	device_record* record = device_find ( on );
	surface_record* found = record ? record->surfaces.find ( which.value ) : nullptr;

	if ( !found || found->facts.range == color_range::STANDARD || !record->calls->surface_metadata )
		return false;

	return record->calls->surface_metadata ( record->native, found->native, given );

}

gpu::color_range gpu::surface_offer_range ( const surface_offer& offer ) {

	if ( offer.space == color_space::HDR10 && offer.pixels == format::RGB10A2_UNORM )
		return color_range::HDR10;

	if ( offer.space == color_space::EXTENDED_LINEAR && offer.pixels == format::RGBA16_FLOAT )
		return color_range::EXTENDED;

	return color_range::STANDARD;

}

int32_t gpu::surface_score ( const surface_offer& offer, color_range wanted ) {

	color_range kind = surface_offer_range ( offer );

	if ( kind != color_range::STANDARD )
		return kind == wanted ? 20 : wanted != color_range::STANDARD ? 10 : -1;

	if ( offer.space != color_space::SRGB )
		return -1;

	if ( offer.pixels == format::BGRA8_UNORM )
		return 4;

	if ( offer.pixels == format::BGRA8_SRGB )
		return 3;

	if ( offer.pixels == format::RGBA8_SRGB )
		return 2;

	return offer.pixels == format::RGBA8_UNORM ? 1 : -1;

}

int32_t gpu::surface_pick ( const surface_offer* offers, int32_t count, color_range wanted, color_range& got ) {

	int32_t best = -1;
	int32_t best_score = -1;

	for ( int32_t i = 0; offers && i < count; i++ ) {

		int32_t score = surface_score ( offers [ i ], wanted );

		if ( score > best_score ) {

			best = i;
			best_score = score;

		}

	}

	got = best >= 0 ? surface_offer_range ( offers [ best ] ) : color_range::STANDARD;

	return best;

}

const char* gpu::color_range_name ( color_range range ) {

	const char* names [ 3 ] = { "off", "hdr10", "scrgb" };
	int32_t at = static_cast < int32_t > ( range );

	return at >= 0 && at < 3 ? names [ at ] : "off";

}

bool gpu::color_range_parse ( const char* name, color_range& out ) {

	for ( int32_t i = 0; name && i < static_cast < int32_t > ( color_range::COUNT ); i++ ) {

		if ( stock::text ( name ) == color_range_name ( static_cast < color_range > ( i ) ) ) {

			out = static_cast < color_range > ( i );

			return true;

		}

	}

	return false;

}

gpu::hdr_metadata gpu::hdr_metadata_for ( const os::monitor_hdr& display ) {

	hdr_metadata made;
	const float* corners [ 4 ] = { display.red, display.green, display.blue, display.white_point };
	bool trusted = display.measured;

	for ( int32_t i = 0; i < 4 && trusted; i++ )
		trusted = corners [ i ] [ 0 ] > 0.0f && corners [ i ] [ 0 ] < 1.0f && corners [ i ] [ 1 ] > 0.0f && corners [ i ] [ 1 ] < 1.0f;

	if ( trusted ) {

		for ( int32_t c = 0; c < 2; c++ ) {

			made.red [ c ] = display.red [ c ];
			made.green [ c ] = display.green [ c ];
			made.blue [ c ] = display.blue [ c ];
			made.white [ c ] = display.white_point [ c ];

		}

	}

	if ( display.measured && display.most > 0.0f ) {

		made.luminance_most = display.most;
		made.content_light_most = display.most;
		made.frame_light_most = stock::min ( made.frame_light_most, display.most );

	}

	if ( display.measured && display.least >= 0.0f && display.least < made.luminance_most )
		made.luminance_least = display.least;

	if ( display.measured && display.full_frame > 0.0f )
		made.frame_light_most = stock::min ( display.full_frame, made.luminance_most );

	return made;

}