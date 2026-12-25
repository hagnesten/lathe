#pragma once

#include "basics.h"
#include "input.h"
#include "assets.h"
#include "graphics.h"
#include "sound.h"
#include "physics.h"
#include "network.h"
#include "devices.h"
#include "registry.h"
#include "engine.h"
#include "math.h"

namespace lathe {

	struct sounds {

		context* at = nullptr;

		void play ( asset sound, float volume = 1.0f, float pitch = 1.0f ) const {

			if ( sound.valid ( ) )
				play ( at->calls->asset_path ( at, sound.key ), volume, pitch );

		}

		void play ( const char* name, float volume = 1.0f, float pitch = 1.0f ) const {

			at->calls->sound_play ( at, name, volume, pitch );

		}

		void play_on ( const char* bus, asset sound, float volume = 1.0f, float pitch = 1.0f, float speed = 1.0f ) const {

			if ( sound.valid ( ) )
				play_on ( bus, at->calls->asset_path ( at, sound.key ), volume, pitch, speed );

		}

		void play_on ( const char* bus, const char* name, float volume = 1.0f, float pitch = 1.0f, float speed = 1.0f ) const {

			sound_request made;

			made.name = name;
			made.bus = bus;
			made.value = volume;
			made.pitch = pitch;
			made.speed = speed;
			ask ( made );

		}

		void play_at ( const vector3d& place, const char* name, float volume = 1.0f, float pitch = 1.0f, const char* bus = nullptr, float near = 1.0f, float far = 40.0f, float walls = 0.0f ) const {

			sound_request made;

			made.act = sound_act::PLAY_AT;
			made.place = place;
			made.name = name;
			made.value = volume;
			made.pitch = pitch;
			made.bus = bus;
			made.near = near;
			made.far = far;
			made.walls = walls;
			ask ( made );

		}

		void play_when ( int64_t frame, const char* name, float volume = 1.0f, float pitch = 1.0f, const char* bus = nullptr ) const {

			sound_request made;

			made.name = name;
			made.value = volume;
			made.pitch = pitch;
			made.bus = bus;
			made.when = frame;
			ask ( made );

		}

		void caption ( const char* key, const char* speaker = nullptr, float seconds = 0.0f, bool spoken = true ) const {

			sound_request made;

			made.act = sound_act::CAPTION;
			made.name = key;
			made.setting = speaker;
			made.seconds = seconds;
			made.value = spoken ? 1.0f : 0.0f;
			ask ( made );

		}

		void say ( const char* words, float speed = 1.0f, float pitch = 1.0f, float volume = 1.0f, const char* bus = nullptr ) const {

			sound_request made;

			made.act = sound_act::SAY;
			made.name = words;
			made.speed = speed;
			made.pitch = pitch;
			made.value = volume;
			made.bus = bus;
			ask ( made );

		}

		sound_facts look ( ) const {

			sound_facts facts;

			if ( at->calls->sound_look )
				at->calls->sound_look ( at, &facts );

			return facts;

		}

		bus_facts listen ( const char* bus = nullptr ) const {

			bus_facts facts;

			if ( at->calls->bus_look )
				at->calls->bus_look ( at, bus, &facts );

			return facts;

		}

		void score ( const char* file, const char* part = nullptr ) const {

			sound_request made;

			made.act = sound_act::SCORE;
			made.name = file;
			made.setting = part;
			ask ( made );

		}

		void score_end ( float seconds = 0.0f ) const {

			sound_request made;

			made.act = sound_act::SCORE_END;
			made.seconds = seconds;
			ask ( made );

		}

		void part ( const char* name, const char* start = nullptr ) const {

			sound_request made;

			made.act = sound_act::PART;
			made.name = name;
			made.setting = start;
			ask ( made );

		}

		void layer ( const char* name, float decibels, float seconds = 0.0f, const char* start = nullptr ) const {

			sound_request made;

			made.act = sound_act::LAYER;
			made.name = name;
			made.value = decibels;
			made.seconds = seconds;
			made.setting = start;
			ask ( made );

		}

		void hit ( const char* name ) const {

			sound_request made;

			made.act = sound_act::HIT;
			made.name = name;
			ask ( made );

		}

		void headphones ( bool on ) const {

			sound_request made;

			made.act = sound_act::HEADPHONES;
			made.value = on ? 1.0f : 0.0f;
			ask ( made );

		}

		void latency_test ( bool silent = false, float clicks_a_minute = 90.0f ) const {

			sound_request made;

			made.act = sound_act::LATENCY_TEST;
			made.setting = silent ? "silent" : nullptr;
			made.value = clicks_a_minute;
			ask ( made );

		}

		void latency_tap ( float seconds_ago = 0.0f ) const {

			sound_request made;

			made.act = sound_act::LATENCY_TAP;
			made.seconds = seconds_ago;
			ask ( made );

		}

		void latency_end ( ) const {

			sound_request made;

			made.act = sound_act::LATENCY_END;
			ask ( made );

		}

		void latency_set ( float sound, float input ) const {

			sound_request made;

			made.act = sound_act::LATENCY_SET;
			made.value = sound;
			made.seconds = input;
			ask ( made );

		}

		void value ( const char* name, float value ) const {

			sound_request made;

			made.act = sound_act::VALUE;
			made.name = name;
			made.value = value;
			ask ( made );

		}

		void tune ( const char* block, const char* setting, float value, float seconds = 0.0f ) const {

			sound_request made;

			made.act = sound_act::TUNE;
			made.name = block;
			made.setting = setting;
			made.value = value;
			made.seconds = seconds;
			ask ( made );

		}

		void choose ( const char* name, const char* value ) const {

			sound_request made;

			made.act = sound_act::CHOOSE;
			made.name = name;
			made.setting = value;
			ask ( made );

		}

		void bus_gain ( const char* bus, float decibels, float seconds = 0.0f ) const {

			sound_request made;

			made.act = sound_act::BUS_GAIN;
			made.bus = bus;
			made.value = decibels;
			made.seconds = seconds;
			ask ( made );

		}

		void bus_mute ( const char* bus, bool mute ) const {

			sound_request made;

			made.act = sound_act::BUS_MUTE;
			made.bus = bus;
			made.value = mute ? 1.0f : 0.0f;
			ask ( made );

		}

		void effect ( const char* bus, const char* effect, const char* setting, float value, float seconds = 0.0f ) const {

			sound_request made;

			made.act = sound_act::EFFECT;
			made.bus = bus;
			made.name = effect;
			made.setting = setting;
			made.value = value;
			made.seconds = seconds;
			ask ( made );

		}

		void effect_enable ( const char* bus, const char* effect, bool enabled, float seconds = 0.0f ) const {

			sound_request made;

			made.act = sound_act::EFFECT_ENABLE;
			made.bus = bus;
			made.name = effect;
			made.value = enabled ? 1.0f : 0.0f;
			made.seconds = seconds;
			ask ( made );

		}

		void music ( const char* file, float seconds = 0.0f, const char* bus = nullptr, float volume = 1.0f ) const {

			sound_request made;

			made.act = sound_act::MUSIC;
			made.name = file;
			made.bus = bus;
			made.value = volume;
			made.seconds = seconds;
			ask ( made );

		}

		void mood ( const char* name, float seconds = -1.0f ) const {

			sound_request made;

			made.act = sound_act::MOOD;
			made.name = name;
			made.seconds = seconds;
			ask ( made );

		}

		void music_end ( float seconds = 0.0f ) const {

			music ( nullptr, seconds );

		}

		void ask ( const sound_request& request ) const {

			if ( at->calls->sound_ask )
				at->calls->sound_ask ( at, &request );

		}

		int32_t ask_microphone ( const microphone_request& request, microphone_facts* facts = nullptr ) const {

			return at->calls->microphone_ask ? at->calls->microphone_ask ( at, &request, facts ) : 0;

		}

		bool microphone_open ( const char* device = nullptr, float seconds = 10.0f ) const {

			microphone_request made;

			made.act = microphone_act::OPEN;
			made.name = device;
			made.value = seconds;

			return ask_microphone ( made ) != 0;

		}

		void microphone_close ( ) const {

			microphone_request made;

			made.act = microphone_act::CLOSE;
			ask_microphone ( made );

		}

		microphone_facts microphone_look ( ) const {

			microphone_facts facts;

			ask_microphone ( microphone_request ( ), &facts );

			return facts;

		}

		int32_t microphone_read ( float* samples, int32_t room ) const {

			microphone_request made;

			made.act = microphone_act::READ;
			made.samples = samples;
			made.room = room;

			return ask_microphone ( made );

		}

		bool microphone_hear ( const char* bus = nullptr, float volume = 1.0f ) const {

			microphone_request made;

			made.act = microphone_act::HEAR;
			made.name = bus;
			made.value = volume;

			return ask_microphone ( made ) != 0;

		}

		void microphone_quiet ( ) const {

			microphone_request made;

			made.act = microphone_act::QUIET;
			ask_microphone ( made );

		}

		bool microphone_play ( const char* bus = nullptr, float volume = 1.0f ) const {

			microphone_request made;

			made.act = microphone_act::PLAY;
			made.name = bus;
			made.value = volume;

			return ask_microphone ( made ) != 0;

		}

		bool microphone_save ( const char* file ) const {

			microphone_request made;

			made.act = microphone_act::SAVE;
			made.name = file;

			return ask_microphone ( made ) != 0;

		}

		int32_t microphone_name ( int32_t index, char* text = nullptr, int32_t room = 0 ) const {

			microphone_request made;

			made.act = microphone_act::NAME;
			made.index = index;
			made.text = text;
			made.room = room;

			return ask_microphone ( made );

		}

		bool ask_osc ( const osc_request& request ) const {

			return at->calls->osc_ask && at->calls->osc_ask ( at, &request ) != 0;

		}

		bool osc_listen ( int32_t port, bool network = false ) const {

			osc_request made;

			made.port = port;
			made.network = network;

			return ask_osc ( made );

		}

		bool osc_read ( osc_message& into ) const {

			osc_request made;

			made.act = osc_act::READ;
			made.into = &into;

			return ask_osc ( made );

		}

		bool osc_send ( const char* to, const osc_message& one ) const {

			osc_request made;

			made.act = osc_act::SEND;
			made.to = to;
			made.from = &one;

			return ask_osc ( made );

		}

		void osc_close ( ) const {

			osc_request made;

			made.act = osc_act::CLOSE;
			ask_osc ( made );

		}

	};

}