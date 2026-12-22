#include "sound/mixing/mixer/mixer.h"
#include "sound/mixing/levels/levels.h"
#include "sound/outputs/speakers/speakers.h"
#include "sound/mixing/resampler/resampler.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/essentials/basics/basics.h"
#include "stock/math/scalar/scalar.h"

bool sound::voice_id::valid ( ) const {

	return slot != MIXER_NO_SLOT;

}

sound::mixer::~mixer ( ) {

	finish ( );

}

bool sound::mixer::start ( const mixer_settings& wanted ) {

	finish ( );

	if ( wanted.channels < 1 || wanted.channels > MIXER_CHANNELS_MOST || wanted.sample_rate < 8000 || wanted.sample_rate > 768000 )
		return false;

	if ( wanted.voices < 1 || wanted.voices > 131071 || wanted.mixed_voices < 1 || wanted.mixed_voices > wanted.voices )
		return false;

	if ( wanted.buses < 1 || wanted.buses > MIXER_BUSES_MOST || wanted.block_frames < 16 || wanted.block_frames > MIXER_BLOCK_MOST || wanted.commands < 16 || wanted.later < 1 || wanted.stretched_voices < 0 )
		return false;

	settings = wanted;
	resampler_prepare ( );
	stretches.make ( settings.stretched_voices );
	heads.make ( settings.channels == MIXER_EARS ? settings.voices : 0, settings.sample_rate );
	fields.make ( settings.channels, settings.block_frames, settings.sample_rate );

	int32_t block = settings.block_frames;
	int32_t lookahead = settings.limiter_frames < 0 ? settings.sample_rate / 1000 : settings.limiter_frames;

	scratch_room = block * VOICE_STEP_MOST + RESAMPLER_BEFORE + RESAMPLER_AFTER + 8;

	int64_t floats = static_cast < int64_t > ( settings.buses ) * settings.channels * block + static_cast < int64_t > ( VOICE_CHANNELS_MOST ) * ( scratch_room + block ) + block;

	voices = static_cast < voice* > ( stock::allocate ( static_cast < int64_t > ( settings.voices ) * sizeof ( voice ), stock::memory_tag::SOUND ) );
	reports = static_cast < voice_report* > ( stock::allocate ( static_cast < int64_t > ( settings.voices ) * sizeof ( voice_report ), stock::memory_tag::SOUND ) );
	buses = static_cast < bus* > ( stock::allocate ( static_cast < int64_t > ( settings.buses ) * sizeof ( bus ), stock::memory_tag::SOUND ) );
	order = static_cast < int32_t* > ( stock::allocate ( static_cast < int64_t > ( settings.buses ) * sizeof ( int32_t ), stock::memory_tag::SOUND ) );
	keys = static_cast < uint64_t* > ( stock::allocate ( static_cast < int64_t > ( settings.voices ) * sizeof ( uint64_t ), stock::memory_tag::SOUND ) );
	lineup = static_cast < int32_t* > ( stock::allocate ( static_cast < int64_t > ( settings.voices ) * sizeof ( int32_t ), stock::memory_tag::SOUND ) );
	memory = static_cast < float* > ( stock::allocate_zeroed ( floats * static_cast < int64_t > ( sizeof ( float ) ), stock::memory_tag::SOUND ) );
	claimed = static_cast < stock::atomic < int32_t >* > ( stock::allocate ( static_cast < int64_t > ( settings.buses ) * sizeof ( stock::atomic < int32_t > ), stock::memory_tag::SOUND ) );
	peaks = static_cast < stock::atomic < uint32_t >* > ( stock::allocate ( static_cast < int64_t > ( settings.buses ) * sizeof ( stock::atomic < uint32_t > ), stock::memory_tag::SOUND ) );

	for ( int32_t i = 0; i < settings.buses; i++ ) {

		stock::construct < stock::atomic < int32_t > > ( claimed + i );
		claimed [ i ].store ( i == MIXER_MASTER ? 1 : 0 );
		stock::construct < stock::atomic < uint32_t > > ( peaks + i );

	}

	for ( int32_t i = 0; i < settings.voices; i++ ) {

		stock::construct < voice > ( voices + i );
		stock::construct < voice_report > ( reports + i );

	}

	later = static_cast < mixer_command* > ( stock::allocate ( static_cast < int64_t > ( settings.later ) * sizeof ( mixer_command ), stock::memory_tag::SOUND ) );

	for ( int32_t i = 0; i < settings.later; i++ )
		stock::construct < mixer_command > ( later + i );

	float* next = memory;

	for ( int32_t i = 0; i < settings.buses; i++ ) {

		stock::construct < bus > ( buses + i );

		for ( int32_t c = 0; c < settings.channels; c++ ) {

			buses [ i ].planes [ c ] = next;
			next += block;

		}

	}

	for ( int32_t c = 0; c < VOICE_CHANNELS_MOST; c++ ) {

		scratch [ c ] = next;
		next += scratch_room;

	}

	for ( int32_t c = 0; c < VOICE_CHANNELS_MOST; c++ ) {

		staged [ c ] = next;
		next += block;

	}

	envelope = next;
	buses [ MIXER_MASTER ].open = true;
	buses [ MIXER_MASTER ].level.set ( 1.0f );
	cursor.store ( 0 );
	clock = 0;
	order_stale = true;
	solo_any = false;
	clock_shown.store ( 0 );
	blocks_shown.store ( 0 );
	playing_shown.store ( 0 );
	mixed_shown.store ( 0 );
	refused_shown.store ( 0 );
	limiter_shown.store ( stock::float_bits ( 1.0f ) );

	if ( !master.make ( settings.channels, lookahead, settings.sample_rate, settings.limiter_ceiling, settings.limiter_release ) || !commands.make ( settings.commands ) ) {

		finish ( );

		return false;

	}

	return true;

}

void sound::mixer::finish ( ) {

	if ( voices ) {

		mixer_command pending;

		while ( commands.pop ( pending ) )
			if ( pending.order == mixer_order::PLAY )
				( pending.stream ? pending.stream->users : static_cast < const clip* > ( pending.thing )->users ).subtract ( 1 );
			else if ( pending.order == mixer_order::BUS_TAP && pending.thing )
				static_cast < tap* > ( const_cast < void* > ( pending.thing ) )->users.subtract ( 1 );

		for ( int32_t i = 0; i < settings.voices; i++ )
			end_voice ( i );

		for ( int32_t b = 0; b < settings.buses; b++ )
			if ( buses [ b ].listener )
				buses [ b ].listener->users.subtract ( 1 );

	}

	stock::release ( voices );
	stock::release ( reports );
	stock::release ( buses );
	stock::release ( order );
	stock::release ( keys );
	stock::release ( lineup );
	stock::release ( memory );
	stock::release ( claimed );
	stock::release ( peaks );
	claimed = nullptr;
	peaks = nullptr;
	voices = nullptr;
	reports = nullptr;
	buses = nullptr;
	order = nullptr;
	keys = nullptr;
	lineup = nullptr;
	memory = nullptr;
	envelope = nullptr;
	order_count = 0;

	for ( int32_t c = 0; c < VOICE_CHANNELS_MOST; c++ ) {

		scratch [ c ] = nullptr;
		staged [ c ] = nullptr;

	}

	master.clear ( );
	commands.clear ( );
	stretches.clear ( );
	heads.clear ( );
	fields.clear ( );
	stock::release ( later );
	later = nullptr;
	later_count = 0;
	due = -1;

}

bool sound::mixer::started ( ) const {

	return voices != nullptr;

}

sound::voice_id sound::mixer::play ( const clip& source, const voice_settings& how ) {

	return play_matrix ( source, how, nullptr );

}

sound::voice_id sound::mixer::play_matrix ( const clip& source, const voice_settings& how, const float* gains ) {

	mixer_command command;

	if ( !source.samples || source.channels < 1 || source.channels > VOICE_CHANNELS_MOST || source.frames < 1 || source.sample_rate < 1 )
		return voice_id ( );

	command.thing = &source;
	command.how = how;

	if ( gains ) {

		command.has_matrix = true;

		for ( int32_t i = 0; i < source.channels * settings.channels; i++ )
			command.matrix [ i ] = gains [ i ];

	}

	return launch ( command, source.users );

}

sound::voice_id sound::mixer::play_stream ( stream_source& source, const voice_settings& how ) {

	mixer_command command;

	if ( source.kind == stream_kind::NONE || source.users.load ( ) != 0 || how.offset != 0 )
		return voice_id ( );

	command.stream = &source;
	command.how = how;

	return launch ( command, source.users );

}

sound::voice_id sound::mixer::launch ( mixer_command& command, stock::atomic < int32_t >& users ) {

	const voice_settings& how = command.how;
	voice_id made;

	if ( !started ( ) || how.offset < 0 || !( how.pitch > 0.0f ) || !( how.volume >= 0.0f ) || !( how.speed > 0.0f ) )
		return made;

	int32_t channels = command.stream ? command.stream->channels : static_cast < const clip* > ( command.thing )->channels;
	uint32_t begin = cursor.load ( );

	for ( int32_t tries = 0; tries < settings.voices; tries++ ) {

		uint32_t slot = ( begin + static_cast < uint32_t > ( tries ) ) % static_cast < uint32_t > ( settings.voices );
		int32_t open = 0;

		if ( !reports [ slot ].taken.swap_if ( open, 1 ) )
			continue;

		uint32_t generation = reports [ slot ].generation.load ( ) + 1;

		if ( generation == 0 )
			generation = 1;

		reports [ slot ].generation.store ( generation );
		reports [ slot ].position.store ( how.offset );
		reports [ slot ].mixed.store ( 0 );
		reports [ slot ].bus.store ( how.bus );
		reports [ slot ].loudness.store ( stock::float_bits ( how.volume ) );
		reports [ slot ].source.store ( reinterpret_cast < uint64_t > ( command.stream ? static_cast < const void* > ( command.stream ) : command.thing ) );
		reports [ slot ].channels.store ( channels );
		command.number = how.speed != 1.0f ? stretches.take ( channels, settings.sample_rate ) : STRETCHES_NONE;
		reports [ slot ].stretched.store ( command.number );
		cursor.store ( slot + 1 );
		command.order = mixer_order::PLAY;
		command.how.start_at = how.start_at < 0 ? due : how.start_at;
		command.slot = static_cast < int32_t > ( slot );
		command.generation = generation;
		users.add ( 1 );

		if ( !send ( command ) ) {

			users.subtract ( 1 );
			stretches.give ( command.number );
			reports [ slot ].taken.store ( 0 );

			return made;

		}

		made.slot = slot;
		made.generation = generation;

		return made;

	}

	return made;

}

bool sound::mixer::send ( const mixer_command& command ) {

	if ( !started ( ) )
		return false;

	bool waits = command.order != mixer_order::PLAY && command.order != mixer_order::FORGET && command.order != mixer_order::BUS_OPEN && command.order != mixer_order::BUS_INSERT && command.order != mixer_order::BUS_TAP && command.order != mixer_order::BUS_CLOSE;

	if ( due < 0 || !waits )
		return commands.push ( command );

	mixer_command timed = command;

	timed.due = due;

	return commands.push ( timed );

}

bool sound::mixer::voice_command ( voice_id which, mixer_order what, int32_t number, int32_t frames, int64_t at, float value ) {

	if ( !playing ( which ) )
		return false;

	mixer_command command;

	command.order = what;
	command.slot = static_cast < int32_t > ( which.slot );
	command.generation = which.generation;
	command.number = number;
	command.frames = frames;
	command.at = at;
	command.value = value;

	return send ( command );

}

bool sound::mixer::forget ( voice_id which ) {

	return voice_command ( which, mixer_order::FORGET, 0, 0, 0, 0.0f );

}

bool sound::mixer::stop ( voice_id which, int32_t fade_frames, bool crossfade ) {

	return voice_command ( which, mixer_order::STOP, crossfade ? 1 : 0, fade_frames, 0, 0.0f );

}

bool sound::mixer::pause ( voice_id which, int32_t fade_frames ) {

	return voice_command ( which, mixer_order::PAUSE, 0, fade_frames, 0, 0.0f );

}

bool sound::mixer::resume ( voice_id which, int32_t fade_frames ) {

	return voice_command ( which, mixer_order::RESUME, 0, fade_frames, 0, 0.0f );

}

bool sound::mixer::seek ( voice_id which, int64_t frame ) {

	return frame >= 0 && voice_command ( which, mixer_order::SEEK, 0, 0, frame, 0.0f );

}

bool sound::mixer::set_volume ( voice_id which, float volume, int32_t fade_frames ) {

	return volume >= 0.0f && voice_command ( which, mixer_order::VOLUME, 0, fade_frames, 0, volume );

}

bool sound::mixer::set_pan ( voice_id which, float pan ) {

	return pan >= -1.0f && pan <= 1.0f && voice_command ( which, mixer_order::PAN, 0, 0, 0, pan );

}

bool sound::mixer::set_place ( voice_id which, const stock::vector3& toward ) {

	if ( !playing ( which ) )
		return false;

	mixer_command command;

	command.order = mixer_order::PLACE;
	command.slot = static_cast < int32_t > ( which.slot );
	command.generation = which.generation;
	command.how.toward = toward;

	return send ( command );

}

bool sound::mixer::set_facing ( voice_id which, const stock::quaternion& facing ) {

	if ( !playing ( which ) )
		return false;

	mixer_command command;

	command.order = mixer_order::FACE;
	command.slot = static_cast < int32_t > ( which.slot );
	command.generation = which.generation;
	command.how.facing = facing;

	return send ( command );

}

bool sound::mixer::set_headphones ( bool on ) {

	mixer_command command;

	command.order = mixer_order::HEADPHONES;
	command.number = on ? 1 : 0;

	return started ( ) && send ( command );

}

bool sound::mixer::set_matrix ( voice_id which, const float* gains ) {

	if ( !gains || !playing ( which ) )
		return false;

	mixer_command command;

	command.order = mixer_order::MATRIX;
	command.slot = static_cast < int32_t > ( which.slot );
	command.generation = which.generation;
	command.has_matrix = true;

	for ( int32_t i = 0; i < VOICE_MATRIX_ROOM; i++ )
		command.matrix [ i ] = gains [ i ];

	return send ( command );

}

bool sound::mixer::set_pitch ( voice_id which, float pitch ) {

	return pitch > 0.0f && voice_command ( which, mixer_order::PITCH, 0, 0, 0, pitch );

}

bool sound::mixer::set_speed ( voice_id which, float speed ) {

	if ( !( speed > 0.0f ) || !playing ( which ) )
		return false;

	voice_report& report = reports [ which.slot ];
	int32_t taken = STRETCHES_NONE;

	if ( speed != 1.0f && report.stretched.load ( ) == STRETCHES_NONE ) {

		taken = stretches.take ( report.channels.load ( ), settings.sample_rate );
		report.stretched.store ( taken );

	}

	if ( voice_command ( which, mixer_order::SPEED, taken, 0, 0, speed ) )
		return true;

	stretches.give ( taken );

	return false;

}

bool sound::mixer::set_tone ( voice_id which, const band_levels& levels, int32_t glide_frames ) {

	if ( !playing ( which ) )
		return false;

	mixer_command command;

	command.order = mixer_order::TONE;
	command.slot = static_cast < int32_t > ( which.slot );
	command.generation = which.generation;
	command.frames = glide_frames;
	command.how.tone = levels;

	return send ( command );

}

bool sound::mixer::set_echo ( voice_id which, int32_t bus, float level, int32_t glide_frames ) {

	return level >= 0.0f && voice_command ( which, mixer_order::ECHO, bus, glide_frames, 0, level );

}

bool sound::mixer::set_looping ( voice_id which, bool looping ) {

	return voice_command ( which, mixer_order::LOOPING, looping ? 1 : 0, 0, 0, 0.0f );

}

bool sound::mixer::set_priority ( voice_id which, int32_t priority ) {

	return voice_command ( which, mixer_order::PRIORITY, priority, 0, 0, 0.0f );

}

bool sound::mixer::set_route ( voice_id which, int32_t bus ) {

	return bus_claimed ( bus ) && voice_command ( which, mixer_order::ROUTE, bus, 0, 0, 0.0f );

}

bool sound::mixer::playing ( voice_id which ) const {

	if ( !started ( ) || !which.valid ( ) || which.slot >= static_cast < uint32_t > ( settings.voices ) )
		return false;

	return reports [ which.slot ].taken.load ( ) != 0 && reports [ which.slot ].generation.load ( ) == which.generation;

}

bool sound::mixer::is_mixed ( voice_id which ) const {

	return playing ( which ) && reports [ which.slot ].mixed.load ( ) != 0;

}

int64_t sound::mixer::position ( voice_id which ) const {

	return playing ( which ) ? reports [ which.slot ].position.load ( ) : -1;

}

int32_t sound::mixer::open_bus ( int32_t parent ) {

	if ( !bus_claimed ( parent ) )
		return -1;

	for ( int32_t b = 1; b < settings.buses; b++ ) {

		int32_t open = 0;

		if ( !claimed [ b ].swap_if ( open, 1 ) )
			continue;

		mixer_command command;

		command.order = mixer_order::BUS_OPEN;
		command.slot = b;
		command.number = parent;

		if ( send ( command ) )
			return b;

		claimed [ b ].store ( 0 );

		return -1;

	}

	return -1;

}

bool sound::mixer::close_bus ( int32_t which ) {

	if ( which == MIXER_MASTER || !bus_claimed ( which ) )
		return false;

	mixer_command command;

	command.order = mixer_order::BUS_CLOSE;
	command.slot = which;

	if ( !send ( command ) )
		return false;

	claimed [ which ].store ( 0 );

	return true;

}

bool sound::mixer::bus_claimed ( int32_t which ) const {

	return started ( ) && which >= 0 && which < settings.buses && claimed [ which ].load ( ) != 0;

}

bool sound::mixer::set_bus_parent ( int32_t which, int32_t parent ) {

	if ( which == MIXER_MASTER || which == parent || !bus_claimed ( which ) || !bus_claimed ( parent ) )
		return false;

	mixer_command command;

	command.order = mixer_order::BUS_PARENT;
	command.slot = which;
	command.number = parent;

	return send ( command );

}

bool sound::mixer::set_bus_gain ( int32_t which, float gain, int32_t fade_frames ) {

	if ( !bus_claimed ( which ) || !( gain >= 0.0f ) )
		return false;

	mixer_command command;

	command.order = mixer_order::BUS_GAIN;
	command.slot = which;
	command.frames = fade_frames;
	command.value = gain;

	return send ( command );

}

bool sound::mixer::set_bus_mute ( int32_t which, bool mute ) {

	if ( !bus_claimed ( which ) )
		return false;

	mixer_command command;

	command.order = mixer_order::BUS_MUTE;
	command.slot = which;
	command.number = mute ? 1 : 0;

	return send ( command );

}

bool sound::mixer::set_bus_solo ( int32_t which, bool solo ) {

	if ( !bus_claimed ( which ) )
		return false;

	mixer_command command;

	command.order = mixer_order::BUS_SOLO;
	command.slot = which;
	command.number = solo ? 1 : 0;

	return send ( command );

}

bool sound::mixer::set_bus_most ( int32_t which, int32_t most ) {

	if ( !bus_claimed ( which ) )
		return false;

	mixer_command command;

	command.order = mixer_order::BUS_MOST;
	command.slot = which;
	command.number = most;

	return send ( command );

}

bool sound::mixer::set_bus_send ( int32_t from, int32_t place, int32_t to, float level, int32_t fade_frames ) {

	if ( !bus_claimed ( from ) || place < 0 || place >= MIXER_SENDS_MOST || ( to >= 0 && !bus_claimed ( to ) ) || to == from || !( level >= 0.0f ) )
		return false;

	mixer_command command;

	command.order = mixer_order::BUS_SEND;
	command.slot = from;
	command.number = place;
	command.at = to;
	command.frames = fade_frames;
	command.value = level;

	return send ( command );

}

bool sound::mixer::set_bus_tap ( int32_t which, tap* listener ) {

	if ( !bus_claimed ( which ) || ( listener && ( !listener->memory || listener->channels != settings.channels ) ) )
		return false;

	mixer_command command;

	command.order = mixer_order::BUS_TAP;
	command.slot = which;
	command.thing = listener;

	if ( listener )
		listener->users.add ( 1 );

	if ( send ( command ) )
		return true;

	if ( listener )
		listener->users.subtract ( 1 );

	return false;

}

bool sound::mixer::set_bus_insert ( int32_t which, int32_t place, effect_unit* unit, int32_t key ) {

	if ( !bus_claimed ( which ) || place < 0 || place >= MIXER_INSERTS_MOST || ( key >= 0 && ( key == which || !bus_claimed ( key ) ) ) )
		return false;

	mixer_command command;

	command.order = mixer_order::BUS_INSERT;
	command.slot = which;
	command.number = place;
	command.thing = unit;
	command.at = key;

	return send ( command );

}

bool sound::mixer::set_effect ( int32_t which, int32_t place, int32_t parameter, float value, int32_t glide_frames ) {

	if ( !bus_claimed ( which ) || place < 0 || place >= MIXER_INSERTS_MOST || parameter < 0 || parameter > UNIT_ENABLED || stock::is_nan ( value ) )
		return false;

	mixer_command command;

	command.order = mixer_order::EFFECT_SET;
	command.slot = which;
	command.number = place;
	command.at = parameter;
	command.value = value;
	command.frames = glide_frames;

	return send ( command );

}

int64_t sound::mixer::now ( ) const {

	return clock_shown.load ( );

}

int64_t sound::mixer::blocks ( ) const {

	return blocks_shown.load ( );

}

sound::mixer_counts sound::mixer::counts ( ) const {

	mixer_counts made;

	made.clock = clock_shown.load ( );
	made.playing = playing_shown.load ( );
	made.mixed = mixed_shown.load ( );
	made.silent_voices = made.playing - made.mixed;
	made.refused = refused_shown.load ( );
	made.limiter_gain = stock::float_from_bits ( limiter_shown.load ( ) );

	return made;

}

int32_t sound::mixer::latency ( ) const {

	return master.latency ( );

}

void sound::mixer::mix ( float* frames, int32_t frame_count ) {

	if ( !started ( ) ) {

		stock::bytes_zero ( frames, static_cast < int64_t > ( frame_count ) * settings.channels * static_cast < int64_t > ( sizeof ( float ) ) );

		return;

	}

	int32_t channels = settings.channels;

	while ( frame_count > 0 ) {

		int32_t count = next_block ( frame_count );

		mix_block ( count );

		for ( int32_t c = 0; c < channels; c++ ) {

			const float* from = buses [ MIXER_MASTER ].planes [ c ];

			for ( int32_t i = 0; i < count; i++ )
				frames [ i * channels + c ] = from [ i ];

		}

		frames += static_cast < int64_t > ( count ) * channels;
		frame_count -= count;

	}

}

void sound::mixer::mix_planes ( float* const* planes, int32_t frame_count ) {

	if ( !started ( ) )
		return;

	int32_t done = 0;

	while ( done < frame_count ) {

		int32_t count = next_block ( frame_count - done );

		mix_block ( count );

		for ( int32_t c = 0; c < settings.channels; c++ )
			stock::bytes_copy ( planes [ c ] + done, buses [ MIXER_MASTER ].planes [ c ], static_cast < int64_t > ( count ) * static_cast < int64_t > ( sizeof ( float ) ) );

		done += count;

	}

}

int32_t sound::mixer::next_block ( int32_t frames ) {

	take_commands ( );

	while ( later_count > 0 && later [ later_count - 1 ].due <= clock )
		obey ( later [ --later_count ] );

	int32_t count = stock::min ( frames, settings.block_frames );

	return later_count > 0 ? static_cast < int32_t > ( stock::min ( static_cast < int64_t > ( count ), later [ later_count - 1 ].due - clock ) ) : count;

}

void sound::mixer::mix_block ( int32_t frames ) {

	if ( order_stale )
		sort_buses ( );

	for ( int32_t b = 0; b < settings.buses; b++ ) {

		if ( !buses [ b ].open )
			continue;

		buses [ b ].touched = false;

		for ( int32_t c = 0; c < settings.channels; c++ )
			stock::bytes_zero ( buses [ b ].planes [ c ], static_cast < int64_t > ( frames ) * static_cast < int64_t > ( sizeof ( float ) ) );

	}

	pick_mixed ( frames );

	int32_t playing_now = 0;
	int32_t mixed_now = 0;

	for ( int32_t slot = 0; slot < settings.voices; slot++ ) {

		if ( !voices [ slot ].active )
			continue;

		run_voice ( slot, frames );

		if ( voices [ slot ].active ) {

			playing_now++;
			mixed_now += voices [ slot ].mixed ? 1 : 0;

		}

	}

	mix_buses ( frames );
	master.lowest = 1.0f;
	master.process ( buses [ MIXER_MASTER ].planes, frames );
	note_peak ( MIXER_MASTER, frames );
	write_taps ( frames );
	clock += frames;
	clock_shown.store ( clock );
	playing_shown.store ( playing_now );
	mixed_shown.store ( mixed_now );
	limiter_shown.store ( stock::float_bits ( master.lowest ) );
	blocks_shown.add ( 1 );

}

void sound::mixer::take_commands ( ) {

	mixer_command command;

	for ( int64_t i = 0; i < commands.room; i++ ) {

		if ( !commands.pop ( command ) )
			return;

		if ( command.due > clock && later_count < settings.later )
			put_off ( command );
		else
			obey ( command );

	}

}

void sound::mixer::put_off ( const mixer_command& command ) {

	int32_t place = later_count++;

	for ( ; place > 0 && later [ place - 1 ].due <= command.due; place-- )
		later [ place ] = later [ place - 1 ];

	later [ place ] = command;

}

void sound::mixer::forget_later ( int32_t slot, uint32_t generation ) {

	int32_t kept = 0;

	for ( int32_t i = 0; i < later_count; i++ ) {

		const mixer_command& each = later [ i ];

		if ( each.order < mixer_order::BUS_OPEN && each.slot == slot && each.generation == generation )
			continue;

		later [ kept++ ] = each;

	}

	later_count = kept;

}

void sound::mixer::obey ( const mixer_command& command ) {

	if ( command.order == mixer_order::HEADPHONES ) {

		hear_with ( command.number != 0 );

		return;

	}

	if ( command.order >= mixer_order::BUS_OPEN ) {

		obey_bus ( command );

		return;

	}

	if ( command.slot < 0 || command.slot >= settings.voices )
		return;

	if ( command.order == mixer_order::PLAY ) {

		begin_voice ( command );

		return;

	}

	voice& each = voices [ command.slot ];

	if ( !each.active || each.generation != command.generation ) {

		if ( command.order == mixer_order::SPEED )
			stretches.give ( command.number );

		return;

	}

	int32_t out = settings.channels;

	switch ( command.order ) {

		case mixer_order::FORGET:

			forget_later ( command.slot, command.generation );

			break;

		case mixer_order::STOP:

			if ( command.frames <= 0 || each.paused ) {

				end_voice ( command.slot );

			} else {

				each.stopping = true;
				each.pausing = false;
				each.fader.go ( 0.0f, command.frames, command.number != 0 );

			}

			break;

		case mixer_order::PAUSE:

			if ( each.paused || each.pausing || each.stopping )
				break;

			if ( command.frames <= 0 ) {

				each.paused = true;
				each.fader.set ( 0.0f );

			} else {

				each.pausing = true;
				each.fader.go ( 0.0f, command.frames );

			}

			break;

		case mixer_order::RESUME:

			if ( each.stopping || ( !each.paused && !each.pausing ) )
				break;

			each.paused = false;
			each.pausing = false;
			each.fader.go ( 1.0f, command.frames );

			break;

		case mixer_order::SEEK:

			if ( each.stream ) {

				stream_seek ( *each.stream, command.at );

				break;

			}

			each.cursor = static_cast < uint64_t > ( command.at ) << 32;
			each.lag = 0;
			each.wrap ( );

			break;

		case mixer_order::VOLUME:

			each.volume.go ( command.value, command.frames );

			break;

		case mixer_order::PAN:

			each.pan = command.value;
			lay_voice ( command.slot );

			break;

		case mixer_order::PLACE:

			each.placed = true;
			each.toward = command.how.toward;
			lay_voice ( command.slot );

			break;

		case mixer_order::FACE:

			each.facing = command.how.facing;
			lay_voice ( command.slot );

			break;

		case mixer_order::MATRIX:

			each.custom_matrix = true;

			for ( int32_t i = 0; i < each.in_channels * out; i++ )
				each.matrix_wanted [ i ] = command.matrix [ i ];

			break;

		case mixer_order::PITCH:

			each.pitch = command.value;
			set_step ( each );

			break;

		case mixer_order::SPEED:

			each.speed = command.value;

			if ( command.number != STRETCHES_NONE )
				each.stretch = command.number;

			set_step ( each );

			break;

		case mixer_order::TONE:

			each.tone.set ( command.how.tone, command.frames );

			break;

		case mixer_order::ECHO:

			each.echo_bus = command.number;
			each.echo.go ( command.value, command.frames );

			break;

		case mixer_order::LOOPING: {

			bool wanted = command.number != 0;

			if ( each.stream ) {

				each.stream->looping.store ( command.number );

				break;

			}

			int64_t start = each.loop_start ( );
			int64_t end = each.loop_end ( );
			int64_t at = each.whole ( );

			if ( each.looping && !wanted && end > start && at >= end )
				each.cursor = ( static_cast < uint64_t > ( start + ( at - start ) % ( end - start ) ) << 32 ) | ( each.cursor & 0xFFFFFFFFull );

			each.looping = wanted;

			break;

		}

		case mixer_order::PRIORITY:

			each.priority = command.number;

			break;

		case mixer_order::ROUTE:

			each.bus = command.number >= 0 && command.number < settings.buses && buses [ command.number ].open ? command.number : MIXER_MASTER;

			break;

		default:

			break;

	}

}

void sound::mixer::hear_with ( bool headphones ) {

	settings.headphones = headphones;

	for ( int32_t slot = 0; slot < settings.voices; slot++ )
		if ( voices [ slot ].active )
			lay_voice ( slot );

}

void sound::mixer::lay_voice ( int32_t slot ) {

	voice& each = voices [ slot ];
	const speaker_layout* layout = each.placed ? speakers_with ( settings.channels ) : nullptr;

	if ( each.custom_matrix )
		return;

	if ( each.field ) {

		lay_field ( slot );

		return;

	}

	if ( heads.count > 0 )
		heads.place ( slot, settings.headphones && each.placed, each.toward );

	if ( heads.count > 0 && settings.headphones && each.placed ) {

		stock::bytes_zero ( each.matrix_wanted, sizeof ( each.matrix_wanted ) );

		return;

	}

	if ( !layout || layout->channels <= 2 ) {

		default_matrix ( each.in_channels, settings.channels, each.placed ? stock::clamp ( each.toward.x, -1.0f, 1.0f ) : each.pan, each.matrix_wanted );

		return;

	}

	for ( int32_t c = 0; c < each.in_channels; c++ )
		speakers_place ( *layout, each.toward, each.matrix_wanted + c * layout->channels );

}

void sound::mixer::lay_field ( int32_t slot ) {

	voice& each = voices [ slot ];

	fields.place ( slot, settings.headphones, each.in_channels, each.facing );

	if ( settings.headphones && fields.find ( slot ) >= 0 )
		stock::bytes_zero ( each.matrix_wanted, sizeof ( each.matrix_wanted ) );
	else
		fields.lay ( each.in_channels, each.facing, each.matrix_wanted );

}

void sound::mixer::begin_voice ( const mixer_command& command ) {

	voice& each = voices [ command.slot ];
	const clip* source = static_cast < const clip* > ( command.thing );
	const voice_settings& how = command.how;
	int32_t out = settings.channels;

	if ( each.active )
		end_voice ( command.slot );

	each = voice ( );
	each.source = source;
	each.stream = command.stream;
	each.epoch = each.stream ? each.stream->epoch_done.load ( ) : 0;
	each.sample_rate = each.stream ? each.stream->sample_rate : source->sample_rate;
	each.generation = command.generation;
	each.active = true;
	each.looping = how.looping;
	each.priority = how.priority;
	each.born = births++;
	each.bus = how.bus >= 0 && how.bus < settings.buses && buses [ how.bus ].open ? how.bus : MIXER_MASTER;
	each.in_channels = each.stream ? each.stream->channels : source->channels;
	each.quality = how.quality;
	each.start_at = how.start_at < 0 ? clock : how.start_at;
	each.cursor = static_cast < uint64_t > ( how.offset ) << 32;
	each.pitch = how.pitch;
	each.speed = how.speed;
	each.stretch = command.number;
	set_step ( each );
	each.pan = how.pan;
	each.placed = how.placed;
	each.toward = how.toward;
	each.field = ( how.field || ( !how.placed && each.in_channels > FIELDS_PLAIN_MOST ) ) && fields_order ( each.in_channels ) > 0;
	each.facing = how.facing;
	each.volume.set ( how.volume );
	each.fader.set ( how.fade_in > 0 ? 0.0f : 1.0f );
	each.fader.go ( 1.0f, how.fade_in, how.crossfade );
	each.presence.set ( 1.0f );
	each.tone.set ( how.tone, 0 );
	each.echo_bus = how.echo_bus;
	each.echo.set ( how.echo );
	each.custom_matrix = command.has_matrix;

	if ( each.field && !each.custom_matrix )
		fields.start ( command.slot, settings.headphones, each.in_channels, each.facing );

	if ( command.has_matrix ) {

		for ( int32_t i = 0; i < each.in_channels * out; i++ )
			each.matrix_wanted [ i ] = command.matrix [ i ];

	} else {

		lay_voice ( command.slot );

	}

	for ( int32_t i = 0; i < VOICE_MATRIX_ROOM; i++ )
		each.matrix_now [ i ] = each.matrix_wanted [ i ];

	if ( heads.count > 0 )
		heads.start ( command.slot, settings.headphones && each.placed && !each.custom_matrix, each.toward );

	each.wrap ( );
	reports [ command.slot ].position.store ( each.position ( ) );

}

void sound::mixer::end_voice ( int32_t slot ) {

	voice& each = voices [ slot ];

	if ( !each.active )
		return;

	each.active = false;
	each.mixed = false;
	( each.stream ? each.stream->users : each.source->users ).subtract ( 1 );
	stretches.give ( each.stretch );
	fields.leave ( slot );
	each.source = nullptr;
	each.stream = nullptr;
	reports [ slot ].mixed.store ( 0 );
	reports [ slot ].taken.store ( 0 );

}

void sound::mixer::pick_mixed ( int32_t frames ) {

	int64_t block_end = clock + frames;
	int32_t count = 0;

	for ( int32_t slot = 0; slot < settings.voices; slot++ ) {

		voice& each = voices [ slot ];

		if ( !each.active )
			continue;

		if ( each.paused || ( !each.started && each.start_at >= block_end ) ) {

			each.mixed = false;

			continue;

		}

		lineup [ count++ ] = slot;

	}

	bool held = false;

	for ( int32_t b = 0; b < settings.buses; b++ )
		held = held || ( buses [ b ].open && buses [ b ].most > 0 );

	if ( held || count > settings.mixed_voices ) {

		for ( int32_t i = 0; i < count; i++ ) {

			int32_t slot = lineup [ i ];
			const voice& each = voices [ slot ];
			int64_t rank = stock::clamp ( static_cast < int64_t > ( each.priority ), -32768ll, 32767ll ) + 32768;
			uint64_t loud = stock::float_bits ( stock::max ( each.loudness ( ), 0.0f ) ) & SCALAR_FLOAT_REST;

			keys [ slot ] = ( static_cast < uint64_t > ( rank ) << 48 ) | ( loud >> 8 << 25 ) | ( each.born & MIXER_BORN_MASK );

		}

	}

	int32_t left = held ? hold_buses ( count ) : count;
	int32_t wanted = stock::min ( left, settings.mixed_voices );

	if ( left > wanted )
		select_top ( left, wanted );

	for ( int32_t i = 0; i < count; i++ ) {

		voice& each = voices [ lineup [ i ] ];
		bool mixed = i < wanted;

		if ( each.fresh )
			each.presence.set ( mixed ? 1.0f : 0.0f );
		else if ( mixed && each.presence.target != 1.0f )
			each.presence.go ( 1.0f, MIXER_SWAP_FRAMES );
		else if ( !mixed && each.presence.target != 0.0f )
			each.presence.go ( 0.0f, MIXER_SWAP_FRAMES );

		each.mixed = mixed;

	}

}

int32_t sound::mixer::hold_buses ( int32_t count ) {

	int32_t left = count;

	for ( int32_t o = 0; o < order_count; o++ ) {

		int32_t id = order [ o ];
		int32_t most = buses [ id ].most;
		int32_t under = 0;

		if ( most <= 0 )
			continue;

		for ( int32_t i = 0; i < left; i++ )
			if ( feeds ( voices [ lineup [ i ] ].bus, id ) )
				stock::swap ( lineup [ i ], lineup [ under++ ] );

		if ( under <= most )
			continue;

		select_top ( under, most );

		for ( int32_t i = most; i < under; i++ )
			stock::swap ( lineup [ i ], lineup [ left - 1 - ( i - most ) ] );

		left -= under - most;

	}

	return left;

}

bool sound::mixer::feeds ( int32_t from, int32_t above ) const {

	for ( int32_t at = from; at >= 0; at = buses [ at ].parent )
		if ( at == above )
			return true;

	return false;

}

void sound::mixer::select_top ( int32_t count, int32_t wanted ) {

	int32_t low = 0;
	int32_t high = count - 1;

	while ( low < high ) {

		int32_t middle = low + ( high - low ) / 2;
		uint64_t a = keys [ lineup [ low ] ];
		uint64_t b = keys [ lineup [ middle ] ];
		uint64_t d = keys [ lineup [ high ] ];
		uint64_t pivot = a < b ? ( b < d ? b : ( a < d ? d : a ) ) : ( a < d ? a : ( b < d ? d : b ) );
		int32_t i = low;
		int32_t j = high;

		while ( i <= j ) {

			while ( keys [ lineup [ i ] ] > pivot )
				i++;

			while ( keys [ lineup [ j ] ] < pivot )
				j--;

			if ( i <= j ) {

				stock::swap ( lineup [ i ], lineup [ j ] );
				i++;
				j--;

			}

		}

		if ( wanted - 1 <= j )
			high = j;
		else if ( wanted - 1 >= i )
			low = i;
		else
			return;

	}

}

void sound::mixer::run_voice ( int32_t slot, int32_t frames ) {

	voice& each = voices [ slot ];
	int32_t offset = 0;

	if ( !each.started ) {

		if ( each.start_at >= clock + frames )
			return;

		offset = each.start_at > clock ? static_cast < int32_t > ( each.start_at - clock ) : 0;
		each.started = true;

	}

	each.fresh = false;

	if ( each.paused )
		return;

	int32_t count = frames - offset;

	if ( ( each.pausing || each.stopping ) && each.fader.moving ( ) )
		count = stock::min ( count, each.fader.left ( ) );

	if ( count > 0 ) {

		if ( each.waits ( count ) ) {

			if ( each.stopping || each.pausing )
				each.fader.skip ( count );

		} else if ( each.presence.now > 0.0f || each.presence.moving ( ) ) {

			render_voice ( each, offset, count );

		} else {

			each.lag = 0;
			each.advance ( count );
			each.skip_ramps ( count );

		}

	}

	if ( each.stopping && !each.fader.moving ( ) ) {

		end_voice ( slot );

		return;

	}

	if ( each.pausing && !each.fader.moving ( ) ) {

		each.pausing = false;
		each.paused = true;

	}

	if ( each.ended ( ) ) {

		end_voice ( slot );

		return;

	}

	reports [ slot ].position.store ( each.position ( ) );
	reports [ slot ].mixed.store ( each.mixed ? 1 : 0 );
	reports [ slot ].bus.store ( each.bus );
	reports [ slot ].loudness.store ( stock::float_bits ( each.loudness ( ) ) );

}

void sound::mixer::echo_voice ( voice& each, int32_t offset, int32_t frames ) {

	bool heard = each.echo_bus > MIXER_MASTER && each.echo_bus < settings.buses && buses [ each.echo_bus ].open && ( each.echo.now > 0.0f || each.echo.moving ( ) );

	if ( !heard ) {

		each.echo.skip ( frames );

		return;

	}

	bus& into = buses [ each.echo_bus ];
	int32_t given = each.field ? 1 : each.in_channels;
	float share = 1.0f / static_cast < float > ( given );

	for ( int32_t i = 0; i < frames; i++ ) {

		float sum = 0.0f;

		for ( int32_t c = 0; c < given; c++ )
			sum += staged [ c ] [ i ];

		sum *= share * ( each.echo.moving ( ) ? each.echo.value_at ( i ) : each.echo.now );

		for ( int32_t o = 0; o < settings.channels; o++ )
			into.planes [ o ] [ offset + i ] += settings.channels > SPEAKERS_LOW + 1 && o == SPEAKERS_LOW ? 0.0f : sum;

	}

	each.echo.skip ( frames );
	into.touched = true;

}

void sound::mixer::set_step ( voice& each ) {

	double pitch = static_cast < double > ( each.pitch ) * static_cast < double > ( each.speed );

	each.step = stock::clamp ( resampler_step ( each.sample_rate, settings.sample_rate, pitch ), 1ull, static_cast < uint64_t > ( VOICE_STEP_MOST ) << 32 );

	if ( each.stretch != STRETCHES_NONE )
		stretches.slots [ each.stretch ].unit.shape ( stretches_semitones ( each.speed ) );

}

bool sound::mixer::prime_voice ( voice& each ) {

	shifter& unit = stretches.slots [ each.stretch ].unit;
	int32_t lag = unit.latency ( );

	if ( each.waits ( lag ) )
		return false;

	unit.reset ( );

	for ( int32_t done = 0; done < lag; ) {

		int32_t count = stock::min ( settings.block_frames, lag - done );

		fetch_voice ( each, count );
		unit.process ( staged, count );
		done += count;

	}

	each.lag = lag;

	return true;

}

void sound::mixer::fetch_voice ( voice& each, int32_t frames ) {

	int32_t channels = each.in_channels;
	int64_t at = each.whole ( );

	if ( each.step == RESAMPLER_UNIT && static_cast < uint32_t > ( each.cursor ) == 0 ) {

		for ( int32_t c = 0; c < channels; c++ )
			each.gather ( c, at, frames, staged [ c ] );

	} else {

		int32_t before = resampler_before ( each.quality );
		int32_t after = resampler_after ( each.quality );
		int32_t need = static_cast < int32_t > ( each.ahead ( frames - 1 ) - at ) + 1 + before + after;
		uint64_t local = ( static_cast < uint64_t > ( before ) << 32 ) | ( each.cursor & 0xFFFFFFFFull );

		for ( int32_t c = 0; c < channels; c++ )
			each.gather ( c, at - before, need, scratch [ c ] );

		resample ( each.quality, scratch, staged, channels, frames, local, each.step );

	}

	each.advance ( frames );

}

void sound::mixer::render_voice ( voice& each, int32_t offset, int32_t frames ) {

	int32_t channels = each.in_channels;
	int32_t out = settings.channels;

	if ( each.stretch != STRETCHES_NONE && each.lag == 0 && !prime_voice ( each ) )
		return;

	fetch_voice ( each, frames );

	if ( each.stretch != STRETCHES_NONE )
		stretches.slots [ each.stretch ].unit.process ( staged, frames );

	each.tone.process ( staged, channels, frames, settings.sample_rate );

	float level = each.volume.now * each.fader.now * each.presence.now;

	if ( each.volume.moving ( ) || each.fader.moving ( ) || each.presence.moving ( ) ) {

		for ( int32_t i = 0; i < frames; i++ )
			envelope [ i ] = 1.0f;

		each.volume.apply ( envelope, frames );
		each.fader.apply ( envelope, frames );
		each.presence.apply ( envelope, frames );

		for ( int32_t c = 0; c < channels; c++ )
			for ( int32_t i = 0; i < frames; i++ )
				staged [ c ] [ i ] *= envelope [ i ];

		level = 1.0f;

	}

	echo_voice ( each, offset, frames );

	bus& into = buses [ buses [ each.bus ].open ? each.bus : MIXER_MASTER ];
	float share = 1.0f / static_cast < float > ( frames );
	int32_t slot = static_cast < int32_t > ( &each - voices );

	if ( heads.heard ( slot ) )
		heads.run ( slot, staged, channels, level, into.planes [ 0 ] + offset, into.planes [ 1 ] + offset, frames );

	if ( fields.heard ( slot ) )
		fields.run ( slot, staged, channels, level, into.planes [ 0 ] + offset, into.planes [ 1 ] + offset, frames );

	for ( int32_t c = 0; c < channels; c++ ) {

		const float* from = staged [ c ];

		for ( int32_t o = 0; o < out; o++ ) {

			float begin = each.matrix_now [ c * out + o ] * level;
			float end = each.matrix_wanted [ c * out + o ] * level;
			float* to = into.planes [ o ] + offset;

			if ( begin == 0.0f && end == 0.0f )
				continue;

			if ( begin == end ) {

				for ( int32_t i = 0; i < frames; i++ )
					to [ i ] += from [ i ] * begin;

			} else {

				for ( int32_t i = 0; i < frames; i++ )
					to [ i ] += from [ i ] * ( begin + ( end - begin ) * ( static_cast < float > ( i + 1 ) * share ) );

			}

		}

	}

	for ( int32_t i = 0; i < VOICE_MATRIX_ROOM; i++ )
		each.matrix_now [ i ] = each.matrix_wanted [ i ];

	into.touched = true;

}

void sound::mixer::run_inserts ( bus& each, int32_t frames ) {

	bool heard = false;
	bool keyed = false;

	for ( const bus_insert& one : each.inserts ) {

		heard = heard || ( one.unit && unit_heard ( *one.unit ) );
		keyed = keyed || ( one.unit && one.key >= 0 );

	}

	if ( each.touched )
		each.quiet = 0;

	if ( heard && !keyed && !each.touched && each.quiet >= settings.sample_rate * MIXER_TAIL_SECONDS ) {

		for ( const bus_insert& one : each.inserts )
			if ( one.unit )
				unit_advance ( *one.unit, frames );

		return;

	}

	for ( const bus_insert& one : each.inserts )
		if ( one.unit )
			unit_run ( *one.unit, each.planes, one.key >= 0 ? buses [ one.key ].planes : nullptr, frames );

	if ( each.touched || !heard )
		return;

	float peak = 0.0f;

	for ( int32_t c = 0; c < settings.channels; c++ )
		for ( int32_t i = 0; i < frames; i++ )
			peak = stock::max ( peak, stock::abs ( each.planes [ c ] [ i ] ) );

	each.quiet = peak > MIXER_TAIL_SILENT ? 0 : stock::min ( each.quiet + frames, settings.sample_rate * MIXER_TAIL_SECONDS );
	each.touched = true;

}

void sound::mixer::mix_buses ( int32_t frames ) {

	int32_t channels = settings.channels;

	for ( int32_t k = 0; k < order_count; k++ ) {

		int32_t id = order [ k ];
		bus& each = buses [ id ];

		run_inserts ( each, frames );

		if ( !each.touched ) {

			each.level.skip ( frames );

			for ( int32_t s = 0; s < MIXER_SENDS_MOST; s++ )
				each.sends [ s ].level.skip ( frames );

			continue;

		}

		if ( each.level.moving ( ) ) {

			for ( int32_t i = 0; i < frames; i++ )
				envelope [ i ] = 1.0f;

			each.level.apply ( envelope, frames );

			for ( int32_t c = 0; c < channels; c++ )
				for ( int32_t i = 0; i < frames; i++ )
					each.planes [ c ] [ i ] *= envelope [ i ];

		} else if ( each.level.now != 1.0f ) {

			float gain = each.level.now;

			for ( int32_t c = 0; c < channels; c++ )
				for ( int32_t i = 0; i < frames; i++ )
					each.planes [ c ] [ i ] *= gain;

		}

		if ( id == MIXER_MASTER )
			continue;

		note_peak ( id, frames );

		bus& parent = buses [ each.parent ];

		for ( int32_t c = 0; c < channels; c++ )
			for ( int32_t i = 0; i < frames; i++ )
				parent.planes [ c ] [ i ] += each.planes [ c ] [ i ];

		parent.touched = true;

		for ( int32_t s = 0; s < MIXER_SENDS_MOST; s++ ) {

			bus_send& path = each.sends [ s ];

			if ( path.to < 0 )
				continue;

			bus& target = buses [ path.to ];

			if ( path.level.moving ( ) ) {

				for ( int32_t i = 0; i < frames; i++ )
					envelope [ i ] = 1.0f;

				path.level.apply ( envelope, frames );

				for ( int32_t c = 0; c < channels; c++ )
					for ( int32_t i = 0; i < frames; i++ )
						target.planes [ c ] [ i ] += each.planes [ c ] [ i ] * envelope [ i ];

			} else if ( path.level.now != 0.0f ) {

				float gain = path.level.now;

				for ( int32_t c = 0; c < channels; c++ )
					for ( int32_t i = 0; i < frames; i++ )
						target.planes [ c ] [ i ] += each.planes [ c ] [ i ] * gain;

			}

			target.touched = true;

		}

	}

}

void sound::mixer::write_taps ( int32_t frames ) {

	for ( int32_t b = 0; b < settings.buses; b++ )
		if ( buses [ b ].open && buses [ b ].listener )
			tap_write ( *buses [ b ].listener, buses [ b ].planes, frames );

}

void sound::mixer::take_tap ( int32_t id, tap* listener ) {

	for ( int32_t b = 0; b < settings.buses; b++ ) {

		tap*& held = buses [ b ].listener;

		if ( !held || ( b != id && held != listener ) )
			continue;

		held->users.subtract ( 1 );
		held = nullptr;

	}

	buses [ id ].listener = listener;

	if ( listener )
		listener->started.store ( clock - listener->written.load ( ) );

}

void sound::mixer::note_peak ( int32_t id, int32_t frames ) {

	float most = 0.0f;

	for ( int32_t c = 0; c < settings.channels; c++ )
		for ( int32_t i = 0; i < frames; i++ )
			most = stock::max ( most, stock::abs ( buses [ id ].planes [ c ] [ i ] ) );

	uint32_t noted = stock::float_bits ( most );
	uint32_t known = peaks [ id ].load ( );

	while ( noted > known && !peaks [ id ].swap_if ( known, noted ) )
		stock::cpu_rest ( );

}

float sound::mixer::take_peak ( int32_t which ) {

	if ( !started ( ) || which < 0 || which >= settings.buses )
		return 0.0f;

	return stock::float_from_bits ( peaks [ which ].exchange ( 0 ) );

}

void sound::mixer::obey_bus ( const mixer_command& command ) {

	int32_t id = command.slot;

	if ( id < 0 || id >= settings.buses ) {

		refused_shown.add ( 1 );

		return;

	}

	bus& each = buses [ id ];

	if ( command.order == mixer_order::BUS_OPEN ) {

		int32_t parent = command.number;

		if ( id == MIXER_MASTER || each.open || parent < 0 || parent >= settings.buses || !buses [ parent ].open ) {

			refused_shown.add ( 1 );

			return;

		}

		each.open = true;
		each.parent = parent;
		each.gain = 1.0f;
		each.level.set ( 1.0f );
		order_stale = true;
		mark_solo ( );
		refresh_levels ( 0 );

		return;

	}

	if ( !each.open || ( id == MIXER_MASTER && ( command.order == mixer_order::BUS_CLOSE || command.order == mixer_order::BUS_PARENT ) ) ) {

		refused_shown.add ( 1 );

		return;

	}

	switch ( command.order ) {

		case mixer_order::BUS_CLOSE:

			shut_bus ( id );

			break;

		case mixer_order::BUS_PARENT: {

			int32_t parent = command.number;

			if ( parent < 0 || parent >= settings.buses || parent == id || !buses [ parent ].open || reaches ( parent, id ) ) {

				refused_shown.add ( 1 );

				break;

			}

			each.parent = parent;
			order_stale = true;
			mark_solo ( );
			refresh_levels ( MIXER_SWAP_FRAMES );

			break;

		}

		case mixer_order::BUS_GAIN:

			each.gain = command.value;
			refresh_levels ( command.frames );

			break;

		case mixer_order::BUS_MUTE:

			each.mute = command.number != 0;
			refresh_levels ( MIXER_SWAP_FRAMES );

			break;

		case mixer_order::BUS_SOLO:

			each.solo = command.number != 0;
			mark_solo ( );
			refresh_levels ( MIXER_SWAP_FRAMES );

			break;

		case mixer_order::BUS_MOST:

			each.most = command.number;

			break;

		case mixer_order::BUS_SEND: {

			int32_t to = static_cast < int32_t > ( command.at );

			if ( command.number < 0 || command.number >= MIXER_SENDS_MOST || id == MIXER_MASTER ) {

				refused_shown.add ( 1 );

				break;

			}

			bus_send& path = each.sends [ command.number ];

			if ( to < 0 ) {

				path.to = -1;
				path.level.set ( 0.0f );
				order_stale = true;

				break;

			}

			if ( to >= settings.buses || to == id || !buses [ to ].open || reaches ( to, id ) ) {

				refused_shown.add ( 1 );

				break;

			}

			if ( path.to != to ) {

				path.to = to;
				path.level.set ( command.frames > 0 ? 0.0f : command.value );
				order_stale = true;

			}

			path.level.go ( command.value, command.frames );

			break;

		}

		case mixer_order::BUS_INSERT:

			if ( command.number < 0 || command.number >= MIXER_INSERTS_MOST ) {

				refused_shown.add ( 1 );

				break;

			}

			each.inserts [ command.number ].unit = static_cast < effect_unit* > ( const_cast < void* > ( command.thing ) );
			each.inserts [ command.number ].key = -1;
			each.quiet = 0;
			order_stale = true;

			if ( command.at >= 0 ) {

				int32_t key = static_cast < int32_t > ( command.at );

				if ( !command.thing || key >= settings.buses || key == id || !buses [ key ].open || reaches ( id, key ) ) {

					refused_shown.add ( 1 );

					break;

				}

				each.inserts [ command.number ].key = key;

			}

			break;

		case mixer_order::BUS_TAP:

			take_tap ( id, static_cast < tap* > ( const_cast < void* > ( command.thing ) ) );

			break;

		case mixer_order::EFFECT_SET:

			if ( command.number < 0 || command.number >= MIXER_INSERTS_MOST || !each.inserts [ command.number ].unit ) {

				refused_shown.add ( 1 );

				break;

			}

			unit_set ( *each.inserts [ command.number ].unit, static_cast < int32_t > ( command.at ), command.value, command.frames );

			break;

		default:

			break;

	}

}

void sound::mixer::shut_bus ( int32_t id ) {

	for ( int32_t b = 0; b < settings.buses; b++ ) {

		bus& other = buses [ b ];

		if ( !other.open )
			continue;

		if ( other.parent == id )
			other.parent = MIXER_MASTER;

		for ( int32_t s = 0; s < MIXER_SENDS_MOST; s++ ) {

			if ( other.sends [ s ].to != id )
				continue;

			other.sends [ s ].to = -1;
			other.sends [ s ].level.set ( 0.0f );

		}

		for ( bus_insert& one : other.inserts )
			if ( one.key == id )
				one.key = -1;

	}

	for ( int32_t slot = 0; slot < settings.voices; slot++ )
		if ( voices [ slot ].active && voices [ slot ].bus == id )
			voices [ slot ].bus = MIXER_MASTER;

	float* planes [ MIXER_CHANNELS_MOST ];

	take_tap ( id, nullptr );

	for ( int32_t c = 0; c < MIXER_CHANNELS_MOST; c++ )
		planes [ c ] = buses [ id ].planes [ c ];

	buses [ id ] = bus ( );

	for ( int32_t c = 0; c < MIXER_CHANNELS_MOST; c++ )
		buses [ id ].planes [ c ] = planes [ c ];

	order_stale = true;
	mark_solo ( );
	refresh_levels ( MIXER_SWAP_FRAMES );

}

bool sound::mixer::reaches ( int32_t from, int32_t to ) const {

	int32_t stack [ MIXER_BUSES_MOST * ( MIXER_SENDS_MOST + MIXER_INSERTS_MOST + 1 ) + 1 ];
	bool seen [ MIXER_BUSES_MOST ] = { };
	int32_t used = 0;

	stack [ used++ ] = from;

	while ( used > 0 ) {

		int32_t at = stack [ --used ];

		if ( at == to )
			return true;

		if ( at < 0 || seen [ at ] )
			continue;

		seen [ at ] = true;

		const bus& each = buses [ at ];

		if ( each.parent >= 0 )
			stack [ used++ ] = each.parent;

		for ( int32_t s = 0; s < MIXER_SENDS_MOST; s++ )
			if ( each.sends [ s ].to >= 0 )
				stack [ used++ ] = each.sends [ s ].to;

		for ( int32_t b = 0; b < settings.buses; b++ )
			for ( const bus_insert& one : buses [ b ].inserts )
				if ( buses [ b ].open && one.key == at )
					stack [ used++ ] = b;

	}

	return false;

}

void sound::mixer::sort_buses ( ) {

	int32_t waiting [ MIXER_BUSES_MOST ] = { };
	int32_t ready [ MIXER_BUSES_MOST ];
	int32_t ready_count = 0;

	for ( int32_t b = 0; b < settings.buses; b++ ) {

		const bus& each = buses [ b ];

		if ( !each.open )
			continue;

		if ( each.parent >= 0 )
			waiting [ each.parent ]++;

		for ( int32_t s = 0; s < MIXER_SENDS_MOST; s++ )
			if ( each.sends [ s ].to >= 0 )
				waiting [ each.sends [ s ].to ]++;

		for ( const bus_insert& one : each.inserts )
			if ( one.key >= 0 )
				waiting [ b ]++;

	}

	for ( int32_t b = settings.buses - 1; b >= 0; b-- )
		if ( buses [ b ].open && waiting [ b ] == 0 )
			ready [ ready_count++ ] = b;

	order_count = 0;

	while ( ready_count > 0 ) {

		int32_t at = ready [ --ready_count ];
		const bus& each = buses [ at ];

		order [ order_count++ ] = at;

		if ( each.parent >= 0 && --waiting [ each.parent ] == 0 )
			ready [ ready_count++ ] = each.parent;

		for ( int32_t s = 0; s < MIXER_SENDS_MOST; s++ )
			if ( each.sends [ s ].to >= 0 && --waiting [ each.sends [ s ].to ] == 0 )
				ready [ ready_count++ ] = each.sends [ s ].to;

		for ( int32_t b = 0; b < settings.buses; b++ )
			for ( const bus_insert& one : buses [ b ].inserts )
				if ( buses [ b ].open && one.key == at && --waiting [ b ] == 0 )
					ready [ ready_count++ ] = b;

	}

	order_stale = false;

}

void sound::mixer::mark_solo ( ) {

	solo_any = false;

	for ( int32_t b = 0; b < settings.buses; b++ )
		solo_any = solo_any || ( buses [ b ].open && buses [ b ].solo );

	for ( int32_t b = 0; b < settings.buses; b++ )
		buses [ b ].heard = !solo_any;

	if ( !solo_any )
		return;

	for ( int32_t b = 0; b < settings.buses; b++ ) {

		if ( !buses [ b ].open || !buses [ b ].solo )
			continue;

		for ( int32_t up = b; up >= 0; up = buses [ up ].parent )
			buses [ up ].heard = true;

	}

	for ( int32_t b = 0; b < settings.buses; b++ ) {

		if ( !buses [ b ].open )
			continue;

		for ( int32_t up = b; up >= 0; up = buses [ up ].parent ) {

			if ( buses [ up ].solo ) {

				buses [ b ].heard = true;

				break;

			}

		}

	}

}

void sound::mixer::refresh_levels ( int32_t frames ) {

	for ( int32_t b = 0; b < settings.buses; b++ ) {

		bus& each = buses [ b ];

		if ( !each.open )
			continue;

		float wanted = each.mute || !each.heard ? 0.0f : each.gain;

		if ( wanted != each.level.target )
			each.level.go ( wanted, frames );

	}

}

sound::mixer_moment::mixer_moment ( mixer& mixing, int64_t frame ) : of ( mixing ), before ( mixing.due ) {

	of.due = frame;

}

sound::mixer_moment::~mixer_moment ( ) {

	of.due = before;

}