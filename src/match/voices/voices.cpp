#include "match/voices/voices.h"
#include "world/queries/queries.h"
#include "sdk/lathe/lathe.h"
#include "stock/memory/allocator/allocator.h"
#include "stock/memory/bytes/bytes.h"

match::voices::~voices ( ) {

	voices_stop ( *this );

}

void match::voices_talk ( voices& of, bool on ) {

	if ( on && !of.talking && of.own )
		sound::microphone_skip ( of.own->from );

	of.refused = of.refused && of.talking;
	of.talking = on;

}

void match::voices_stop ( voices& of ) {

	stock::destroy ( of.own );
	of.own = nullptr;

}

bool match::voices_send ( voices& of, net::client_side& session, int64_t now ) {

	bool allowed = of.talking && session.welcomed && !session.watching && session.settings.voice.bytes > 0;

	if ( !allowed || of.refused ) {

		if ( of.own )
			of.own->loud = 0.0f;

		if ( of.own && now - of.own->last > VOICES_KEPT )
			voices_stop ( of );

		return true;

	}

	if ( !of.own ) {

		of.own = stock::create < voice_sender > ( stock::memory_tag::SOUND );
		sound::talking_begin ( of.own->mouth );
		of.refused = !sound::microphone_open ( of.own->from );

		if ( of.refused )
			voices_stop ( of );

		if ( of.refused )
			return false;

	}

	voice_sender& own = *of.own;
	float samples [ SPEECH_HOP ];

	own.last = now;

	while ( sound::microphone_frame ( own.from, samples ) ) {

		own.loud = sound::talking_loudness ( samples );
		own.quiet = own.loud > VOICES_QUIET ? 0 : own.quiet + 1;
		own.number++;
		sound::talking_frame ( own.mouth, samples, session.settings.voice.bytes, own.bytes );

		if ( own.quiet < VOICES_HANG )
			net::client_side_speak ( session, own.number, own.bytes );

	}

	return true;

}

void match::voices_play ( joined& to, int64_t now ) {

	play::hearing_state& ears = to.play->hearing;
	int32_t most = stock::min ( to.session.settings.voice.heard, to.session.room );

	for ( const net::spoken& one : to.session.spoken_by )
		play::speakers_hear ( ears.speakers, one.slot, one.number, one.away, one.bytes, most, now );

	to.session.spoken_by.clear ( );

	if ( to.session.settings.voice.range > 0.0f )
		voices_place ( *to.play->in, ears, to.session.settings.voice.range );

	int32_t bus = sound::rig_bus_id ( ears.rig, SPEAKERS_BUS );

	play::speakers_play ( ears.speakers, ears.mixer, bus == RIG_NONE ? MIXER_MASTER : bus, now );

}

void match::voices_place ( world::world& in, play::hearing_state& ears, float range ) {

	world::query players;
	world::query_walk walk;
	world::query_chunk chunk;

	for ( play::speaker* one : ears.speakers.lines ) {

		stock::vector3d above = ears.listeners.empty ( ) ? stock::vector3d ( ) : ears.listeners [ 0 ].place;

		above.y += one->away * range / 255.0;
		voices_shape ( ears, above, range, *one );

	}

	world::query_add ( players, in.types.net_entity, world::query_access::READ );
	world::query_add ( players, in.types.net_input, world::query_access::READ );
	world::query_add ( players, in.types.position, world::query_access::READ );

	while ( world::query_next ( in, players, walk, chunk ) ) {

		for ( int32_t r = 0; r < chunk.count; r++ ) {

			lathe::net_entity who;
			double place [ 3 ] = { };

			stock::bytes_copy ( &who, chunk.arrays [ 0 ] + static_cast < int64_t > ( r ) * TYPES_NET_ENTITY_SIZE, sizeof ( who ) );
			stock::bytes_copy ( place, chunk.arrays [ 2 ] + static_cast < int64_t > ( r ) * static_cast < int64_t > ( sizeof ( place ) ), sizeof ( place ) );

			play::speaker* one = play::speakers_find ( ears.speakers, who.owner );

			if ( one )
				voices_shape ( ears, { place [ 0 ], place [ 1 ], place [ 2 ] }, range, *one );

		}

	}

}

void match::voices_shape ( const play::hearing_state& ears, const stock::vector3d& place, float range, play::speaker& one ) {

	const play::listener nobody;
	int32_t count = stock::max ( ears.listeners.count ( ), 1 );
	lathe::sound_3d shape;

	shape.near = SPEAKERS_NEAR;
	shape.far = range;
	one.gain = 0.0f;
	one.pan = 0.0f;

	for ( int32_t i = 0; i < count; i++ ) {

		const play::listener& ear = ears.listeners.empty ( ) ? nobody : ears.listeners [ i ];
		play::hearing_way way = play::hearing_shape ( ear, ears.around, shape, place, stock::quaternion ( ), play::motion ( ) );

		if ( way.gain <= one.gain )
			continue;

		one.gain = way.gain;
		one.pan = way.toward.x;

	}

}

bool match::voices_speaking ( const voices& of, const joined& at, int32_t slot ) {

	if ( slot == at.session.slot )
		return of.own && of.own->loud > VOICES_QUIET;

	return play::speakers_speaks ( at.play->hearing.speakers, slot );

}