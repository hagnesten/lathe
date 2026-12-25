#include "films/making/making.h"
#include "content/packs/mounting/mounting.h"
#include "image/resize/resize.h"
#include "sound/formats/packing/packing.h"
#include "sound/formats/reading/reading.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/strings/writer/writer.h"

void films::making_begin ( making_job& job, const making_order& order ) {

	making_drop ( job );
	job.order = order;
	job.facts = making_facts ( );
	job.why = stock::text ( );
	job.fine = false;
	job.busy = true;
	job.finished.store ( 0 );
	job.state.done.store ( 0 );
	job.state.total.store ( 0 );
	job.state.stop.store ( 0 );

	os::thread_settings settings;

	settings.name = "film maker";
	settings.priority = os::thread_priority::LOW;

	if ( !job.worker.start ( making_work, &job, settings ) )
		making_work ( &job );

}

void films::making_work ( void* given ) {

	making_job& job = *static_cast < making_job* > ( given );

	job.fine = making_run ( job.order, job.state, job.facts, job.why );
	job.finished.store ( 1 );

}

bool films::making_take ( making_job& job ) {

	if ( !job.busy || job.finished.load ( ) == 0 )
		return false;

	if ( job.worker.started ( ) )
		job.worker.join ( );

	job.busy = false;

	return true;

}

void films::making_drop ( making_job& job ) {

	job.state.stop.store ( 1 );

	if ( job.worker.started ( ) )
		job.worker.join ( );

	job.busy = false;

}

bool films::making_run ( const making_order& order, making_state& state, making_facts& facts, stock::text& why ) {

	reader from;
	reel_writer to;
	frame read;
	frame sized;
	frame_shape shape;
	stock::list < uint8_t > sound;
	jobs::pool on;
	uint32_t top = 0;
	uint32_t bottom = 0;

	facts = making_facts ( );

	if ( !reader_open ( from, order.from, order.rate, why ) || !making_shape ( order, from.shape, shape, why ) )
		return false;

	reader_finest ( from );

	double rate = order.rate > 0.0 ? order.rate : from.rate;
	int32_t frames = stock::max ( stock::to_int32 ( stock::floor ( from.length * rate + 0.5 ) ), 1 );
	bool same = frame_shape_same ( shape, from.shape );

	making_rate ( rate, top, bottom );
	state.total.store ( frames );

	if ( !order.silent && !making_sound ( from, order.sound, sound, facts.channels, why ) )
		return false;

	if ( !same && !frame_make ( sized, shape ) )
		return false;

	if ( !on.start ( 0 ) || !reel_start ( to, order.to, shape, top, bottom, order.tiled, why ) ) {

		on.stop ( );
		return false;

	}

	bool fine = true;
	int32_t held = -1;

	for ( int32_t i = 0; i < frames && fine; i++ ) {

		int32_t which = reader_at ( from, static_cast < double > ( i ) * bottom / top );

		if ( state.stop.load ( ) != 0 ) {

			why = stock::text ( "it was stopped" );
			fine = false;
			break;

		}

		if ( which != held ) {

			fine = reader_read ( from, which, on, read, why ) && ( same || making_resize ( read, sized, why ) );
			held = which;

		}

		fine = fine && reel_add ( to, same ? read : sized, order.quality, on, why );
		state.done.store ( i + 1 );

	}

	on.stop ( );

	if ( !fine ) {

		reel_drop ( to );
		return false;

	}

	if ( !reel_finish ( to, sound, why ) )
		return false;

	if ( !order.silent && order.sound.empty ( ) )
		facts.unheard = from.unheard;

	facts.shape = shape;
	facts.frames = frames;
	facts.length = static_cast < double > ( frames ) * bottom / top;
	content::mounting_size ( order.from, facts.before );
	os::file_size ( order.to, facts.after );

	return true;

}

bool films::making_shape ( const making_order& order, const frame_shape& from, frame_shape& out, stock::text& why ) {

	out = from;

	if ( order.width > 0 || order.height > 0 ) {

		out.width = order.width > 0 ? order.width : stock::max ( stock::round_to_int32 ( static_cast < float > ( from.width ) * static_cast < float > ( order.height ) / static_cast < float > ( from.height ) ), 1 );
		out.height = order.height > 0 ? order.height : stock::max ( stock::round_to_int32 ( static_cast < float > ( from.height ) * static_cast < float > ( order.width ) / static_cast < float > ( from.width ) ), 1 );

	}

	if ( order.sharp && out.chroma != frame_chroma::NONE )
		out.chroma = frame_chroma::FULL;

	if ( frame_shape_fine ( out ) )
		return true;

	why = stock::writer ( ).add ( "a film can be at most " ).number ( FRAME_SIDE_MOST ).add ( " pixels wide or high" ).take ( );

	return false;

}

bool films::making_resize ( const frame& from, frame& out, stock::text& why ) {

	image::picture whole;
	image::picture sized;

	if ( whole.create ( from.shape.width, from.shape.height, image::layout::RGBA8 ) ) {

		frame_to_rgba ( from, whole.pixels, 0, from.shape.height );

		if ( from.shape.width == out.shape.width && from.shape.height == out.shape.height )
			sized = stock::move ( whole );
		else
			image::resize ( whole, out.shape.width, out.shape.height, image::filter::LANCZOS, sized );

	}

	if ( sized.empty ( ) ) {

		why = stock::text ( "there is not enough memory for its pictures" );
		return false;

	}

	frame_from_rgba ( sized.pixels, out );

	return true;

}

bool films::making_sound ( reader& from, const stock::text& beside, stock::list < uint8_t >& out, int32_t& channels, stock::text& why ) {

	sound::clip heard;

	channels = 0;

	if ( !beside.empty ( ) ) {

		stock::list < uint8_t > bytes;

		if ( content::mounting_load ( beside, bytes ) != os::file_error::NONE ) {

			why = stock::writer ( ).add ( "cannot read " ).add ( beside ).take ( );
			return false;

		}

		if ( !sound::reading_clip ( bytes.data ( ), bytes.count ( ), heard, why ) )
			return false;

	} else {

		float* planes [ CLIP_CHANNELS_MOST ] = { };

		if ( from.samples <= 0 )
			return true;

		if ( from.samples > MAKING_SOUND_MOST || !heard.make ( from.channels, from.sample_rate, static_cast < int32_t > ( from.samples ) ) ) {

			why = stock::text ( "its sound is longer than Lathe takes" );
			return false;

		}

		for ( int32_t c = 0; c < from.channels; c++ )
			planes [ c ] = heard.plane ( c );

		reader_sound ( from, 0, planes, heard.frames );

	}

	channels = heard.channels;

	if ( sound::packing_wav ( heard, out ) )
		return true;

	why = stock::text ( "its sound cannot be packed" );

	return false;

}

void films::making_rate ( double rate, uint32_t& top, uint32_t& bottom ) {

	double whole = stock::floor ( rate + 0.5 );
	double broadcast = stock::floor ( rate * 1.001 + 0.5 );

	top = static_cast < uint32_t > ( stock::to_int32 ( stock::clamp ( stock::floor ( rate * 1000.0 + 0.5 ), 1.0, static_cast < double > ( REEL_RATE_MOST ) ) ) );
	bottom = 1000;

	if ( stock::abs ( rate - whole ) < 0.0005 && whole >= 1.0 ) {

		top = static_cast < uint32_t > ( stock::to_int32 ( whole ) );
		bottom = 1;

	} else if ( stock::abs ( rate - broadcast / 1.001 ) < 0.0005 && broadcast >= 1.0 && broadcast < 1000.0 ) {

		top = static_cast < uint32_t > ( stock::to_int32 ( broadcast ) ) * 1000u;
		bottom = 1001;

	}

}