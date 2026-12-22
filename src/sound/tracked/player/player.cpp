#include "sound/tracked/player/player.h"
#include "sound/mixing/resampler/resampler.h"
#include "stock/math/exponential/exponential.h"
#include "stock/math/scalar/scalar.h"
#include "stock/math/trigonometry/trigonometry.h"

void sound::player_start ( tracked_player& player, const tracked_song& song, int32_t rate ) {

	resampler_prepare ( );
	player = tracked_player ( );
	player.song = &song;
	player.rate = rate;
	player.speed = song.speed;
	player.tempo = song.tempo;
	player.volume = song.volume;

	for ( int32_t i = 0; i < song.orders.count ( ) * TRACKED_ROWS_MOST; i++ )
		player.seen.push ( -1 );

	for ( int32_t i = 0; i < TRACKED_CHANNELS_MOST; i++ ) {

		player.channels [ i ].place = song.places [ i ];
		player.channels [ i ].level = song.volumes [ i ];

	}

	player_settle ( player );

}

int32_t sound::player_spot ( const tracked_player& player ) {

	return player.order * TRACKED_ROWS_MOST + player.row;

}

void sound::player_settle ( tracked_player& player ) {

	const tracked_song& song = *player.song;
	int32_t ends = 0;

	for ( int32_t tries = 0; tries <= song.orders.count ( ) * 3; tries++ ) {

		if ( player.order >= song.orders.count ( ) || song.orders [ player.order ] == TRACKED_ORDER_END ) {

			player.order = ends++ == 0 ? song.restart : 0;
			player.row = 0;

		} else if ( song.orders [ player.order ] >= song.patterns.count ( ) ) {

			player.order++;
			player.row = 0;

		} else {

			break;

		}

	}

	if ( player.row >= song.patterns [ song.orders [ player.order ] ].rows )
		player.row = 0;

}

void sound::player_run ( tracked_player& player, float* left, float* right, int32_t frames ) {

	for ( int32_t done = 0; done < frames; ) {

		if ( player.frame >= player.until )
			player_tick ( player );

		int32_t part = static_cast < int32_t > ( stock::min ( player.until - player.frame, static_cast < int64_t > ( stock::min ( frames - done, TRACKED_BLOCK ) ) ) );

		for ( tracked_voice& each : player.voices ) {

			if ( each.sample && player.silent )
				tracked_voice_skip ( each, part );
			else if ( each.sample )
				tracked_voice_run ( each, left + done, right + done, part );

		}

		player.frame += part;
		done += part;

	}

}

void sound::player_rest ( tracked_player& player ) {

	for ( tracked_voice& each : player.voices )
		player_silence ( each );

	player.until = player.frame + TRACKED_FALL;

}

void sound::player_tick ( tracked_player& player ) {

	int32_t channels = player.song->channels;

	if ( player.tick >= player.ticks ) {

		player.tick = 0;

		if ( player.again > 0 ) {

			player.again--;

		} else {

			if ( player.begun )
				player_ahead ( player );

			player_row ( player );

		}

	}

	for ( int32_t c = 0; c < channels; c++ ) {

		tracked_channel& at = player.channels [ c ];

		at.bend = 0.0;
		at.wide = 0.0;
		at.lean = 0.0;
		at.trembling = 0;
		at.quiet = false;

		for ( int32_t lane = TRACKED_LANES - 1; lane >= 0; lane-- )
			player_effect ( player, c, lane, player.tick == 0 );

	}

	for ( tracked_voice& each : player.voices )
		if ( each.sample )
			player_shape ( player, each );

	player.tick++;
	player.due += player.rate * 2.5 / player.tempo;
	player.until = stock::max ( stock::round_to_int64 ( player.due ), player.frame + 1 );

}

void sound::player_ahead ( tracked_player& player ) {

	player.order = player.next_order;
	player.row = player.next_row;
	player_settle ( player );

}

void sound::player_row ( tracked_player& player ) {

	const tracked_song& song = *player.song;
	const tracked_pattern& pattern = song.patterns [ song.orders [ player.order ] ];
	int64_t& seen = player.seen [ player_spot ( player ) ];

	player.around = seen;
	seen = player.frame;
	player.begun = true;
	player.next_order = player.order;
	player.next_row = player.row + 1;

	if ( player.next_row >= pattern.rows ) {

		player.next_order++;
		player.next_row = 0;

	}

	for ( int32_t c = 0; c < song.channels; c++ ) {

		tracked_channel& at = player.channels [ c ];

		at.cell = pattern.cells [ player.row * song.channels + c ];

		for ( const tracked_effect& one : at.cell.effects )
			if ( one.act == tracked_act::SPEED && one.value > 0 )
				player.speed = one.value;

	}

	player.ticks = player.speed;

	for ( int32_t c = 0; c < song.channels; c++ ) {

		tracked_channel& at = player.channels [ c ];
		bool late = false;

		at.tune = -1;

		for ( const tracked_effect& one : at.cell.effects ) {

			late = late || ( one.act == tracked_act::LATE && one.value > 0 );

			if ( one.act == tracked_act::HOLD_TICKS )
				player.ticks += one.value;

			if ( one.act == tracked_act::HOLD_ROWS )
				player.again = one.value;

			if ( one.act == tracked_act::TUNE )
				at.tune = one.value;

		}

		if ( !late )
			player_begin ( player, c );

	}

}

double sound::player_turn ( const tracked_player& player, double note, double rate ) {

	double octaves = ( note - TRACKED_MIDDLE ) / 12.0 + stock::log2 ( rate / TRACKED_RATE );

	return player.song->even ? ( octaves * 12.0 + TRACKED_MIDDLE ) * TRACKED_UNITS : TRACKED_PERIOD * stock::exp2 ( -octaves );

}

double sound::player_hertz ( const tracked_player& player, double turn ) {

	return player.song->even ? TRACKED_RATE * stock::exp2 ( ( turn / TRACKED_UNITS - TRACKED_MIDDLE ) / 12.0 ) : TRACKED_RATE * TRACKED_PERIOD / turn;

}

double sound::player_moved ( const tracked_player& player, double turn, double units ) {

	return player.song->even ? stock::clamp ( turn + units, 0.0, TRACKED_TURN_MOST ) : stock::clamp ( turn - units, TRACKED_PERIOD_LEAST, TRACKED_PERIOD_MOST );

}

bool sound::player_letters ( const tracked_player& player ) {

	return player.song->kind == tracked_kind::S3M || player.song->kind == tracked_kind::IT;

}

double sound::player_wave ( tracked_player& player, const tracked_wave& wave ) {

	double share = static_cast < double > ( wave.at & ( TRACKED_CYCLE - 1 ) ) / TRACKED_CYCLE;
	uint32_t mixed = static_cast < uint32_t > ( player.frame ) * 2654435761u;

	switch ( wave.shape & 7 ) {

		case TRACKED_WAVE_FALL:

			return 1.0 - share * 2.0;

		case TRACKED_WAVE_SQUARE:

			return share < 0.5 ? 1.0 : -1.0;

		case TRACKED_WAVE_ANY:

			return static_cast < double > ( mixed >> 16 ) / 32768.0 - 1.0;

		case TRACKED_WAVE_RISE:

			return share * 2.0 - 1.0;

		default:

			return stock::sin ( share * 2.0 * stock::pi );

	}

}

int32_t sound::player_value ( tracked_player& player, tracked_channel& at, int32_t lane ) {

	tracked_kind kind = player.song->kind;
	tracked_act act = at.cell.effects [ lane ].act;
	int32_t value = at.cell.effects [ lane ].value;
	int32_t bank = 0;

	switch ( act ) {

		case tracked_act::GLIDE_FADE:
		case tracked_act::VIBRATO_FADE:
		case tracked_act::FADE:

			act = tracked_act::FADE;
			bank = lane;

			break;

		case tracked_act::SLIDE_UP:
		case tracked_act::SLIDE_DOWN:

			act = player_letters ( player ) ? tracked_act::SLIDE_DOWN : act;

			break;

		case tracked_act::GLIDE:

			act = player.song->linked ? tracked_act::SLIDE_DOWN : act;

			break;

		case tracked_act::VIBRATO:
		case tracked_act::FINE_VIBRATO:

			act = tracked_act::VIBRATO;

			break;

		case tracked_act::OFFSET:
		case tracked_act::TREMOLO:
		case tracked_act::PLACE_SHAKE:

			break;

		case tracked_act::ARPEGGIO:

			if ( !player_letters ( player ) )
				return value;

			break;

		case tracked_act::TREMOR:
		case tracked_act::REPEAT:
		case tracked_act::CHANNEL_FADE:
		case tracked_act::SONG_FADE:
		case tracked_act::PLACE_SLIDE:
		case tracked_act::FINE_UP:
		case tracked_act::FINE_DOWN:
		case tracked_act::FINER_UP:
		case tracked_act::FINER_DOWN:
		case tracked_act::FINE_FADE_UP:
		case tracked_act::FINE_FADE_DOWN:

			bank = lane;

			break;

		case tracked_act::TEMPO:

			if ( kind != tracked_kind::IT )
				return value;

			break;

		default:

			return value;

	}

	bool forgets = kind == tracked_kind::MOD && act != tracked_act::GLIDE && act != tracked_act::VIBRATO && act != tracked_act::TREMOLO && act != tracked_act::OFFSET;
	bool pairs = act == tracked_act::VIBRATO || act == tracked_act::TREMOLO || act == tracked_act::PLACE_SHAKE;

	if ( forgets || ( kind == tracked_kind::XM && lane == 1 && act != tracked_act::GLIDE && act != tracked_act::VIBRATO ) )
		return value;

	if ( kind == tracked_kind::S3M && act != tracked_act::GLIDE && act != tracked_act::VIBRATO && act != tracked_act::OFFSET )
		act = tracked_act::NONE;

	uint8_t& kept = at.memory [ bank ] [ static_cast < int32_t > ( act ) ];

	if ( pairs ) {

		value |= ( value & 240 ) == 0 ? kept & 240 : 0;
		value |= ( value & 15 ) == 0 ? kept & 15 : 0;

	}

	kept = value != 0 ? static_cast < uint8_t > ( value ) : kept;

	return kept;

}

sound::tracked_voice* sound::player_voice ( tracked_player& player, int32_t channel ) {

	int32_t which = player.channels [ channel ].voice;

	if ( which < 0 )
		return nullptr;

	tracked_voice& voice = player.voices [ which ];

	return voice.sample && !voice.behind && !voice.falls && voice.channel == channel ? &voice : nullptr;

}

int32_t sound::player_free ( tracked_player& player ) {

	int32_t oldest = 0;

	for ( int32_t i = 0; i < TRACKED_VOICES; i++ ) {

		const tracked_voice& one = player.voices [ i ];
		const tracked_voice& old = player.voices [ oldest ];

		if ( !one.sample )
			return i;

		if ( one.behind != old.behind ? one.behind : one.order < old.order )
			oldest = i;

	}

	return oldest;

}

void sound::player_silence ( tracked_voice& voice ) {

	voice.falls = true;
	voice.behind = true;
	voice.goals [ 0 ] = 0.0f;
	voice.goals [ 1 ] = 0.0f;

}

void sound::player_end ( tracked_voice& voice, tracked_after how ) {

	if ( how == tracked_after::CUT )
		player_silence ( voice );

	if ( how == tracked_after::FADE )
		voice.fading = true;

	if ( how != tracked_after::LIFT )
		return;

	tracked_voice_lift ( voice );

	if ( voice.player && ( !voice.player->volume.on || voice.player->volume.loop ) )
		voice.fading = true;

}

void sound::player_reset ( tracked_player& player, tracked_channel& at, tracked_voice& voice ) {

	bool letters = player_letters ( player );

	voice.held = true;
	voice.fading = false;
	voice.fade = 1.0;
	voice.shake_at = 0;
	voice.shake_deep = 0.0;

	if ( !letters || !voice.player->volume.carry )
		voice.volume_ramp = tracked_ramp ( );

	if ( !letters || !voice.player->place.carry )
		voice.place_ramp = tracked_ramp ( );

	if ( !letters || !voice.player->pitch.carry )
		voice.pitch_ramp = tracked_ramp ( );

	if ( !at.shake.keeps )
		at.shake.at = 0;

	if ( !at.tremble.keeps )
		at.tremble.at = 0;

}

void sound::player_begin ( tracked_player& player, int32_t channel ) {

	tracked_channel& at = player.channels [ channel ];
	const tracked_song& song = *player.song;
	const tracked_cell& cell = at.cell;
	tracked_voice* voice = player_voice ( player, channel );
	bool glides = false;

	for ( const tracked_effect& one : cell.effects )
		glides = glides || one.act == tracked_act::GLIDE || one.act == tracked_act::GLIDE_FADE;

	if ( cell.instrument > 0 )
		at.instrument = cell.instrument;

	bool known = at.instrument > 0 && at.instrument <= song.instruments.count ( );
	bool plays = cell.note > 0 && cell.note <= TRACKED_NOTES;

	if ( cell.note == TRACKED_NOTE_CUT && voice )
		player_silence ( *voice );

	if ( cell.note == TRACKED_NOTE_FADE && voice )
		player_end ( *voice, tracked_after::FADE );

	if ( cell.note == TRACKED_NOTE_LIFT && voice ) {

		player_end ( *voice, tracked_after::LIFT );
		voice->fading = voice->fading || song.kind == tracked_kind::XM;

		if ( song.kind == tracked_kind::XM && !voice->player->volume.on )
			at.volume = 0;

	}

	if ( plays && glides && voice ) {

		const tracked_instrument& player_of = known ? song.instruments [ at.instrument - 1 ] : *voice->player;

		at.note = player_of.notes [ cell.note - 1 ];
		at.goal = player_turn ( player, at.note, voice->sample->rate );

	} else if ( plays && known ) {

		player_note ( player, channel, cell.note - 1, cell.instrument > 0 );
		voice = player_voice ( player, channel );

	}

	if ( cell.instrument > 0 && voice && cell.note <= TRACKED_NOTES ) {

		at.volume = voice->sample->volume;

		if ( !plays || glides )
			player_reset ( player, at, *voice );

	}

	if ( cell.volume != TRACKED_VOLUME_NONE )
		at.volume = cell.volume;

}

void sound::player_note ( tracked_player& player, int32_t channel, int32_t note, bool fresh ) {

	tracked_channel& at = player.channels [ channel ];
	const tracked_song& song = *player.song;
	const tracked_instrument& played = song.instruments [ at.instrument - 1 ];
	int32_t which = played.samples [ note ];
	tracked_voice before;
	tracked_voice* old = player_voice ( player, channel );

	if ( old )
		before = *old;

	player_behind ( player, channel, note );
	at.voice = -1;

	if ( which < 0 || which >= song.samples.count ( ) || song.samples [ which ].data.count ( ) == 0 )
		return;

	const tracked_sample& sample = song.samples [ which ];
	double rate = sample.rate;
	tracked_voice made;

	if ( at.tune >= 0 && song.kind != tracked_kind::XM )
		rate = TRACKED_RATE * stock::exp2 ( ( song.kind == tracked_kind::MOD && at.tune > 7 ? at.tune - 16 : song.kind == tracked_kind::MOD ? at.tune : at.tune - 8 ) / 96.0 );

	at.note = played.notes [ note ];
	at.repeats = 0;
	at.tremor = 0;
	made.sample = &sample;
	made.player = &played;
	made.channel = channel;
	made.note = note;
	made.order = ++player.started;
	made.after = played.after;
	made.turn = player_turn ( player, at.note, rate );
	at.goal = made.turn;

	if ( before.player == &played ) {

		made.volume_ramp = before.volume_ramp;
		made.place_ramp = before.place_ramp;
		made.pitch_ramp = before.pitch_ramp;

	}

	player_reset ( player, at, made );

	if ( fresh && played.beside >= 0 )
		at.place = played.beside;

	if ( fresh && sample.place >= 0 )
		at.place = sample.place;

	if ( played.cutoff >= 0 )
		at.cutoff = played.cutoff;

	if ( played.resonance >= 0 )
		at.resonance = played.resonance;

	made.beside = played.spread != 0 ? ( note - played.spread_from ) * played.spread / 2 : 0;

	for ( int32_t lane = 0; lane < TRACKED_LANES; lane++ ) {

		if ( at.cell.effects [ lane ].act != tracked_act::OFFSET )
			continue;

		int32_t from = player_value ( player, at, lane ) * TRACKED_CYCLE + at.offset_high * TRACKED_CYCLE * TRACKED_CYCLE;

		if ( from < sample.data.count ( ) )
			made.at = from;
		else if ( song.kind == tracked_kind::XM || song.old_effects )
			return;

	}

	at.voice = player_free ( player );
	player.voices [ at.voice ] = made;

}

void sound::player_behind ( tracked_player& player, int32_t channel, int32_t note ) {

	tracked_channel& at = player.channels [ channel ];
	const tracked_instrument& played = player.song->instruments [ at.instrument - 1 ];
	tracked_voice* voice = player_voice ( player, channel );

	for ( tracked_voice& each : player.voices ) {

		if ( !each.sample || each.falls || each.channel != channel || each.player != &played || played.again == 0 )
			continue;

		bool same = played.again == 3 || ( played.again == 1 && each.note == note ) || ( played.again == 2 && each.sample == &player.song->samples [ stock::max ( static_cast < int32_t > ( played.samples [ note ] ), 0 ) ] );

		if ( same )
			player_end ( each, played.again_after );

	}

	if ( voice && !voice->falls ) {

		player_end ( *voice, voice->after );
		voice->behind = true;

	}

}

void sound::player_effect ( tracked_player& player, int32_t channel, int32_t lane, bool first ) {

	tracked_channel& at = player.channels [ channel ];
	tracked_act act = at.cell.effects [ lane ].act;

	if ( act == tracked_act::NONE )
		return;

	int32_t value = player_value ( player, at, lane );
	tracked_voice* voice = player_voice ( player, channel );
	int32_t high = value >> 4;
	int32_t low = value & 15;
	bool letters = player_letters ( player );

	switch ( act ) {

		case tracked_act::ARPEGGIO: {

			int32_t part = player.tick % 3;

			at.wide = part == 1 ? high : part == 2 ? low : 0;

			break;

		}

		case tracked_act::SLIDE_UP:
		case tracked_act::SLIDE_DOWN:

			player_slide ( player, at, value, act == tracked_act::SLIDE_UP, first );

			break;

		case tracked_act::GLIDE:

			if ( !first )
				player_glide ( player, at, value );

			break;

		case tracked_act::GLIDE_FADE:

			if ( !first )
				player_glide ( player, at, at.memory [ 0 ] [ static_cast < int32_t > ( player.song->linked ? tracked_act::SLIDE_DOWN : tracked_act::GLIDE ) ] );

			at.volume = stock::clamp ( at.volume + player_fade ( player, value, first ), 0, 64 );

			break;

		case tracked_act::VIBRATO:
		case tracked_act::FINE_VIBRATO:
		case tracked_act::TREMOLO:
		case tracked_act::PLACE_SHAKE: {

			tracked_wave& wave = act == tracked_act::TREMOLO ? at.tremble : act == tracked_act::PLACE_SHAKE ? at.sway : at.shake;

			wave.speed = high * ( act == tracked_act::PLACE_SHAKE ? 1 : 4 );
			wave.depth = low;
			player_waves ( player, at, act );

			break;

		}

		case tracked_act::VIBRATO_FADE:

			player_waves ( player, at, tracked_act::VIBRATO );
			at.volume = stock::clamp ( at.volume + player_fade ( player, value, first ), 0, 64 );

			break;

		case tracked_act::TREMOR: {

			int32_t more = player.song->kind == tracked_kind::IT && !player.song->old_effects ? 0 : 1;
			int32_t on = stock::max ( high + more, 1 );
			int32_t off = stock::max ( low + more, 1 );

			at.quiet = at.tremor % ( on + off ) >= on;
			at.tremor++;

			break;

		}

		case tracked_act::PLACE:

			if ( first )
				at.place = value >= 255 ? 256 : value;

			break;

		case tracked_act::PLACE_SLIDE: {

			int32_t move = player.song->kind == tracked_kind::XM ? first ? 0 : high != 0 ? high : -low : -player_fade ( player, value, first ) * 4;

			at.place = stock::clamp ( at.place + move, 0, 256 );

			break;

		}

		case tracked_act::OFFSET_HIGH:

			at.offset_high = value;

			break;

		case tracked_act::FADE:

			at.volume = stock::clamp ( at.volume + player_fade ( player, value, first ), 0, 64 );

			break;

		case tracked_act::VOLUME:

			if ( first )
				at.volume = stock::min ( value, 64 );

			break;

		case tracked_act::CHANNEL_VOLUME:

			if ( value <= 64 )
				at.level = value;

			break;

		case tracked_act::CHANNEL_FADE:

			at.level = stock::clamp ( at.level + player_fade ( player, value, first ), 0, 64 );

			break;

		case tracked_act::SONG_VOLUME:

			if ( first && value <= 128 )
				player.volume = value;

			break;

		case tracked_act::SONG_FADE:

			player.volume = stock::clamp ( player.volume + player_fade ( player, value, first ) * ( player.song->kind == tracked_kind::IT ? 1 : 2 ), 0, 128 );

			break;

		case tracked_act::JUMP:

			if ( first && player.again == 0 ) {

				player.next_order = value;
				player.next_row = 0;

			}

			break;

		case tracked_act::BREAK:

			if ( first && player.again == 0 ) {

				player.next_order = player.next_order == player.order ? player.order + 1 : player.next_order;
				player.next_row = value;

			}

			break;

		case tracked_act::TEMPO:

			if ( value >= 32 && first )
				player.tempo = value;
			else if ( value < 32 && !first && letters )
				player.tempo = stock::clamp ( player.tempo + ( high != 0 ? low : -low ), 32, 255 );

			break;

		case tracked_act::LIFT:

			if ( player.tick == value && voice ) {

				player_end ( *voice, tracked_after::LIFT );
				voice->fading = true;
				at.volume = voice->player->volume.on ? at.volume : 0;

			}

			break;

		case tracked_act::ENVELOPE:

			if ( first && voice )
				voice->volume_ramp.tick = value;

			break;

		case tracked_act::REPEAT:
		case tracked_act::REPEAT_PLAIN:

			player_repeat ( player, channel, value, act == tracked_act::REPEAT_PLAIN );

			break;

		case tracked_act::FINE_UP:
		case tracked_act::FINER_UP:
		case tracked_act::FINE_DOWN:
		case tracked_act::FINER_DOWN:

			if ( first && voice )
				voice->turn = player_moved ( player, voice->turn, value * ( act == tracked_act::FINE_UP || act == tracked_act::FINE_DOWN ? 4 : 1 ) * ( act == tracked_act::FINE_UP || act == tracked_act::FINER_UP ? 1 : -1 ) );

			break;

		case tracked_act::FINE_FADE_UP:
		case tracked_act::FINE_FADE_DOWN:

			if ( first )
				at.volume = stock::clamp ( at.volume + ( act == tracked_act::FINE_FADE_UP ? value : -value ), 0, 64 );

			break;

		case tracked_act::STEPPED:

			at.stepped = value != 0;

			break;

		case tracked_act::VIBRATO_SHAPE:
		case tracked_act::TREMOLO_SHAPE:
		case tracked_act::PLACE_SHAPE: {

			tracked_wave& wave = act == tracked_act::VIBRATO_SHAPE ? at.shake : act == tracked_act::TREMOLO_SHAPE ? at.tremble : at.sway;

			wave.shape = value & 3;
			wave.keeps = ( value & 4 ) != 0;

			break;

		}

		case tracked_act::ROUND:

			if ( first && player.again == 0 )
				player_loop ( player, at, value );

			break;

		case tracked_act::CUT:

			if ( player.tick == ( letters ? stock::max ( value, 1 ) : value ) ) {

				at.volume = letters ? at.volume : 0;

				if ( letters && voice )
					player_silence ( *voice );

			}

			break;

		case tracked_act::LATE:

			if ( value > 0 && player.tick == value )
				player_begin ( player, channel );

			break;

		case tracked_act::PAST:

			if ( first )
				player_past ( player, channel, value );

			break;

		case tracked_act::CUTOFF:

			at.cutoff = value;

			break;

		case tracked_act::RESONANCE:

			at.resonance = value;

			break;

		default:

			break;

	}

}

void sound::player_slide ( tracked_player& player, tracked_channel& at, int32_t value, bool up, bool first ) {

	tracked_voice* voice = player_voice ( player, static_cast < int32_t > ( &at - player.channels ) );
	bool letters = player_letters ( player );
	bool fine = letters && value >= 0xe0;
	double units = fine ? ( value & 15 ) * ( value >= 0xf0 ? 4.0 : 1.0 ) : value * 4.0;

	if ( voice && first == fine )
		voice->turn = player_moved ( player, voice->turn, up ? units : -units );

}

void sound::player_glide ( tracked_player& player, tracked_channel& at, int32_t value ) {

	tracked_voice* voice = player_voice ( player, static_cast < int32_t > ( &at - player.channels ) );

	if ( !voice || voice->turn == at.goal )
		return;

	double units = value * 4.0;

	voice->turn = voice->turn < at.goal ? stock::min ( voice->turn + units, at.goal ) : stock::max ( voice->turn - units, at.goal );

}

int32_t sound::player_fade ( const tracked_player& player, int32_t value, bool first ) {

	int32_t high = value >> 4;
	int32_t low = value & 15;

	if ( player_letters ( player ) && low == 15 && high > 0 )
		return first ? high : 0;

	if ( player_letters ( player ) && high == 15 && low > 0 )
		return first ? -low : 0;

	return first ? 0 : high != 0 ? high : -low;

}

void sound::player_waves ( tracked_player& player, tracked_channel& at, tracked_act act ) {

	bool steady = player.tick == 0 && ( player.song->kind != tracked_kind::IT || player.song->old_effects );
	tracked_wave& wave = act == tracked_act::TREMOLO ? at.tremble : act == tracked_act::PLACE_SHAKE ? at.sway : at.shake;
	double value = player_wave ( player, wave ) * wave.depth;

	if ( act == tracked_act::TREMOLO )
		at.trembling = stock::round_to_int32 ( value * 4.0 );
	else if ( act == tracked_act::PLACE_SHAKE )
		at.lean = value * 16.0;
	else
		at.bend = value * ( act == tracked_act::FINE_VIBRATO ? 2.0 : 8.0 ) * ( player.song->kind == tracked_kind::IT && !player.song->old_effects ? 0.5 : 1.0 );

	if ( !steady )
		wave.at += wave.speed;

}

void sound::player_repeat ( tracked_player& player, int32_t channel, int32_t value, bool plain ) {

	const int32_t adds [ 16 ] = { 0, -1, -2, -4, -8, -16, 0, 0, 0, 1, 2, 4, 8, 16, 0, 0 };
	tracked_channel& at = player.channels [ channel ];
	tracked_voice* voice = player_voice ( player, channel );
	int32_t every = value & 15;
	int32_t how = plain ? 0 : value >> 4;

	if ( every == 0 || ( player.tick == 0 && at.cell.note > 0 ) || ( plain && player.tick == 0 ) )
		return;

	at.repeats++;

	if ( at.repeats % every != 0 || !voice )
		return;

	tracked_voice again = *voice;

	player_silence ( *voice );
	again.at = 0.0;
	again.fresh = true;
	at.voice = player_free ( player );
	player.voices [ at.voice ] = again;

	int32_t changed = how == 6 ? at.volume * 2 / 3 : how == 7 ? at.volume / 2 : how == 14 ? at.volume * 3 / 2 : how == 15 ? at.volume * 2 : at.volume + adds [ how ];

	at.volume = stock::clamp ( changed, 0, 64 );

}

void sound::player_past ( tracked_player& player, int32_t channel, int32_t value ) {

	const tracked_after acts [ 3 ] = { tracked_after::CUT, tracked_after::LIFT, tracked_after::FADE };
	const tracked_after next [ 4 ] = { tracked_after::CUT, tracked_after::GO_ON, tracked_after::LIFT, tracked_after::FADE };
	tracked_voice* voice = player_voice ( player, channel );

	if ( value < 3 )
		for ( tracked_voice& each : player.voices )
			if ( each.sample && each.behind && !each.falls && each.channel == channel )
				player_end ( each, acts [ value ] );

	if ( value >= 3 && value < 7 && voice )
		voice->after = next [ value - 3 ];

	if ( ( value == 7 || value == 8 ) && voice )
		voice->shaped = value == 8;

}

void sound::player_loop ( tracked_player& player, tracked_channel& at, int32_t value ) {

	if ( value == 0 ) {

		at.loop_row = player.row;

		return;

	}

	at.loops = at.loops == 0 ? value : at.loops - 1;

	if ( at.loops == 0 ) {

		at.loop_row = player.row + 1;

		return;

	}

	at.loop_row = stock::min ( at.loop_row, player.row );
	player.next_order = player.order;
	player.next_row = at.loop_row;

	for ( int32_t row = at.loop_row; row <= player.row; row++ )
		player.seen [ player.order * TRACKED_ROWS_MOST + row ] = -1;

}

void sound::player_shape ( tracked_player& player, tracked_voice& voice ) {

	const tracked_song& song = *player.song;
	const tracked_instrument& played = *voice.player;
	const tracked_sample& sample = *voice.sample;
	tracked_channel& at = player.channels [ voice.channel ];
	bool early = song.kind == tracked_kind::XM;
	double loud = 1.0;
	double turn = voice.turn;
	double notes = 0.0;
	double open = 1.0;

	if ( voice.falls )
		return;

	if ( !voice.behind ) {

		voice.loud = at.quiet ? 0.0 : stock::clamp ( at.volume + at.trembling, 0, 64 ) / 64.0;
		voice.cutoff = at.cutoff;
		voice.resonance = at.resonance;
		voice.place = at.place + voice.beside + at.lean;
		turn = player_moved ( player, turn, at.bend );
		notes = at.wide;

		if ( at.stepped && at.goal != voice.turn ) {

			double note = 12.0 * stock::log2 ( player_hertz ( player, turn ) / sample.rate );

			notes += stock::round ( note ) - note;

		}

	}

	if ( played.volume.on && voice.shaped ) {

		loud = tracked_envelope_at ( played.volume, voice.volume_ramp.tick );

		if ( voice.volume_ramp.ended && !early && !( played.volume.loop || ( played.volume.held && voice.held ) ) ) {

			voice.fading = true;

			if ( loud == 0.0 ) {

				player_silence ( voice );

				return;

			}

		}

		tracked_envelope_step ( played.volume, voice.volume_ramp, voice.held, early );

	}

	if ( voice.fading ) {

		voice.fade -= played.fade;

		if ( voice.fade <= 0.0 ) {

			player_silence ( voice );

			return;

		}

	}

	double place = stock::clamp ( voice.place, 0.0, 256.0 );

	if ( played.place.on ) {

		place += ( tracked_envelope_at ( played.place, voice.place_ramp.tick ) * 2.0 - 1.0 ) * ( 128.0 - stock::abs ( place - 128.0 ) );
		tracked_envelope_step ( played.place, voice.place_ramp, voice.held, early );

	}

	if ( played.pitch.on ) {

		float value = tracked_envelope_at ( played.pitch, voice.pitch_ramp.tick );

		if ( played.pitch.filter )
			open = value;
		else
			notes += value * 32.0 - 16.0;

		tracked_envelope_step ( played.pitch, voice.pitch_ramp, voice.held, early );

	}

	if ( sample.shake_depth > 0 ) {

		double most = sample.shake_depth;
		double rise = early ? sample.shake_rise > 0 ? most / sample.shake_rise : most : sample.shake_rise / 256.0;
		tracked_wave wave;

		if ( voice.held )
			voice.shake_deep = stock::min ( voice.shake_deep + rise, most );

		wave.at = voice.shake_at;
		wave.shape = sample.shake_shape;
		voice.shake_at += sample.shake_speed;
		notes += player_wave ( player, wave ) * voice.shake_deep / TRACKED_UNITS;

	}

	double level = loud * voice.loud * voice.fade * at.level / 64.0 * played.level / 128.0 * sample.level / 64.0 * player.volume / 128.0 * song.level;

	place = stock::clamp ( place, 0.0, 256.0 ) / 256.0;
	voice.goals [ 0 ] = static_cast < float > ( level * stock::sqrt ( 1.0 - place ) );
	voice.goals [ 1 ] = static_cast < float > ( level * stock::sqrt ( place ) );
	voice.step = stock::min ( player_hertz ( player, turn ) * stock::exp2 ( notes / 12.0 ) / player.rate, TRACKED_STEP_MOST );
	tracked_voice_filter ( voice, voice.cutoff * open, player.rate );

}