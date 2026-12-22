#include "code/reflect/model/model.h"
#include "stock/strings/writer/writer.h"
#include "stock/essentials/basics/basics.h"
#include "stock/numbers/parsing/parsing.h"

bool code::model_build ( const char* module_name, const stock::list < model_source >& sources, model& out, problems& report ) {

	int32_t errors = report.errors;
	const char* struct_words [ 5 ] = { "component", "tag", "resource", "event", "value" };
	const char* field_words [ 7 ] = { "range", "unit", "tip", "hidden", "replicated", "saved", "was" };
	const char* function_words [ 1 ] = { "system" };
	const char* system_words [ 9 ] = { "input", "before_tick", "tick", "after_tick", "frame", "draw", "before", "after", "parallel" };
	stock::list < stock::text > enums;
	stock::list < model_kind > enum_kinds;

	out = model ( );
	out.module = stock::text ( module_name ? module_name : "module" );
	model_builtins ( out );

	auto fail = [ & ] ( const stock::text& file, int32_t line, int32_t column, const char* first, const char* second, const char* third ) {

		stock::writer message;

		message.add ( first ).add ( second ? second : "" ).add ( third ? third : "" );
		report.add ( problem_level::ERROR, file.get ( ), line, column, message );

	};

	auto unknown = [ & ] ( const declaration& where, const declared_attribute& attribute, const char* const* known, int32_t count ) {

		stock::writer message;
		stock::text suggestion = model_suggest ( attribute.name.get ( ), known, count );

		message.add ( "lathe::" ).add ( attribute.name ).add ( " is not an attribute here" );

		if ( !suggestion.empty ( ) )
			message.add ( "; did you mean lathe::" ).add ( suggestion ).letter ( '?' );

		report.add ( problem_level::ERROR, where.file.get ( ), attribute.line, attribute.column, message );

	};

	for ( const model_source& source : sources ) {

		if ( source.header )
			out.headers.push ( source.path );

		for ( const declaration& one : source.unit->declarations ) {

			if ( one.kind != declared_kind::ENUM )
				continue;

			stock::writer full;

			if ( !one.space.empty ( ) )
				full.add ( one.space ).add ( "::" );

			full.add ( one.name );

			model_kind kind = model_kind::ENUM;

			if ( !one.underlying.empty ( ) && !model_scalar ( one.underlying, kind ) )
				kind = model_kind::ENUM;

			if ( kind == model_kind::INT32 )
				kind = model_kind::ENUM;

			enums.push ( stock::text ( full.get ( ), full.size ( ) ) );
			enum_kinds.push ( kind );

		}

	}

	stock::list < const declaration* > structs;
	stock::list < const model_source* > struct_sources;

	for ( const model_source& source : sources ) {

		for ( const declaration& one : source.unit->declarations ) {

			if ( one.kind != declared_kind::STRUCT || one.attributes.empty ( ) )
				continue;

			model_type made;
			stock::writer full;
			bool role_given = false;

			if ( !one.space.empty ( ) )
				full.add ( one.space ).add ( "::" );

			full.add ( one.name );
			made.name = stock::text ( full.get ( ), full.size ( ) );
			made.register_name = made.name;

			for ( const declared_attribute& attribute : one.attributes ) {

				bool known_role = true;

				if ( attribute.name == "component" )
					made.role = model_role::COMPONENT;
				else if ( attribute.name == "tag" )
					made.role = model_role::TAG;
				else if ( attribute.name == "resource" )
					made.role = model_role::RESOURCE;
				else if ( attribute.name == "event" )
					made.role = model_role::EVENT;
				else if ( attribute.name == "value" )
					made.role = model_role::VALUE;
				else
					known_role = false;

				if ( !known_role ) {

					unknown ( one, attribute, struct_words, 5 );

					continue;

				}

				role_given = true;

				for ( const declared_argument& argument : attribute.arguments ) {

					bool event = made.role == model_role::EVENT;

					if ( argument.name == "frame" )
						made.frame = true;
					else if ( argument.name == "interpolated" )
						made.interpolated = true;
					else if ( argument.name == "replicated" && made.role == model_role::COMPONENT )
						made.replicated = true;
					else if ( argument.name == "to_server" && event )
						made.flow = 1;
					else if ( argument.name == "to_clients" && event )
						made.flow = 2;
					else if ( argument.name == "unreliable" && event )
						made.unreliable = true;
					else
						fail ( one.file, attribute.line, attribute.column, "lathe::", attribute.name.get ( ), event ? " takes only frame, to_server, to_clients or unreliable" : made.role == model_role::COMPONENT ? " takes only frame or interpolated, or replicated" : " takes only frame or interpolated" );

				}

				if ( made.unreliable && made.flow == 0 )
					fail ( one.file, attribute.line, attribute.column, "lathe::", attribute.name.get ( ), " is unreliable only when it goes to_server or to_clients" );

			}

			if ( !role_given )
				continue;

			if ( !source.header )
				fail ( one.file, one.line, one.column, made.name.get ( ), " is reflected, so it belongs in a header the generated code can include", nullptr );

			if ( one.has_bases || one.has_virtual )
				fail ( one.file, one.line, one.column, made.name.get ( ), " is stored as plain data, so it cannot have base classes or virtual functions", nullptr );

			if ( made.role == model_role::TAG ) {

				for ( const declared_member& member : one.members )
					if ( !member.is_static )
						fail ( one.file, member.line, member.column, made.name.get ( ), " is a tag and holds no data; make it a component to give it ", member.name.get ( ) );

			}

			out.types.push ( stock::move ( made ) );
			structs.push ( &one );
			struct_sources.push ( &source );

		}

	}

	for ( int32_t s = 0; s < structs.count ( ); s++ ) {

		const declaration& one = *structs [ s ];
		const declared_unit& unit = *struct_sources [ s ]->unit;
		stock::writer full;

		if ( !one.space.empty ( ) )
			full.add ( one.space ).add ( "::" );

		full.add ( one.name );

		int32_t index = model_find_type ( out, stock::text ( full.get ( ), full.size ( ) ), stock::text ( ) );

		if ( index == MODEL_NONE || out.types [ index ].role == model_role::TAG )
			continue;

		for ( const declared_member& member : one.members ) {

			if ( member.is_static )
				continue;

			if ( member.is_bit_field ) {

				fail ( one.file, member.line, member.column, member.name.get ( ), " is a bit field, which reflected types cannot hold", nullptr );

				continue;

			}

			model_field field;
			const type_ref& kind = unit.types [ member.type ];

			field.name = member.name;
			field.count = member.count;

			for ( const declared_attribute& attribute : member.attributes ) {

				bool known = false;

				for ( const char* word : field_words )
					known = known || attribute.name == word;

				if ( !known )
					unknown ( one, attribute, field_words, 7 );

				if ( attribute.name == "was" && !attribute.arguments.empty ( ) )
					field.was = attribute.arguments [ 0 ].name;

				if ( attribute.name == "replicated" ) {

					field.replicate = 1;

					for ( const declared_argument& argument : attribute.arguments ) {

						double step = 0.0;

						if ( argument.name == "off" ) {

							field.replicate = 2;

						} else if ( argument.name == "step" && argument.values.count ( ) == 1 && stock::scan_real ( argument.values [ 0 ].get ( ), argument.values [ 0 ].size ( ), step ).fine && step > 0.0 ) {

							field.step = argument.values [ 0 ];

						} else {

							fail ( one.file, attribute.line, attribute.column, "lathe::replicated takes only off or step ( a positive number ), on ", member.name.get ( ), nullptr );

						}

					}

				}

			}

			if ( !field.step.empty ( ) && !kind.is_pointer && kind.name != "float" && kind.name != "double" && model_find_type ( out, kind.name, one.space ) == MODEL_NONE )
				fail ( one.file, member.line, member.column, member.name.get ( ), " has a replication step, which only floating-point fields and records of them take", nullptr );

			if ( kind.is_pointer || kind.is_reference ) {

				fail ( one.file, member.line, member.column, member.name.get ( ), " is a pointer or reference; reflected types hold plain data, use lathe::entity or a handle", nullptr );

				continue;

			}

			if ( model_scalar ( kind.name, field.kind ) ) {

				out.types [ index ].fields.push ( stock::move ( field ) );

				continue;

			}

			if ( kind.name == "lathe::entity" ) {

				field.kind = model_kind::ENTITY;

			} else if ( kind.name == "lathe::text" ) {

				field.kind = model_kind::TEXT;

			} else if ( kind.name == "lathe::buffer" ) {

				field.kind = model_kind::BUFFER;

			} else {

				int32_t found_enum = -1;

				for ( int32_t e = 0; e < enums.count ( ); e++ ) {

					stock::writer qualified;

					qualified.add ( one.space ).add ( "::" ).add ( kind.name );

					if ( enums [ e ] == kind.name || enums [ e ] == qualified.get ( ) )
						found_enum = e;

				}

				if ( found_enum >= 0 ) {

					field.kind = enum_kinds [ found_enum ];

				} else {

					int32_t record = model_find_type ( out, kind.name, one.space );

					if ( record == MODEL_NONE ) {

						fail ( one.file, member.line, member.column, member.name.get ( ), " has a type the generator does not know: ", kind.name.get ( ) );

						continue;

					}

					if ( out.types [ record ].role == model_role::TAG ) {

						fail ( one.file, member.line, member.column, member.name.get ( ), " holds a tag, which has no data", nullptr );

						continue;

					}

					field.kind = model_kind::RECORD;
					field.record = record;

				}

			}

			out.types [ index ].fields.push ( stock::move ( field ) );

		}

	}

	for ( const model_source& source : sources ) {

		for ( const declaration& one : source.unit->declarations ) {

			if ( one.kind != declared_kind::FUNCTION )
				continue;

			const declared_attribute* system = nullptr;

			for ( const declared_attribute& attribute : one.attributes ) {

				if ( attribute.name == "system" )
					system = &attribute;
				else
					unknown ( one, attribute, function_words, 1 );

			}

			if ( !system )
				continue;

			model_system made;
			bool phased = false;

			made.name = one.name;
			made.space = one.space;

			stock::writer function;

			function.add ( "::" );

			if ( !one.space.empty ( ) )
				function.add ( one.space ).add ( "::" );

			function.add ( one.name );
			made.function = stock::text ( function.get ( ), function.size ( ) );

			for ( const declared_argument& argument : system->arguments ) {

				model_phase when = model_phase::TICK;

				if ( model_phase_named ( argument.name, when ) ) {

					if ( phased )
						fail ( one.file, system->line, system->column, made.name.get ( ), " names two phases", nullptr );

					made.when = when;
					phased = true;

				} else if ( argument.name == "before" || argument.name == "after" ) {

					for ( const stock::text& value : argument.values )
						( argument.name == "before" ? made.before : made.after ).push ( value );

				} else if ( argument.name == "parallel" ) {

					made.parallel = true;

				} else {

					stock::writer message;
					stock::text suggestion = model_suggest ( argument.name.get ( ), system_words, 9 );

					message.add ( argument.name ).add ( " is not a system option" );

					if ( !suggestion.empty ( ) )
						message.add ( "; did you mean " ).add ( suggestion ).letter ( '?' );

					report.add ( problem_level::ERROR, one.file.get ( ), system->line, system->column, message );

				}

			}

			if ( !phased )
				fail ( one.file, one.line, one.column, made.name.get ( ), " needs its phase, as in lathe::system ( tick )", nullptr );

			for ( const declared_parameter& parameter : one.parameters ) {

				model_parameter given;
				const type_ref& kind = source.unit->types [ parameter.type ];

				given.name = parameter.name;
				given.type_text = model_type_text ( *source.unit, parameter.type, one.space, out );

				if ( kind.name == "lathe::query" ) {

					given.kind = parameter_kind::QUERY;

					for ( int32_t part : kind.arguments ) {

						const type_ref& term = source.unit->types [ part ];
						int32_t type = model_find_type ( out, term.name, one.space );

						if ( type == MODEL_NONE || ( out.types [ type ].role != model_role::COMPONENT && out.types [ type ].role != model_role::TAG ) ) {

							fail ( one.file, one.line, one.column, made.name.get ( ), " queries a type that is not a component: ", term.name.get ( ) );

							continue;

						}

						if ( model_tick_phase ( made.when ) && out.types [ type ].frame )
							fail ( one.file, one.line, one.column, made.name.get ( ), " runs on the tick and cannot see frame state: ", term.name.get ( ) );

						if ( made.when == model_phase::DRAW && !term.is_const )
							fail ( one.file, one.line, one.column, made.name.get ( ), " draws and cannot write the world: ", term.name.get ( ) );

						given.terms.push ( model_term { type, !term.is_const } );

					}

					made.queries++;

				} else if ( kind.name == "lathe::commands" ) {

					given.kind = parameter_kind::COMMANDS;

					if ( made.when == model_phase::DRAW )
						fail ( one.file, one.line, one.column, made.name.get ( ), " draws and cannot change the world", nullptr );

				} else if ( kind.name == "lathe::draw" ) {

					given.kind = parameter_kind::DRAW;

					if ( made.when != model_phase::DRAW )
						fail ( one.file, one.line, one.column, made.name.get ( ), " paints, so it runs in the draw phase", nullptr );

				} else if ( kind.name == "lathe::ui" ) {

					given.kind = parameter_kind::UI;

					if ( made.when != model_phase::FRAME && made.when != model_phase::DRAW )
						fail ( one.file, one.line, one.column, made.name.get ( ), " builds an interface, so it runs in the frame or draw phase", nullptr );

				} else if ( kind.name == "lathe::sounds" ) {

					given.kind = parameter_kind::SOUNDS;

					if ( made.when == model_phase::DRAW )
						fail ( one.file, one.line, one.column, made.name.get ( ), " draws and cannot play sounds; play them from the frame phase", nullptr );

				} else if ( kind.name == "lathe::rays" ) {

					const char* touched [ 18 ] = { "lathe::position", "lathe::rotation", "lathe::scale", "lathe::position_2d", "lathe::rotation_2d", "lathe::scale_2d", "lathe::rigid_body_3d", "lathe::collider_3d", "lathe::rigid_body_2d", "lathe::collider_2d", "lathe::tile_map_2d", "lathe::parent", "lathe::children", "lathe::physics_settings", "lathe::flatten_3d", "lathe::mesh_3d", "lathe::plane_3d", "lathe::handover_2d" };

					given.kind = parameter_kind::RAYS;

					for ( const char* name : touched ) {

						int32_t type = model_find_type ( out, stock::text ( name ), one.space );

						if ( type != MODEL_NONE )
							given.terms.push ( model_term { type, false } );

					}

				} else if ( ( kind.name == "lathe::events" || kind.name == "lathe::emit" ) && kind.arguments.count ( ) == 1 ) {

					given.kind = kind.name == "lathe::events" ? parameter_kind::EVENTS : parameter_kind::EMIT;
					given.type = model_find_type ( out, source.unit->types [ kind.arguments [ 0 ] ].name, one.space );

					if ( given.type == MODEL_NONE || out.types [ given.type ].role != model_role::EVENT )
						fail ( one.file, one.line, one.column, made.name.get ( ), " reads or sends something that is not an event: ", source.unit->types [ kind.arguments [ 0 ] ].name.get ( ) );

				} else {

					int32_t type = model_find_type ( out, kind.name, one.space );

					if ( type == MODEL_NONE || out.types [ type ].role != model_role::RESOURCE || !kind.is_reference ) {

						fail ( one.file, one.line, one.column, made.name.get ( ), " takes a parameter the generator does not know: ", kind.name.get ( ) );

						continue;

					}

					if ( model_tick_phase ( made.when ) && out.types [ type ].frame )
						fail ( one.file, one.line, one.column, made.name.get ( ), " runs on the tick and cannot see frame state: ", kind.name.get ( ) );

					given.kind = kind.is_const ? parameter_kind::RESOURCE_READ : parameter_kind::RESOURCE_WRITE;
					given.type = type;

				}

				made.parameters.push ( stock::move ( given ) );

			}

			out.systems.push ( stock::move ( made ) );

		}

	}

	for ( int32_t i = 0; i < out.types.count ( ); i++ )
		for ( int32_t j = 0; j < i; j++ )
			if ( out.types [ i ].register_name == out.types [ j ].register_name )
				report.add ( problem_level::ERROR, out.module.get ( ), 0, 0, stock::writer ( ).add ( "two types are named " ).add ( out.types [ i ].register_name ) );

	for ( int32_t i = 0; i < out.systems.count ( ); i++ ) {

		for ( int32_t j = 0; j < i; j++ )
			if ( out.systems [ i ].name == out.systems [ j ].name )
				report.add ( problem_level::ERROR, out.module.get ( ), 0, 0, stock::writer ( ).add ( "two systems are named " ).add ( out.systems [ i ].name ) );

		for ( int32_t side = 0; side < 2; side++ ) {

			const stock::list < stock::text >& names = side == 0 ? out.systems [ i ].before : out.systems [ i ].after;

			for ( const stock::text& name : names ) {

				bool found = false;

				for ( const model_system& other : out.systems )
					found = found || other.name == name;

				if ( !found )
					report.add ( problem_level::ERROR, out.module.get ( ), 0, 0, stock::writer ( ).add ( out.systems [ i ].name ).add ( " is ordered against " ).add ( name ).add ( ", which is not a system" ) );

			}

		}

	}

	return report.errors == errors;

}

void code::model_builtins ( model& into ) {

	const char* values [ 6 ] = { "vector2", "vector3", "vector4", "quaternion", "vector2d", "vector3d" };
	const int32_t counts [ 6 ] = { 2, 3, 4, 4, 2, 3 };
	const char* parts [ 4 ] = { "x", "y", "z", "w" };

	for ( int32_t v = 0; v < 6; v++ ) {

		model_type made;

		made.name = stock::text ( stock::writer ( ).add ( "lathe::" ).add ( values [ v ] ).get ( ) );
		made.register_name = stock::text ( values [ v ] );
		made.role = model_role::VALUE;
		made.builtin = true;

		for ( int32_t i = 0; i < counts [ v ]; i++ ) {

			model_field field;

			field.name = stock::text ( parts [ i ] );
			field.kind = v >= 4 ? model_kind::FLOAT64 : model_kind::FLOAT32;
			made.fields.push ( stock::move ( field ) );

		}

		into.types.push ( stock::move ( made ) );

	}

	model_type gradient;
	const char* gradient_fields [ 3 ] = { "keys", "at", "colors" };
	const model_kind gradient_kinds [ 3 ] = { model_kind::UINT32, model_kind::FLOAT32, model_kind::RECORD };

	gradient.name = stock::text ( "lathe::gradient" );
	gradient.register_name = stock::text ( "gradient" );
	gradient.role = model_role::VALUE;
	gradient.builtin = true;

	for ( int32_t f = 0; f < 3; f++ ) {

		model_field field;

		field.name = stock::text ( gradient_fields [ f ] );
		field.kind = gradient_kinds [ f ];
		field.count = f == 0 ? 1 : MODEL_GRADIENT_KEYS;
		field.record = f == 2 ? 2 : MODEL_NONE;
		gradient.fields.push ( stock::move ( field ) );

	}

	into.types.push ( stock::move ( gradient ) );

	const char* components [ 6 ] = { "position", "rotation", "scale", "position_2d", "rotation_2d", "scale_2d" };
	const int32_t records [ 6 ] = { 5, 3, 1, 4, -1, 0 };

	for ( int32_t c = 0; c < 6; c++ ) {

		model_type made;
		model_field field;

		made.name = stock::text ( stock::writer ( ).add ( "lathe::" ).add ( components [ c ] ).get ( ) );
		made.register_name = stock::text ( components [ c ] );
		made.builtin = true;
		field.name = stock::text ( records [ c ] < 0 ? "angle" : "value" );
		field.kind = records [ c ] < 0 ? model_kind::FLOAT32 : model_kind::RECORD;
		field.record = records [ c ];
		made.fields.push ( stock::move ( field ) );
		into.types.push ( stock::move ( made ) );

	}

	model_type shape;
	model_field kind;
	model_field color;

	shape.name = stock::text ( "lathe::shape_2d" );
	shape.register_name = stock::text ( "shape_2d" );
	shape.builtin = true;
	kind.name = stock::text ( "kind" );
	kind.kind = model_kind::UINT32;
	color.name = stock::text ( "color" );
	color.kind = model_kind::RECORD;
	color.record = 2;
	shape.fields.push ( stock::move ( kind ) );
	shape.fields.push ( stock::move ( color ) );
	into.types.push ( stock::move ( shape ) );

	model_type camera;
	model_field height;
	model_field background;

	camera.name = stock::text ( "lathe::camera_2d" );
	camera.register_name = stock::text ( "camera_2d" );
	camera.builtin = true;
	height.name = stock::text ( "height" );
	height.kind = model_kind::FLOAT32;
	camera.fields.push ( stock::move ( height ) );
	background.name = stock::text ( "background" );
	background.kind = model_kind::RECORD;
	background.record = 2;
	camera.fields.push ( stock::move ( background ) );

	model_field pixels;

	pixels.name = stock::text ( "pixels" );
	pixels.kind = model_kind::FLOAT32;
	camera.fields.push ( stock::move ( pixels ) );
	into.types.push ( stock::move ( camera ) );

	const char* solids [ 8 ] = { "mesh_3d", "camera_3d", "light_3d", "model_3d", "animation_3d", "post_3d", "sky_3d", "sound_3d" };
	const char* members [ 8 ] [ 8 ] = { { "shape", "color", "metal", "rough", "", "", "", "" }, { "field_y", "near", "far", "background", "", "", "", "" }, { "kind", "color", "intensity", "range", "cone", "inner", "shadows", "" }, { "path", "", "", "", "", "", "", "" }, { "clip", "time", "speed", "start", "loop", "playing", "", "" }, { "exposure", "tone", "bloom", "bloom_threshold", "vignette", "saturation", "contrast", "smoothing" }, { "top", "horizon", "ground", "intensity", "sun_size", "light", "turn", "picture" }, { "clip", "volume", "pitch", "near", "far", "loop", "playing", "" } };
	const model_kind kinds [ 8 ] [ 8 ] = {
		{ model_kind::UINT32, model_kind::RECORD, model_kind::FLOAT32, model_kind::FLOAT32, model_kind::FLOAT32, model_kind::FLOAT32, model_kind::FLOAT32, model_kind::FLOAT32 },
		{ model_kind::FLOAT32, model_kind::FLOAT32, model_kind::FLOAT32, model_kind::RECORD, model_kind::FLOAT32, model_kind::FLOAT32, model_kind::FLOAT32, model_kind::FLOAT32 },
		{ model_kind::UINT32, model_kind::RECORD, model_kind::FLOAT32, model_kind::FLOAT32, model_kind::FLOAT32, model_kind::FLOAT32, model_kind::BOOLEAN, model_kind::FLOAT32 },
		{ model_kind::TEXT, model_kind::FLOAT32, model_kind::FLOAT32, model_kind::FLOAT32, model_kind::FLOAT32, model_kind::FLOAT32, model_kind::FLOAT32, model_kind::FLOAT32 },
		{ model_kind::TEXT, model_kind::FLOAT32, model_kind::FLOAT32, model_kind::FLOAT32, model_kind::BOOLEAN, model_kind::BOOLEAN, model_kind::FLOAT32, model_kind::FLOAT32 },
		{ model_kind::FLOAT32, model_kind::UINT32, model_kind::FLOAT32, model_kind::FLOAT32, model_kind::FLOAT32, model_kind::FLOAT32, model_kind::FLOAT32, model_kind::FLOAT32 },
		{ model_kind::RECORD, model_kind::RECORD, model_kind::RECORD, model_kind::FLOAT32, model_kind::FLOAT32, model_kind::FLOAT32, model_kind::FLOAT32, model_kind::TEXT },
		{ model_kind::TEXT, model_kind::FLOAT32, model_kind::FLOAT32, model_kind::FLOAT32, model_kind::FLOAT32, model_kind::BOOLEAN, model_kind::BOOLEAN, model_kind::FLOAT32 }
	};

	for ( int32_t s = 0; s < 8; s++ ) {

		model_type made;

		made.name = stock::text ( stock::writer ( ).add ( "lathe::" ).add ( solids [ s ] ).get ( ) );
		made.register_name = stock::text ( solids [ s ] );
		made.builtin = true;

		for ( int32_t f = 0; f < 8 && members [ s ] [ f ] [ 0 ]; f++ ) {

			model_field field;

			field.name = stock::text ( members [ s ] [ f ] );
			field.kind = kinds [ s ] [ f ];
			field.record = kinds [ s ] [ f ] == model_kind::RECORD ? 2 : -1;
			made.fields.push ( stock::move ( field ) );

		}

		into.types.push ( stock::move ( made ) );

	}

	model_type sprite;
	const char* sprite_fields [ 8 ] = { "picture", "color", "size", "pivot", "facing", "cutout", "shadows", "smooth" };
	const model_kind sprite_kinds [ 8 ] = { model_kind::TEXT, model_kind::RECORD, model_kind::RECORD, model_kind::RECORD, model_kind::UINT32, model_kind::FLOAT32, model_kind::BOOLEAN, model_kind::BOOLEAN };
	const int32_t sprite_records [ 8 ] = { -1, 2, 0, 0, -1, -1, -1, -1 };

	sprite.name = stock::text ( "lathe::sprite_3d" );
	sprite.register_name = stock::text ( "sprite_3d" );
	sprite.builtin = true;

	for ( int32_t f = 0; f < 8; f++ ) {

		model_field field;

		field.name = stock::text ( sprite_fields [ f ] );
		field.kind = sprite_kinds [ f ];
		field.record = sprite_records [ f ];
		sprite.fields.push ( stock::move ( field ) );

	}

	into.types.push ( stock::move ( sprite ) );

	model_type sparks;
	const char* spark_fields [ 14 ] = { "picture", "start", "end", "size_start", "size_end", "rate", "life", "speed", "spread", "gravity", "blend", "most", "playing", "color_over_life" };

	sparks.name = stock::text ( "lathe::particles_3d" );
	sparks.register_name = stock::text ( "particles_3d" );
	sparks.builtin = true;

	for ( int32_t f = 0; f < 14; f++ ) {

		model_field field;

		field.name = stock::text ( spark_fields [ f ] );
		field.kind = f == 0 ? model_kind::TEXT : f < 3 || f == 13 ? model_kind::RECORD : f == 10 || f == 11 ? model_kind::UINT32 : f == 12 ? model_kind::BOOLEAN : model_kind::FLOAT32;
		field.record = f == 1 || f == 2 ? 2 : f == 13 ? MODEL_GRADIENT : -1;
		sparks.fields.push ( stock::move ( field ) );

	}

	into.types.push ( stock::move ( sparks ) );

	model_type flat;
	const char* flat_fields [ 11 ] = { "picture", "color", "size", "pivot", "frame", "columns", "rows", "flip_x", "flip_y", "smooth", "normals" };
	const model_kind flat_kinds [ 11 ] = { model_kind::TEXT, model_kind::RECORD, model_kind::RECORD, model_kind::RECORD, model_kind::UINT32, model_kind::UINT32, model_kind::UINT32, model_kind::BOOLEAN, model_kind::BOOLEAN, model_kind::BOOLEAN, model_kind::TEXT };
	const int32_t flat_records [ 11 ] = { -1, 2, 0, 0, -1, -1, -1, -1, -1, -1, -1 };

	flat.name = stock::text ( "lathe::sprite_2d" );
	flat.register_name = stock::text ( "sprite_2d" );
	flat.builtin = true;

	for ( int32_t f = 0; f < 11; f++ ) {

		model_field field;

		field.name = stock::text ( flat_fields [ f ] );
		field.kind = flat_kinds [ f ];
		field.record = flat_records [ f ];
		flat.fields.push ( stock::move ( field ) );

	}

	into.types.push ( stock::move ( flat ) );

	model_type pages;
	const char* page_fields [ 6 ] = { "first", "count", "rate", "time", "loop", "playing" };
	const model_kind page_kinds [ 6 ] = { model_kind::UINT32, model_kind::UINT32, model_kind::FLOAT32, model_kind::FLOAT32, model_kind::BOOLEAN, model_kind::BOOLEAN };

	pages.name = stock::text ( "lathe::flipbook" );
	pages.register_name = stock::text ( "flipbook" );
	pages.builtin = true;

	for ( int32_t f = 0; f < 6; f++ ) {

		model_field field;

		field.name = stock::text ( page_fields [ f ] );
		field.kind = page_kinds [ f ];
		pages.fields.push ( stock::move ( field ) );

	}

	into.types.push ( stock::move ( pages ) );

	model_type tiles;
	const char* tile_fields [ 11 ] = { "picture", "cells", "color", "cell", "columns", "rows", "width", "height", "smooth", "solid", "layer" };
	const model_kind tile_kinds [ 11 ] = { model_kind::TEXT, model_kind::BUFFER, model_kind::RECORD, model_kind::RECORD, model_kind::UINT32, model_kind::UINT32, model_kind::UINT32, model_kind::UINT32, model_kind::BOOLEAN, model_kind::BOOLEAN, model_kind::UINT32 };
	const int32_t tile_records [ 11 ] = { -1, -1, 2, 0, -1, -1, -1, -1, -1, -1, -1 };

	tiles.name = stock::text ( "lathe::tile_map_2d" );
	tiles.register_name = stock::text ( "tile_map_2d" );
	tiles.builtin = true;

	for ( int32_t f = 0; f < 11; f++ ) {

		model_field field;

		field.name = stock::text ( tile_fields [ f ] );
		field.kind = tile_kinds [ f ];
		field.record = tile_records [ f ];
		tiles.fields.push ( stock::move ( field ) );

	}

	into.types.push ( stock::move ( tiles ) );

	model_type glows;
	const char* glow_fields [ 6 ] = { "kind", "color", "intensity", "radius", "shadows", "height" };
	const model_kind glow_kinds [ 6 ] = { model_kind::UINT32, model_kind::RECORD, model_kind::FLOAT32, model_kind::FLOAT32, model_kind::BOOLEAN, model_kind::FLOAT32 };

	glows.name = stock::text ( "lathe::light_2d" );
	glows.register_name = stock::text ( "light_2d" );
	glows.builtin = true;

	for ( int32_t f = 0; f < 6; f++ ) {

		model_field field;

		field.name = stock::text ( glow_fields [ f ] );
		field.kind = glow_kinds [ f ];
		field.record = f == 1 ? 2 : -1;
		glows.fields.push ( stock::move ( field ) );

	}

	into.types.push ( stock::move ( glows ) );

	const char* resources [ 3 ] = { "tick", "input", "view" };

	for ( const char* name : resources ) {

		model_type made;

		made.name = stock::text ( stock::writer ( ).add ( "lathe::" ).add ( name ).get ( ) );
		made.register_name = stock::text ( name );
		made.role = model_role::RESOURCE;
		made.frame = made.register_name == "view";
		made.builtin = true;
		into.types.push ( stock::move ( made ) );

	}

	model_builtins_physics ( into );
	model_builtins_navigation ( into );
	model_builtins_animation ( into );
	model_builtins_network ( into );
	model_builtins_skeletal ( into );
	model_builtins_mixing ( into );

}

void code::model_builtins_skeletal ( model& into ) {

	const char* names [ 7 ] = { "skeleton_3d", "animator_3d", "animation_event_3d", "ik_3d", "feet_3d", "ragdoll_3d", "hit_3d" };
	const char* members [ 7 ] [ 14 ] = {
		{ "pose", "before", "joints", "weights", "moved", "", "", "", "", "", "", "", "", "" },
		{ "machine", "clip", "next", "time", "speed", "next_time", "fade", "faded", "loop", "playing", "root_motion", "keys", "values", "state" },
		{ "who", "clip", "key", "time", "", "", "", "", "", "", "", "", "", "" },
		{ "kind", "joint", "target", "offset", "pole", "axis", "weight", "chain", "weights", "limit", "order", "", "", "" },
		{ "left", "right", "height", "above", "reach", "layers", "weight", "pole", "hips", "", "", "", "", "" },
		{ "active", "ragdolled", "recover", "faded", "mass", "layer", "react", "stiffness", "damping", "description", "state", "back", "reaction", "" },
		{ "who", "point", "impulse", "", "", "", "", "", "", "", "", "", "", "" }
	};
	const char* shapes [ 7 ] = { "xxuuv", "tttfffffbbbKFx", "euuf", "utevvvfuWfi", "ttffffufvb", "bbfffuffftxxx", "evv" };

	for ( int32_t t = 0; t < 7; t++ ) {

		model_type made;

		made.name = stock::text ( stock::writer ( ).add ( "lathe::" ).add ( names [ t ] ).get ( ) );
		made.register_name = stock::text ( names [ t ] );
		made.role = t == 2 || t == 6 ? model_role::EVENT : model_role::COMPONENT;
		made.builtin = true;

		for ( int32_t f = 0; f < 14 && members [ t ] [ f ] [ 0 ]; f++ ) {

			model_field field;
			char kind = shapes [ t ] [ f ];

			field.name = stock::text ( members [ t ] [ f ] );
			field.kind = kind == 'f' || kind == 'F' || kind == 'W' ? model_kind::FLOAT32 : kind == 'u' || kind == 'K' ? model_kind::UINT32 : kind == 'i' ? model_kind::INT32 : kind == 'b' ? model_kind::BOOLEAN : kind == 't' ? model_kind::TEXT : kind == 'x' ? model_kind::BUFFER : kind == 'e' ? model_kind::ENTITY : model_kind::RECORD;
			field.count = kind == 'K' || kind == 'F' ? MODEL_ANIMATOR_KEYS : kind == 'W' ? MODEL_IK_LINKS : 1;
			field.record = kind == 'v' ? 1 : MODEL_NONE;
			made.fields.push ( stock::move ( field ) );

		}

		into.types.push ( stock::move ( made ) );

	}

}

void code::model_builtins_mixing ( model& into ) {

	const char* names [ 5 ] = { "flatten_3d", "plane_3d", "handover_2d", "flat_3d", "depth_3d" };
	const char* members [ 5 ] [ 14 ] = {
		{ "turn", "step", "layers", "meshes", "height", "ease", "follow", "distance", "request", "turning", "from", "right", "toward", "contacts" },
		{ "across", "up", "spin", "", "", "", "", "", "", "", "", "", "", "" },
		{ "leave", "reach", "back", "free", "away", "flattened", "side", "normal", "depth", "", "", "", "", "" },
		{ "thickness", "layers", "relief", "cutout", "shadows", "", "", "", "", "", "", "", "", "" },
		{ "picture", "near", "far", "thickness", "", "", "", "", "", "", "", "", "", "" }
	};
	const char* shapes [ 5 ] = { "ffubffefiffvvx", "vvb", "ffbbbbfvd", "futfb", "tfff" };

	for ( int32_t t = 0; t < 5; t++ ) {

		model_type made;

		made.name = stock::text ( stock::writer ( ).add ( "lathe::" ).add ( names [ t ] ).get ( ) );
		made.register_name = stock::text ( names [ t ] );
		made.builtin = true;

		for ( int32_t f = 0; f < 14 && members [ t ] [ f ] [ 0 ]; f++ ) {

			model_field field;
			char letter = shapes [ t ] [ f ];

			field.name = stock::text ( members [ t ] [ f ] );
			field.kind = letter == 'f' ? model_kind::FLOAT32 : letter == 'd' ? model_kind::FLOAT64 : letter == 'u' ? model_kind::UINT32 : letter == 'i' ? model_kind::INT32 : letter == 'b' ? model_kind::BOOLEAN : letter == 'e' ? model_kind::ENTITY : letter == 'x' ? model_kind::BUFFER : letter == 't' ? model_kind::TEXT : model_kind::RECORD;
			field.record = letter == 'v' ? 1 : MODEL_NONE;
			made.fields.push ( stock::move ( field ) );

		}

		into.types.push ( stock::move ( made ) );

	}

}

void code::model_builtins_animation ( model& into ) {

	const char* names [ 7 ] = { "object_2d", "bone_2d", "skin_2d", "ik_2d", "clip_2d", "animator_2d", "animation_event_2d" };
	const char* members [ 7 ] [ 8 ] = {
		{ "kind", "properties", "points", "size", "shape", "", "", "" },
		{ "length", "rest_position", "rest_angle", "rest_scale", "", "", "", "" },
		{ "bones", "weights", "binds", "columns", "rows", "", "", "" },
		{ "target", "kind", "chain", "iterations", "weight", "order", "flip", "" },
		{ "tracks", "names", "length", "rate", "loop", "", "", "" },
		{ "clip", "next", "time", "speed", "next_time", "fade", "faded", "playing" },
		{ "who", "clip", "key", "time", "", "", "", "" }
	};
	const char* shapes [ 7 ] = { "ttxvu", "fvfv", "Exxuu", "euuufib", "xtffb", "eefffffb", "eeuf" };

	for ( int32_t t = 0; t < 7; t++ ) {

		model_type made;

		made.name = stock::text ( stock::writer ( ).add ( "lathe::" ).add ( names [ t ] ).get ( ) );
		made.register_name = stock::text ( names [ t ] );
		made.role = t == 6 ? model_role::EVENT : model_role::COMPONENT;
		made.builtin = true;

		for ( int32_t f = 0; f < 8 && members [ t ] [ f ] [ 0 ]; f++ ) {

			model_field field;
			char kind = shapes [ t ] [ f ];

			field.name = stock::text ( members [ t ] [ f ] );
			field.kind = kind == 'f' ? model_kind::FLOAT32 : kind == 'i' ? model_kind::INT32 : kind == 'u' ? model_kind::UINT32 : kind == 'b' ? model_kind::BOOLEAN : kind == 't' ? model_kind::TEXT : kind == 'x' ? model_kind::BUFFER : kind == 'e' || kind == 'E' ? model_kind::ENTITY : model_kind::RECORD;
			field.count = kind == 'E' ? MODEL_SKIN_BONES : 1;
			field.record = kind == 'v' ? 0 : MODEL_NONE;
			made.fields.push ( stock::move ( field ) );

		}

		into.types.push ( stock::move ( made ) );

	}

}

void code::model_builtins_network ( model& into ) {

	const char* names [ 5 ] = { "net_entity", "net_input", "network", "net_peer", "input_event" };
	const char* members [ 5 ] [ 7 ] = {
		{ "id", "owner", "priority", "distance", "", "", "" },
		{ "move", "look", "buttons", "pressed", "", "", "" },
		{ "slot", "role", "server_tick", "rtt", "delay", "clients", "corrections" },
		{ "slot", "joined", "", "", "", "", "" },
		{ "action", "down", "fraction", "look", "", "", "" }
	};
	const char* shapes [ 5 ] = { "uiff", "wwuu", "iulffiu", "ib", "uufw" };

	for ( int32_t t = 0; t < 5; t++ ) {

		model_type made;

		made.name = stock::text ( stock::writer ( ).add ( "lathe::" ).add ( names [ t ] ).get ( ) );
		made.register_name = stock::text ( names [ t ] );
		made.role = t == 2 ? model_role::RESOURCE : t == 3 ? model_role::EVENT : t == 4 ? model_role::VALUE : model_role::COMPONENT;
		made.replicated = t == 0;
		made.builtin = true;

		for ( int32_t f = 0; f < 7 && members [ t ] [ f ] [ 0 ]; f++ ) {

			model_field field;
			char letter = shapes [ t ] [ f ];

			field.name = stock::text ( members [ t ] [ f ] );
			field.kind = letter == 'u' ? model_kind::UINT32 : letter == 'i' ? model_kind::INT32 : letter == 'f' ? model_kind::FLOAT32 : letter == 'l' ? model_kind::INT64 : letter == 'b' ? model_kind::BOOLEAN : model_kind::RECORD;
			field.record = letter == 'w' ? 0 : MODEL_NONE;
			made.fields.push ( stock::move ( field ) );

		}

		into.types.push ( stock::move ( made ) );

	}

}

void code::model_builtins_navigation ( model& into ) {

	const char* names [ 4 ] = { "nav_mesh_3d", "nav_agent_3d", "nav_area_3d", "nav_link_3d" };
	const char* members [ 4 ] [ 15 ] = {
		{ "agent_radius", "agent_height", "climb", "slope", "cell_size", "tile_cells", "from", "layers", "built", "baked", "", "", "", "", "" },
		{ "target", "going", "face", "speed", "acceleration", "radius", "height", "stopping", "lift", "state", "corner", "velocity", "planned", "mesh", "path" },
		{ "size", "cost", "blocked", "", "", "", "", "", "", "", "", "", "", "", "" },
		{ "end", "cost", "both_ways", "", "", "", "", "", "", "", "", "", "", "", "" }
	};
	const char* shapes [ 4 ] = { "fffffiuuwx", "vbbffffffuivvea", "vfb", "vfb" };

	for ( int32_t t = 0; t < 4; t++ ) {

		model_type made;

		made.name = stock::text ( stock::writer ( ).add ( "lathe::" ).add ( names [ t ] ).get ( ) );
		made.register_name = stock::text ( names [ t ] );
		made.builtin = true;

		for ( int32_t f = 0; f < 15 && members [ t ] [ f ] [ 0 ]; f++ ) {

			model_field field;
			char letter = shapes [ t ] [ f ];

			field.name = stock::text ( members [ t ] [ f ] );
			field.kind = letter == 'f' ? model_kind::FLOAT32 : letter == 'i' ? model_kind::INT32 : letter == 'u' ? model_kind::UINT32 : letter == 'w' ? model_kind::UINT64 : letter == 'x' || letter == 'a' ? model_kind::BUFFER : letter == 'b' ? model_kind::BOOLEAN : letter == 'e' ? model_kind::ENTITY : model_kind::RECORD;
			field.record = letter == 'v' ? 1 : MODEL_NONE;
			made.fields.push ( stock::move ( field ) );

		}

		into.types.push ( stock::move ( made ) );

	}

}

void code::model_builtins_physics ( model& into ) {

	const char* names [ 7 ] = { "rigid_body_3d", "collider_3d", "rigid_body_2d", "collider_2d", "collision_3d", "collision_2d", "physics_settings" };
	const model_role roles [ 7 ] = { model_role::COMPONENT, model_role::COMPONENT, model_role::COMPONENT, model_role::COMPONENT, model_role::EVENT, model_role::EVENT, model_role::RESOURCE };
	const char* members [ 7 ] [ 11 ] = {
		{ "kind", "mass", "linear_damping", "angular_damping", "gravity_scale", "velocity", "angular_velocity", "sleep_time", "can_sleep", "asleep", "lock_rotation" },
		{ "shape", "size", "radius", "height", "center", "friction", "bounce", "layer", "sensor", "", "" },
		{ "kind", "mass", "linear_damping", "angular_damping", "gravity_scale", "velocity", "angular_velocity", "sleep_time", "can_sleep", "asleep", "lock_rotation" },
		{ "shape", "size", "radius", "height", "center", "friction", "bounce", "layer", "sensor", "", "" },
		{ "a", "b", "point", "normal", "speed", "sliding", "kind", "sensor", "", "", "" },
		{ "a", "b", "point", "normal", "speed", "sliding", "kind", "sensor", "", "", "" },
		{ "gravity", "gravity_2d", "substeps", "layers", "", "", "", "", "", "", "" }
	};
	const char* shapes [ 7 ] = { "uffffvvfbbb", "uvffvffub", "uffffwffbbb", "uwffwffub", "eevvffub", "eewwffub", "vwiu" };

	for ( int32_t t = 0; t < 7; t++ ) {

		model_type made;

		made.name = stock::text ( stock::writer ( ).add ( "lathe::" ).add ( names [ t ] ).get ( ) );
		made.register_name = stock::text ( names [ t ] );
		made.role = roles [ t ];
		made.builtin = true;

		for ( int32_t f = 0; f < 11 && members [ t ] [ f ] [ 0 ]; f++ ) {

			model_field field;
			char letter = shapes [ t ] [ f ];

			field.name = stock::text ( members [ t ] [ f ] );
			field.kind = letter == 'u' ? model_kind::UINT32 : letter == 'f' ? model_kind::FLOAT32 : letter == 'b' ? model_kind::BOOLEAN : letter == 'e' ? model_kind::ENTITY : letter == 'i' ? model_kind::INT32 : model_kind::RECORD;
			field.record = letter == 'v' ? 1 : letter == 'w' ? 0 : -1;
			field.count = t == 6 && f == 3 ? 32 : 1;
			made.fields.push ( stock::move ( field ) );

		}

		into.types.push ( stock::move ( made ) );

	}

}

int32_t code::model_find_type ( const model& in, const stock::text& name, const stock::text& space ) {

	if ( name.empty ( ) )
		return MODEL_NONE;

	stock::text bare = name.starts ( "::" ) ? name.part ( 2, name.size ( ) - 2 ) : name;

	for ( int32_t i = 0; i < in.types.count ( ); i++ )
		if ( in.types [ i ].name == bare )
			return i;

	stock::text scope = space;

	while ( !scope.empty ( ) ) {

		stock::writer joined;

		joined.add ( scope ).add ( "::" ).add ( bare );

		for ( int32_t i = 0; i < in.types.count ( ); i++ )
			if ( in.types [ i ].name == joined.get ( ) )
				return i;

		int32_t cut = -1;

		for ( int32_t i = 0; i + 1 < scope.size ( ); i++ )
			if ( scope [ i ] == ':' && scope [ i + 1 ] == ':' )
				cut = i;

		scope = cut >= 0 ? scope.part ( 0, cut ) : stock::text ( );

	}

	return MODEL_NONE;

}

bool code::model_scalar ( const stock::text& name, model_kind& kind ) {

	const char* names [ 21 ] = { "bool", "int8_t", "signed char", "char", "int16_t", "short", "int32_t", "int", "int64_t", "long long", "uint8_t", "unsigned char", "uint16_t", "unsigned short", "uint32_t", "unsigned int", "unsigned", "uint64_t", "unsigned long long", "float", "double" };
	const model_kind kinds [ 21 ] = { model_kind::BOOLEAN, model_kind::INT8, model_kind::INT8, model_kind::INT8, model_kind::INT16, model_kind::INT16, model_kind::INT32, model_kind::INT32, model_kind::INT64, model_kind::INT64, model_kind::UINT8, model_kind::UINT8, model_kind::UINT16, model_kind::UINT16, model_kind::UINT32, model_kind::UINT32, model_kind::UINT32, model_kind::UINT64, model_kind::UINT64, model_kind::FLOAT32, model_kind::FLOAT64 };

	for ( int32_t i = 0; i < 21; i++ ) {

		if ( name == names [ i ] ) {

			kind = kinds [ i ];

			return true;

		}

	}

	return false;

}

stock::text code::model_type_text ( const declared_unit& unit, int32_t type, const stock::text& space, const model& in ) {

	if ( type < 0 || type >= unit.types.count ( ) )
		return stock::text ( );

	const type_ref& one = unit.types [ type ];
	stock::writer out;
	int32_t found = model_find_type ( in, one.name, space );

	if ( one.is_const )
		out.add ( "const " );

	if ( found != MODEL_NONE )
		out.add ( "::" ).add ( in.types [ found ].name );
	else
		out.add ( one.name );

	if ( !one.arguments.empty ( ) ) {

		out.add ( " < " );

		for ( int32_t i = 0; i < one.arguments.count ( ); i++ ) {

			if ( i > 0 )
				out.add ( ", " );

			out.add ( model_type_text ( unit, one.arguments [ i ], space, in ) );

		}

		out.add ( " >" );

	}

	if ( one.is_pointer )
		out.letter ( '*' );

	if ( one.is_reference )
		out.letter ( '&' );

	return stock::text ( out.get ( ), out.size ( ) );

}

stock::text code::model_suggest ( const char* name, const char* const* known, int32_t count ) {

	int32_t best = -1;
	int32_t closest = 3;

	for ( int32_t i = 0; i < count; i++ ) {

		int32_t distance = model_distance ( name, known [ i ] );

		if ( distance < closest ) {

			closest = distance;
			best = i;

		}

	}

	return best >= 0 ? stock::text ( known [ best ] ) : stock::text ( );

}

int32_t code::model_distance ( const char* a, const char* b ) {

	int32_t size_a = stock::length ( a );
	int32_t size_b = stock::length ( b );

	if ( size_a > 64 || size_b > 64 )
		return 1000;

	int32_t row [ 65 ] = { };

	for ( int32_t j = 0; j <= size_b; j++ )
		row [ j ] = j;

	for ( int32_t i = 1; i <= size_a; i++ ) {

		int32_t diagonal = row [ 0 ];

		row [ 0 ] = i;

		for ( int32_t j = 1; j <= size_b; j++ ) {

			int32_t above = row [ j ];
			int32_t cost = a [ i - 1 ] == b [ j - 1 ] ? 0 : 1;

			row [ j ] = stock::min ( stock::min ( row [ j ] + 1, row [ j - 1 ] + 1 ), diagonal + cost );
			diagonal = above;

		}

	}

	return row [ size_b ];

}

bool code::model_phase_named ( const stock::text& name, model_phase& out ) {

	const char* names [ 6 ] = { "input", "before_tick", "tick", "after_tick", "frame", "draw" };

	for ( int32_t i = 0; i < 6; i++ ) {

		if ( name == names [ i ] ) {

			out = static_cast < model_phase > ( i );

			return true;

		}

	}

	return false;

}

bool code::model_tick_phase ( model_phase which ) {

	return which == model_phase::BEFORE_TICK || which == model_phase::TICK || which == model_phase::AFTER_TICK;

}