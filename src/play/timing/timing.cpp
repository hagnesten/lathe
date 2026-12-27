#include "play/timing/timing.h"
#include "world/cells/cells.h"
#include "os/random/entropy/entropy.h"
#include "os/time/clock/clock.h"
#include "stock/math/scalar/scalar.h"
#include "stock/numbers/parsing/parsing.h"
#include "stock/strings/writer/writer.h"

double play::timing_step ( const timing& with ) {

	return 1.0 / static_cast < double > ( with.rate > 0 ? with.rate : TIMING_RATE );

}

int64_t play::timing_interval ( const timing& with ) {

	double speed = with.speed > 0.0 ? with.speed : 1.0;

	return static_cast < int64_t > ( TIMING_SECOND * timing_step ( with ) / speed + 0.5 );

}

double play::timing_speed_now ( double project, const world::world* in ) {

	lathe::flow told;
	double plain = project > 0.0 ? project : 1.0;

	if ( !in || !world::cells_resource ( *in, in->types.flow, told ) || told.paused != 0 || !( told.speed > 0.0f ) )
		return plain;

	return stock::clamp ( plain * static_cast < double > ( told.speed ), TIMING_SPEED_LEAST, TIMING_SPEED_MOST );

}

int64_t play::timing_interval_now ( const timing& with, const world::world* in ) {

	timing paced = with;

	paced.speed = timing_speed_now ( with.speed, in );

	return timing_interval ( paced );

}

uint64_t play::timing_seed ( const timing& with ) {

	uint64_t made = 0;

	if ( with.seed != TIMING_SEED_NEW )
		return static_cast < uint64_t > ( with.seed );

	if ( !os::entropy_fill ( &made, sizeof ( made ) ) )
		made = static_cast < uint64_t > ( os::clock_now ( ) );

	return made == 0 ? TIMING_SEED : made;

}

bool play::timing_default ( const timing& with ) {

	timing plain;

	return with.rate == plain.rate && with.catch_up == plain.catch_up && with.frames == plain.frames && with.speed == plain.speed && with.smooth == plain.smooth && with.by_sound == plain.by_sound && with.seed == plain.seed && with.posed_joints == plain.posed_joints && with.stencils == plain.stencils && with.picture_pages == plain.picture_pages && with.tight_sprites == plain.tight_sprites && graphics::rules_same ( with.culling, plain.culling ) && with.moments.on == plain.moments.on && with.moments.most == plain.moments.most && with.keep == plain.keep;

}

bool play::timing_check ( const timing& with, stock::text& why ) {

	if ( with.rate < TIMING_RATE_LEAST || with.rate > TIMING_RATE_MOST ) {

		why = stock::text ( stock::writer ( ).add ( "the tick rate is a whole number of ticks a second from " ).number ( TIMING_RATE_LEAST ).add ( " to " ).number ( TIMING_RATE_MOST ).get ( ) );

		return false;

	}

	if ( with.catch_up < 1 || with.catch_up > TIMING_CATCH_UP_MOST ) {

		why = stock::text ( stock::writer ( ).add ( "catching up runs from 1 to " ).number ( TIMING_CATCH_UP_MOST ).add ( " ticks a frame" ).get ( ) );

		return false;

	}

	if ( with.frames < TIMING_FRAMES_SCREEN || with.frames > TIMING_FRAMES_MOST ) {

		why = stock::text ( stock::writer ( ).add ( "the frames a second are screen, unlimited or a whole number up to " ).number ( TIMING_FRAMES_MOST ).get ( ) );

		return false;

	}

	if ( !( with.speed >= TIMING_SPEED_LEAST && with.speed <= TIMING_SPEED_MOST ) ) {

		why = stock::text ( "the speed is from 0.01 to 100 times real time" );

		return false;

	}

	if ( with.moments.most < 1 || with.moments.most > LATHE_INPUT_EVENTS ) {

		why = stock::text ( stock::writer ( ).add ( "a tick keeps from 1 to " ).number ( LATHE_INPUT_EVENTS ).add ( " changes" ).get ( ) );

		return false;

	}

	if ( with.seed < TIMING_SEED_NEW ) {

		why = stock::text ( "the seed is a whole number from 1, or new for another one at every start" );

		return false;

	}

	if ( with.posed_joints < 0 || with.posed_joints > TIMING_POSED_JOINTS_MOST ) {

		why = stock::text ( stock::writer ( ).add ( "a tick poses up to " ).number ( TIMING_POSED_JOINTS_MOST ).add ( " joints, 0 for no limit" ).get ( ) );

		return false;

	}

	if ( with.culling.pictures < 0 || with.culling.pictures > RULES_PICTURES_MOST ) {

		why = stock::text ( stock::writer ( ).add ( "the picture budget goes from 0 to " ).number ( RULES_PICTURES_MOST ).add ( " MB" ).get ( ) );

		return false;

	}

	if ( with.culling.models < 0 || with.culling.models > RULES_MODELS_MOST ) {

		why = stock::text ( stock::writer ( ).add ( "the model budget goes from 0 to " ).number ( RULES_MODELS_MOST ).add ( " MB" ).get ( ) );

		return false;

	}

	if ( with.stencils < 0 || with.stencils > STENCILING_LARGEST ) {

		why = stock::text ( stock::writer ( ).add ( "a view draws from 0 to " ).number ( STENCILING_LARGEST ).add ( " stencils" ).get ( ) );

		return false;

	}

	if ( !( with.keep >= 0.0 && with.keep <= TIMING_KEEP_MOST ) ) {

		why = stock::text ( "assets no longer used are kept from 0 seconds to a day" );

		return false;

	}

	return true;

}

void play::timing_write ( const timing& with, stock::lines_writer& out ) {

	if ( !timing_default ( with ) ) {

		stock::lines_word ( out, "simulation" );
		stock::lines_word ( out, "rate" );
		stock::lines_integer ( out, with.rate );
		stock::lines_word ( out, "catch_up" );
		stock::lines_integer ( out, with.catch_up );
		stock::lines_word ( out, "speed" );
		stock::lines_number ( out, with.speed );
		stock::lines_word ( out, "smooth" );
		stock::lines_integer ( out, with.smooth ? 1 : 0 );
		stock::lines_word ( out, "sub_tick" );
		stock::lines_integer ( out, with.moments.on ? 1 : 0 );
		stock::lines_word ( out, "changes" );
		stock::lines_integer ( out, with.moments.most );

		if ( with.frames != TIMING_FRAMES_SCREEN ) {

			stock::lines_word ( out, "frames" );
			stock::lines_integer ( out, with.frames );

		}

		if ( with.by_sound ) {

			stock::lines_word ( out, "by_sound" );
			stock::lines_integer ( out, 1 );

		}

		stock::lines_word ( out, "seed" );
		stock::lines_integer ( out, with.seed );

		if ( with.posed_joints > 0 ) {

			stock::lines_word ( out, "posed_joints" );
			stock::lines_integer ( out, with.posed_joints );

		}

		if ( with.stencils != STENCILING_MOST ) {

			stock::lines_word ( out, "stencils" );
			stock::lines_integer ( out, with.stencils );

		}

		if ( with.culling.pictures > 0 ) {

			stock::lines_word ( out, "picture_budget" );
			stock::lines_integer ( out, with.culling.pictures );

		}

		if ( with.culling.models > 0 ) {

			stock::lines_word ( out, "model_budget" );
			stock::lines_integer ( out, with.culling.models );

		}

		if ( !with.picture_pages ) {

			stock::lines_word ( out, "picture_pages" );
			stock::lines_integer ( out, 0 );

		}

		if ( !with.tight_sprites ) {

			stock::lines_word ( out, "tight_sprites" );
			stock::lines_integer ( out, 0 );

		}

		graphics::cull_rules plain;

		for ( int32_t i = 0; i < static_cast < int32_t > ( graphics::cull_rule::COUNT ); i++ ) {

			if ( with.culling.off [ i ] == plain.off [ i ] )
				continue;

			stock::lines_word ( out, graphics::cull_rows [ i ].name );
			stock::lines_integer ( out, with.culling.off [ i ] ? 0 : 1 );

		}

		if ( with.keep != TIMING_KEEP ) {

			stock::lines_word ( out, "keep" );
			stock::lines_number ( out, with.keep );

		}

		stock::lines_end ( out );

	}

	for ( const system_rule& one : with.rules ) {

		stock::lines_word ( out, "system" );
		stock::lines_text ( out, one.name.get ( ), one.name.size ( ) );

		if ( one.off )
			stock::lines_word ( out, "off" );

		if ( one.every > 1 ) {

			stock::lines_word ( out, "every" );
			stock::lines_integer ( out, one.every );

		}

		if ( one.offset != 0 ) {

			stock::lines_word ( out, "offset" );
			stock::lines_integer ( out, one.offset );

		}

		stock::lines_end ( out );

	}

}

bool play::timing_rule_read ( const stock::lines_document& document, int32_t line, timing& out, stock::text& why ) {

	const stock::lines_token* named = stock::lines_token_at ( document, line, 1 );
	int32_t count = stock::lines_tokens ( document, line );
	int64_t every = 1;
	int64_t offset = 0;
	bool off = false;

	if ( !named || named->kind != stock::lines_kind::TEXT ) {

		why = stock::text ( "system takes the system's name in quotes" );

		return false;

	}

	for ( int32_t at = 2; at < count; at++ ) {

		const stock::lines_token* value = stock::lines_token_at ( document, line, at + 1 );
		bool number = value && value->kind == stock::lines_kind::NUMBER && value->whole;

		if ( stock::lines_word_is ( document, line, at, "off" ) ) {

			off = true;

		} else if ( stock::lines_word_is ( document, line, at, "every" ) && number ) {

			every = value->integer;
			at++;

		} else if ( stock::lines_word_is ( document, line, at, "offset" ) && number ) {

			offset = value->integer;
			at++;

		} else {

			why = stock::text ( "system takes off, every and a whole number, and offset and a whole number" );

			return false;

		}

	}

	if ( every > TIMING_EVERY_MOST || offset > TIMING_EVERY_MOST ) {

		why = stock::text ( stock::writer ( ).add ( "a system runs every 1 to " ).number ( TIMING_EVERY_MOST ).add ( " ticks" ).get ( ) );

		return false;

	}

	return timing_rule_set ( out, stock::text ( stock::lines_letters ( document, named ), named->text_size ), static_cast < int32_t > ( every ), static_cast < int32_t > ( offset ), off, why );

}

bool play::timing_rule_set ( timing& into, const stock::text& name, int32_t every, int32_t offset, bool off, stock::text& why ) {

	if ( name.empty ( ) ) {

		why = stock::text ( "a system rule names its system" );

		return false;

	}

	if ( every < 1 || every > TIMING_EVERY_MOST ) {

		why = stock::text ( stock::writer ( ).add ( "a system runs every 1 to " ).number ( TIMING_EVERY_MOST ).add ( " ticks" ).get ( ) );

		return false;

	}

	if ( offset < 0 || offset >= every ) {

		why = stock::text ( "the offset is from 0 to one less than every" );

		return false;

	}

	int32_t found = -1;

	for ( int32_t i = 0; i < into.rules.count ( ) && found < 0; i++ )
		if ( into.rules [ i ].name == name )
			found = i;

	bool plain = every == 1 && offset == 0 && !off;

	if ( plain ) {

		if ( found >= 0 )
			into.rules.remove ( found );

		return true;

	}

	if ( found < 0 ) {

		into.rules.push ( system_rule ( ) );
		found = into.rules.count ( ) - 1;

	}

	into.rules [ found ].name = name;
	into.rules [ found ].every = every;
	into.rules [ found ].offset = offset;
	into.rules [ found ].off = off;

	return true;

}

const play::system_rule* play::timing_rule_find ( const timing& with, const stock::text& name ) {

	for ( const system_rule& one : with.rules )
		if ( one.name == name )
			return &one;

	return nullptr;

}

void play::timing_apply ( const timing& with, world::schedule& plan ) {

	for ( world::system_record& one : plan.systems ) {

		const system_rule* rule = timing_rule_find ( with, one.name );

		one.every = rule ? rule->every : 1;
		one.offset = rule ? rule->offset : 0;
		one.off = rule && rule->off;

	}

}

bool play::timing_read ( const stock::lines_document& document, int32_t line, timing& out, stock::text& why ) {

	int32_t count = stock::lines_tokens ( document, line );

	if ( count % 2 != 1 ) {

		why = stock::text ( "simulation takes pairs of a setting and its value" );

		return false;

	}

	for ( int32_t at = 1; at + 1 < count; at += 2 ) {

		const stock::lines_token* key = stock::lines_token_at ( document, line, at );
		const stock::lines_token* value = stock::lines_token_at ( document, line, at + 1 );

		if ( !key || key->kind != stock::lines_kind::WORD || !value || value->kind != stock::lines_kind::NUMBER ) {

			why = stock::text ( "simulation takes a setting's name, then a number" );

			return false;

		}

		bool whole = value->whole;

		if ( stock::lines_word_is ( document, line, at, "rate" ) && whole ) {

			out.rate = static_cast < int32_t > ( value->integer );

		} else if ( stock::lines_word_is ( document, line, at, "catch_up" ) && whole ) {

			out.catch_up = static_cast < int32_t > ( value->integer );

		} else if ( stock::lines_word_is ( document, line, at, "frames" ) && whole ) {

			out.frames = static_cast < int32_t > ( value->integer );

		} else if ( stock::lines_word_is ( document, line, at, "speed" ) ) {

			out.speed = whole ? static_cast < double > ( value->integer ) : value->number;

		} else if ( stock::lines_word_is ( document, line, at, "smooth" ) && whole && ( value->integer == 0 || value->integer == 1 ) ) {

			out.smooth = value->integer == 1;

		} else if ( stock::lines_word_is ( document, line, at, "sub_tick" ) && whole && ( value->integer == 0 || value->integer == 1 ) ) {

			out.moments.on = value->integer == 1;

		} else if ( stock::lines_word_is ( document, line, at, "by_sound" ) && whole && ( value->integer == 0 || value->integer == 1 ) ) {

			out.by_sound = value->integer == 1;

		} else if ( stock::lines_word_is ( document, line, at, "picture_pages" ) && whole && ( value->integer == 0 || value->integer == 1 ) ) {

			out.picture_pages = value->integer == 1;

		} else if ( stock::lines_word_is ( document, line, at, "tight_sprites" ) && whole && ( value->integer == 0 || value->integer == 1 ) ) {

			out.tight_sprites = value->integer == 1;

		} else if ( graphics::rules_find ( document.letters.data ( ) + key->text_from ) >= 0 && whole && ( value->integer == 0 || value->integer == 1 ) ) {

			out.culling.off [ graphics::rules_find ( document.letters.data ( ) + key->text_from ) ] = value->integer == 0;

		} else if ( stock::lines_word_is ( document, line, at, "changes" ) && whole ) {

			out.moments.most = static_cast < int32_t > ( value->integer );

		} else if ( stock::lines_word_is ( document, line, at, "seed" ) && whole ) {

			out.seed = value->integer;

		} else if ( stock::lines_word_is ( document, line, at, "posed_joints" ) && whole ) {

			out.posed_joints = static_cast < int32_t > ( stock::clamp ( value->integer, static_cast < int64_t > ( -1 ), static_cast < int64_t > ( TIMING_POSED_JOINTS_MOST + 1 ) ) );

		} else if ( stock::lines_word_is ( document, line, at, "picture_budget" ) && whole ) {

			out.culling.pictures = static_cast < int32_t > ( stock::clamp ( value->integer, static_cast < int64_t > ( -1 ), static_cast < int64_t > ( RULES_PICTURES_MOST + 1 ) ) );

		} else if ( stock::lines_word_is ( document, line, at, "model_budget" ) && whole ) {

			out.culling.models = static_cast < int32_t > ( stock::clamp ( value->integer, static_cast < int64_t > ( -1 ), static_cast < int64_t > ( RULES_MODELS_MOST + 1 ) ) );

		} else if ( stock::lines_word_is ( document, line, at, "stencils" ) && whole ) {

			out.stencils = static_cast < int32_t > ( stock::clamp ( value->integer, static_cast < int64_t > ( -1 ), static_cast < int64_t > ( STENCILING_LARGEST + 1 ) ) );

		} else if ( stock::lines_word_is ( document, line, at, "keep" ) ) {

			out.keep = whole ? static_cast < double > ( value->integer ) : value->number;

		} else {

			why = stock::text ( "simulation knows rate, catch_up, frames, changes, seed, posed_joints, picture_budget, model_budget and stencils as whole numbers, speed, smooth, sub_tick, by_sound, picture_pages, tight_sprites and the culling settings as 0 or 1, and keep in seconds" );

			return false;

		}

	}

	return timing_check ( out, why );

}

bool play::timing_field ( const stock::text& field ) {

	return field == "tick_rate" || field == "catch_up" || field == "frames" || field == "speed" || field == "smooth" || field == "sub_tick" || field == "by_sound" || field == "changes" || field == "seed" || field == "posed_joints" || field == "picture_budget" || field == "model_budget" || field == "stencils" || field == "picture_pages" || field == "tight_sprites" || field == "keep" || graphics::rules_find ( field.get ( ) ) >= 0;

}

bool play::timing_set ( timing& into, const stock::text& field, const stock::text& value, stock::text& why ) {

	timing changed = into;
	int64_t whole = 0;
	double real = 0.0;
	bool counted = stock::scan_number ( value.get ( ), value.size ( ), whole ).fine;

	int32_t rule = graphics::rules_find ( field.get ( ) );

	if ( field == "smooth" || field == "sub_tick" || field == "by_sound" || field == "picture_pages" || field == "tight_sprites" || rule >= 0 ) {

		if ( !( value == "on" ) && !( value == "off" ) ) {

			why = stock::text ( stock::writer ( ).add ( field ).add ( " is on or off" ).get ( ) );

			return false;

		}

		if ( rule >= 0 ) {

			into.culling.off [ rule ] = value == "off";

			return true;

		}

		( field == "smooth" ? into.smooth : field == "by_sound" ? into.by_sound : field == "picture_pages" ? into.picture_pages : field == "tight_sprites" ? into.tight_sprites : into.moments.on ) = value == "on";

		return true;

	}

	if ( field == "speed" || field == "keep" ) {

		if ( !stock::scan_real ( value.get ( ), value.size ( ), real ).fine ) {

			why = stock::text ( field == "keep" ? "assets are kept for a number of seconds" : "the speed is a number, 1 for real time" );

			return false;

		}

		( field == "keep" ? changed.keep : changed.speed ) = real;

	} else if ( field == "seed" ) {

		if ( !( value == "new" ) && ( !counted || whole < 1 ) ) {

			why = stock::text ( "the seed is a whole number from 1, or new for another one at every start" );

			return false;

		}

		changed.seed = counted ? whole : TIMING_SEED_NEW;

	} else if ( field == "frames" && !counted ) {

		if ( !( value == "screen" ) && !( value == "unlimited" ) ) {

			why = stock::text ( "the frames a second are screen, unlimited or a whole number" );

			return false;

		}

		changed.frames = value == "screen" ? TIMING_FRAMES_SCREEN : 0;

	} else if ( !counted ) {

		why = stock::text ( stock::writer ( ).add ( "the " ).add ( field ).add ( " is a whole number" ).get ( ) );

		return false;

	} else if ( field == "tick_rate" ) {

		changed.rate = static_cast < int32_t > ( whole );

	} else if ( field == "catch_up" ) {

		changed.catch_up = static_cast < int32_t > ( whole );

	} else if ( field == "frames" ) {

		changed.frames = static_cast < int32_t > ( stock::clamp ( whole, static_cast < int64_t > ( 0 ), static_cast < int64_t > ( TIMING_FRAMES_MOST + 1 ) ) );

	} else if ( field == "changes" ) {

		changed.moments.most = static_cast < int32_t > ( stock::clamp ( whole, static_cast < int64_t > ( 0 ), static_cast < int64_t > ( LATHE_INPUT_EVENTS + 1 ) ) );

	} else if ( field == "posed_joints" ) {

		changed.posed_joints = static_cast < int32_t > ( stock::clamp ( whole, static_cast < int64_t > ( -1 ), static_cast < int64_t > ( TIMING_POSED_JOINTS_MOST + 1 ) ) );

	} else if ( field == "picture_budget" ) {

		changed.culling.pictures = static_cast < int32_t > ( stock::clamp ( whole, static_cast < int64_t > ( -1 ), static_cast < int64_t > ( RULES_PICTURES_MOST + 1 ) ) );

	} else if ( field == "model_budget" ) {

		changed.culling.models = static_cast < int32_t > ( stock::clamp ( whole, static_cast < int64_t > ( -1 ), static_cast < int64_t > ( RULES_MODELS_MOST + 1 ) ) );

	} else if ( field == "stencils" ) {

		changed.stencils = static_cast < int32_t > ( stock::clamp ( whole, static_cast < int64_t > ( -1 ), static_cast < int64_t > ( STENCILING_LARGEST + 1 ) ) );

	} else {

		why = stock::text ( "the simulation settings are tick_rate, catch_up, frames, speed, smooth, sub_tick, by_sound, changes, seed, posed_joints, picture_budget, model_budget, stencils, picture_pages, tight_sprites, keep and the culling settings" );

		return false;

	}

	if ( !timing_check ( changed, why ) )
		return false;

	into = changed;

	return true;

}