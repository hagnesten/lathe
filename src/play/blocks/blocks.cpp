#include "play/blocks/blocks.h"
#include "stock/math/scalar/scalar.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"
#include "stock/numbers/random/random.h"

void play::blocks_take ( block_rack& rack, const stock::list < code::module_block >& from ) {

	for ( const code::module_block& one : from ) {

		sound::block_kind* kind = blocks_find ( rack, one.name );

		if ( !kind ) {

			kind = stock::create < sound::block_kind > ( stock::memory_tag::SOUND );
			kind->name = one.name;
			rack.kinds.push ( kind );

		}

		stock::spin_hold hold ( kind->busy );

		if ( !blocks_same ( *kind, one ) )
			blocks_learn ( *kind, one );

		kind->run = one.run;

	}

	for ( sound::block_kind* kind : rack.kinds ) {

		stock::spin_hold hold ( kind->busy );

		if ( !kind->run )
			kind->version.add ( 1 );

	}

}

void play::blocks_learn ( sound::block_kind& kind, const code::module_block& from ) {

	kind.version.add ( 1 );
	kind.channels = from.channels;
	kind.defaults = from.defaults;
	kind.knob_count = stock::min ( from.knobs.count ( ), BLOCK_KNOBS_MOST );

	for ( int32_t k = 0; k < kind.knob_count; k++ ) {

		sound::block_knob& knob = kind.knobs [ k ];

		knob.name = from.knobs [ k ].name;
		knob.offset = from.knobs [ k ].offset;
		knob.least = from.knobs [ k ].least;
		knob.most = from.knobs [ k ].most;
		knob.usual = from.knobs [ k ].usual;
		knob.wanted.store ( stock::float_bits ( knob.usual ) );
		knob.glide.store ( 0 );

	}

}

bool play::blocks_same ( const sound::block_kind& kind, const code::module_block& from ) {

	bool same = kind.channels == from.channels && kind.knob_count == from.knobs.count ( ) && kind.defaults.count ( ) == from.defaults.count ( ) && stock::bytes_equal ( kind.defaults.data ( ), from.defaults.data ( ), kind.defaults.count ( ) );

	for ( int32_t k = 0; same && k < kind.knob_count; k++ )
		same = kind.knobs [ k ].name == from.knobs [ k ].name && kind.knobs [ k ].offset == from.knobs [ k ].offset && kind.knobs [ k ].least == from.knobs [ k ].least && kind.knobs [ k ].most == from.knobs [ k ].most;

	return same;

}

void play::blocks_drop ( block_rack& rack ) {

	for ( sound::block_kind* kind : rack.kinds ) {

		stock::spin_hold hold ( kind->busy );

		if ( !kind->filed )
			kind->run = nullptr;

	}

}

sound::block_kind* play::blocks_find ( const block_rack& rack, const stock::text& name ) {

	stock::text bare = sound::block_named ( name ) ? name.part ( 0, name.size ( ) - stock::length ( BLOCK_EXTENSION ) ) : name;

	for ( sound::block_kind* kind : rack.kinds )
		if ( kind->name == bare )
			return kind;

	return nullptr;

}

sound::voice_id play::blocks_play ( block_rack& rack, sound::mixer& mixer, sound::block_kind& kind, const sound::voice_settings& how ) {

	block_voice* free = nullptr;

	for ( block_voice* each : rack.voices )
		if ( each->source.users.load ( ) == 0 && each->source.channels == kind.channels )
			free = each;

	if ( !free ) {

		free = stock::create < block_voice > ( stock::memory_tag::SOUND );
		rack.voices.push ( free );

	}

	free->kind = &kind;

	if ( !kind.run || !sound::stream_open_block ( free->source, kind, mixer.settings.sample_rate ) )
		return sound::voice_id ( );

	free->source.looping.store ( how.looping ? 1 : 0 );

	if ( kind.seed >= 0 ) {

		stock::random_state chance = stock::random_seeded ( ++rack.started );

		stock::bytes_copy ( free->source.code.memory + kind.seed, &chance, sizeof ( chance ) );

	}

	return mixer.play_stream ( free->source, how );

}

bool play::blocks_tune ( block_rack& rack, const stock::text& name, const char* setting, float value, int32_t glide_frames ) {

	sound::block_kind* kind = blocks_find ( rack, name );
	int32_t knob = kind && setting ? sound::block_find_knob ( *kind, setting ) : -1;

	if ( knob < 0 || !stock::is_finite ( value ) )
		return false;

	kind->knobs [ knob ].glide.store ( glide_frames );
	kind->knobs [ knob ].wanted.store ( stock::float_bits ( sound::block_fit ( *kind, knob, value ) ) );

	return true;

}

void play::blocks_reclaim ( block_rack& rack ) {

	int32_t spare = 0;

	for ( int32_t i = rack.voices.count ( ) - 1; i >= 0; i-- ) {

		if ( rack.voices [ i ]->source.users.load ( ) != 0 || ++spare <= BLOCKS_SPARE_MOST )
			continue;

		stock::destroy ( rack.voices [ i ] );
		rack.voices.remove ( i );

	}

}

void play::blocks_stop ( block_rack& rack ) {

	for ( block_voice* each : rack.voices )
		stock::destroy ( each );

	for ( sound::block_kind* kind : rack.kinds )
		stock::destroy ( kind );

	rack.voices.clear ( );
	rack.kinds.clear ( );

}