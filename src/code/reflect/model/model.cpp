#include "code/reflect/model/model.h"
#include "content/grids/grids.h"
#include "content/links/links.h"
#include "world/layouts/listing/listing.h"
#include "stock/strings/writer/writer.h"
#include "stock/essentials/basics/basics.h"
#include "stock/numbers/parsing/parsing.h"

stock::text code::model_choices ( const declaration& one ) {

	stock::writer out;

	for ( int32_t i = 0; i < one.values.count ( ); i++ ) {

		if ( one.values [ i ].value != i || i >= MODEL_CHOICES_MOST )
			return stock::text ( );

		out.add ( i > 0 ? " " : "" ).add ( one.values [ i ].name );

	}

	return out.take ( );

}

void code::model_warn_unsaved ( const stock::text& file, const declared_member& member, const char* why, problems& report ) {

	const declared_attribute* saved = declare_find_attribute ( member.attributes, "saved" );

	if ( saved && saved->arguments.count ( ) == 1 && saved->arguments [ 0 ].name == "off" )
		return;

	report.add ( problem_level::WARNING, file.get ( ), member.line, member.column, stock::writer ( ).add ( member.name ).add ( why ) );

}

bool code::model_build ( const char* module_name, const stock::list < model_source >& sources, model& out, problems& report ) {

	int32_t errors = report.errors;
	const char* struct_words [ 10 ] = { "component", "tag", "resource", "event", "value", "sound_block", "row", "was", "version", "typed" };
	const char* field_words [ 10 ] = { "range", "unit", "tip", "hidden", "replicated", "saved", "was", "object", "translated", "typed" };
	const char* function_words [ 10 ] = { "system", "importer", "check", "upgrade", "action", "builder", "test", "window", "inspector", "tool" };
	const char* system_words [ 14 ] = { "input", "before_tick", "tick", "after_tick", "frame", "draw", "before_swap", "after_swap", "before", "after", "parallel", "ahead", "always", "scene" };
	stock::list < stock::text > enums;
	stock::list < model_kind > enum_kinds;
	stock::list < stock::text > enum_choices;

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

		for ( const declared_member& loose : source.unit->loose )
			model_warn_unsaved ( source.path, loose, " is a variable outside the world, so saves and rewinding leave it out; keep it in a [[lathe::resource]], or mark it [[lathe::saved ( off )]] if that is meant", report );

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
			enum_choices.push ( model_choices ( one ) );

		}

	}

	stock::list < const declaration* > structs;
	stock::list < const model_source* > struct_sources;

	for ( const model_source& source : sources ) {

		for ( const declaration& one : source.unit->declarations ) {

			if ( one.kind != declared_kind::STRUCT || one.attributes.empty ( ) )
				continue;

			if ( declare_has_attribute ( one.attributes, "sound_block" ) ) {

				model_read_block ( one, *source.unit, source.header, out, report );

				continue;

			}

			model_type made;
			stock::writer full;
			bool role_given = false;

			if ( !one.space.empty ( ) )
				full.add ( one.space ).add ( "::" );

			full.add ( one.name );
			made.name = stock::text ( full.get ( ), full.size ( ) );
			made.register_name = made.name;

			for ( const declared_attribute& attribute : one.attributes ) {

				if ( attribute.name == "was" || attribute.name == "version" ) {

					stock::text value = attribute.arguments.count ( ) == 1 ? attribute.arguments [ 0 ].name : stock::text ( );
					double version = 0.0;

					if ( attribute.name == "was" && !value.empty ( ) && value.find ( "\"" ) < 0 && value.find ( "\\" ) < 0 )
						made.was = value.find ( "::" ) >= 0 || one.space.empty ( ) ? value : stock::writer ( ).add ( one.space ).add ( "::" ).add ( value ).take ( );
					else if ( attribute.name == "version" && model_number ( value, version ) && version >= 1.0 && version <= MODEL_VERSION_MOST && static_cast < double > ( static_cast < int32_t > ( version ) ) == version )
						made.version = static_cast < int32_t > ( version );
					else
						fail ( one.file, attribute.line, attribute.column, "lathe::", attribute.name.get ( ), attribute.name == "was" ? " takes the name the type had before, as in lathe::was ( foe )" : " takes a whole number from 1, as in lathe::version ( 2 )" );

					continue;

				}

				if ( attribute.name == "typed" ) {

					bool plain = attribute.arguments.empty ( ) || ( attribute.arguments.count ( ) == 1 && attribute.arguments [ 0 ].values.empty ( ) );

					made.typed = true;
					made.typed_tip = !attribute.arguments.empty ( ) ? attribute.arguments [ 0 ].name : stock::text ( );

					if ( !plain || !declare_has_attribute ( one.attributes, "event" ) )
						fail ( one.file, attribute.line, attribute.column, "lathe::typed stands on an event, with one text that says what typing it does, or on a field of a resource; not on ", made.name.get ( ), nullptr );

					continue;

				}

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
				else if ( attribute.name == "row" )
					made.role = model_role::ROW;
				else
					known_role = false;

				if ( !known_role ) {

					unknown ( one, attribute, struct_words, 10 );

					continue;

				}

				role_given = true;

				if ( made.role == model_role::ROW ) {

					stock::text path = attribute.arguments.count ( ) == 1 ? attribute.arguments [ 0 ].name : stock::text ( );

					bool known = path.ends ( "/" ) || content::grids_format ( path ) != content::grid_format::NONE;

					if ( !known || path.find ( "\"" ) >= 0 || path.find ( "\\" ) >= 0 || path.find ( ".." ) >= 0 || path.find ( ":" ) >= 0 || path.starts ( "/" ) )
						fail ( one.file, attribute.line, attribute.column, "lathe::row takes the table's path from the game's folder, a .csv, .tsv, .json or .xml file, as in lathe::row ( \"data/weapons.csv\" ), or a folder with a file for each object, as in lathe::row ( \"data/weapons/\" )", nullptr, nullptr );

					made.rows = path;

					continue;

				}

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
					else if ( argument.name == "guessed" && event )
						made.guessed = true;
					else if ( argument.name == "needs" && event && argument.values.count ( ) == 1 )
						made.needs = argument.values [ 0 ];
					else
						fail ( one.file, attribute.line, attribute.column, "lathe::", attribute.name.get ( ), event ? " takes only frame, to_server, to_clients, unreliable, guessed or needs with the name of a right" : made.role == model_role::COMPONENT ? " takes only frame or interpolated, or replicated" : " takes only frame or interpolated" );

				}

				if ( made.unreliable && made.flow == 0 )
					fail ( one.file, attribute.line, attribute.column, "lathe::", attribute.name.get ( ), " is unreliable only when it goes to_server or to_clients" );

				if ( !made.needs.empty ( ) && made.flow != 1 )
					fail ( one.file, attribute.line, attribute.column, "lathe::", attribute.name.get ( ), " needs a right only when it goes to_server" );

				if ( made.guessed && ( made.flow != 2 || made.unreliable ) )
					fail ( one.file, attribute.line, attribute.column, "lathe::", attribute.name.get ( ), " is guessed only when it goes to_clients and is reliable" );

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

			if ( member.is_static ) {

				if ( !member.is_fixed )
					model_warn_unsaved ( one.file, member, " is static, so every entity shares it and saves leave it out; make it a field, or mark it [[lathe::saved ( off )]] if that is meant", report );

				continue;

			}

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
					unknown ( one, attribute, field_words, 10 );

				if ( attribute.name == "was" && !attribute.arguments.empty ( ) )
					field.was = attribute.arguments [ 0 ].name;

				if ( attribute.name == "hidden" )
					field.hidden = true;

				if ( attribute.name == "typed" ) {

					field.typed = attribute.arguments.empty ( ) && out.types [ index ].role == model_role::RESOURCE;

					if ( !field.typed )
						fail ( one.file, attribute.line, attribute.column, "lathe::typed stands alone on a field of a resource, not on ", member.name.get ( ), nullptr );

				}

				if ( attribute.name == "translated" ) {

					bool label = kind.is_pointer && kind.is_const && kind.name == "char" && out.types [ index ].role == model_role::ROW;
					bool text = !kind.is_pointer && !kind.is_reference && kind.name == "lathe::text";

					field.translated = ( label || text ) && member.count == 1 && attribute.arguments.empty ( );

					if ( !field.translated )
						fail ( one.file, attribute.line, attribute.column, "lathe::translated stands alone on a lathe::text, or on a const char* of a row, not on ", member.name.get ( ), nullptr );

				}

				if ( attribute.name == "object" ) {

					int32_t held = attribute.arguments.count ( ) == 1 ? model_find_type ( out, attribute.arguments [ 0 ].name, one.space ) : MODEL_NONE;

					if ( held != MODEL_NONE && out.types [ held ].rows.ends ( "/" ) && kind.name == "lathe::asset" && !kind.is_pointer && !kind.is_reference && member.count == 1 )
						field.object = out.types [ held ].name;
					else
						fail ( one.file, attribute.line, attribute.column, "lathe::object names a struct whose lathe::row is a folder, on a lathe::asset, not on ", member.name.get ( ), nullptr );

				}

				if ( attribute.name == "saved" ) {

					field.unsaved = attribute.arguments.count ( ) == 1 && attribute.arguments [ 0 ].name == "off" && attribute.arguments [ 0 ].values.empty ( );

					if ( !field.unsaved && !attribute.arguments.empty ( ) )
						fail ( one.file, attribute.line, attribute.column, "lathe::saved takes only off, on ", member.name.get ( ), nullptr );

				}

				if ( attribute.name == "unit" || attribute.name == "tip" ) {

					if ( attribute.arguments.count ( ) == 1 && !attribute.arguments [ 0 ].name.empty ( ) && attribute.arguments [ 0 ].values.empty ( ) )
						( attribute.name == "tip" ? field.tip : field.unit ) = attribute.arguments [ 0 ].name;
					else
						fail ( one.file, attribute.line, attribute.column, attribute.name == "tip" ? "lathe::tip takes one text, on " : "lathe::unit takes one text such as \"m\", on ", member.name.get ( ), nullptr );

				}

				if ( attribute.name == "range" ) {

					double least = 0.0;
					double most = 0.0;

					if ( attribute.arguments.count ( ) == 2 && stock::scan_real ( attribute.arguments [ 0 ].name.get ( ), attribute.arguments [ 0 ].name.size ( ), least ).fine && stock::scan_real ( attribute.arguments [ 1 ].name.get ( ), attribute.arguments [ 1 ].name.size ( ), most ).fine && least < most ) {

						field.least = attribute.arguments [ 0 ].name;
						field.most = attribute.arguments [ 1 ].name;

					} else {

						fail ( one.file, attribute.line, attribute.column, "lathe::range takes two numbers, the smaller one first, on ", member.name.get ( ), nullptr );

					}

				}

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

			if ( kind.is_pointer && kind.is_const && kind.name == "char" && out.types [ index ].role == model_role::ROW && field.count == 1 ) {

				field.kind = model_kind::LABEL;
				out.types [ index ].fields.push ( stock::move ( field ) );

				continue;

			}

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

			} else if ( kind.name == "lathe::asset" ) {

				field.kind = model_kind::ASSET;

			} else if ( kind.name == "lathe::buffer" ) {

				field.kind = model_kind::BUFFER;

				if ( kind.arguments.count ( ) != 1 )
					continue;

				const type_ref& item = unit.types [ kind.arguments [ 0 ] ];
				int32_t listed = model_find_text ( enums, item.name, one.space );

				if ( item.is_pointer || item.is_reference || item.name == "lathe::text" || item.name == "lathe::buffer" || item.name == "lathe::map" ) {

					fail ( one.file, member.line, member.column, member.name.get ( ), " is a list of ", item.is_pointer || item.is_reference ? "pointers or references; a list holds plain data" : "stored text or lists; a list holds plain data" );

					continue;

				}

				if ( item.name == "lathe::entity" ) {

					field.item = model_kind::ENTITY;

				} else if ( item.name == "lathe::asset" ) {

					field.item = model_kind::ASSET;

				} else if ( listed >= 0 ) {

					field.item = enum_kinds [ listed ];
					field.choices = enum_choices [ listed ];

				} else if ( !model_scalar ( item.name, field.item ) ) {

					field.item_record = model_find_type ( out, item.name, one.space );

					if ( field.item_record == MODEL_NONE || out.types [ field.item_record ].role == model_role::TAG ) {

						fail ( one.file, member.line, member.column, member.name.get ( ), " is a list of a type the generator does not know; a struct in a list is marked [[lathe::value]]: ", item.name.get ( ) );

						continue;

					}

					field.item = model_kind::RECORD;

				}

			} else if ( kind.name == "lathe::map" && kind.arguments.count ( ) == 2 ) {

				model_field sides [ 2 ];
				stock::text words [ 2 ];
				bool known = true;

				for ( int32_t side = 0; side < 2 && known; side++ ) {

					const type_ref& given = unit.types [ kind.arguments [ side ] ];
					int32_t listed = model_find_text ( enums, given.name, one.space );

					sides [ side ].name = stock::text ( side == 0 ? "key" : "value" );
					known = !given.is_pointer && !given.is_reference && model_plain ( out, given.name, one.space, sides [ side ], words [ side ] );

					if ( !known && listed >= 0 && !given.is_pointer && !given.is_reference ) {

						sides [ side ].kind = enum_kinds [ listed ];
						sides [ side ].choices = enum_choices [ listed ];
						words [ side ] = stock::writer ( ).add ( "::" ).add ( enums [ listed ] ).take ( );
						known = true;

					}

					if ( !known )
						fail ( one.file, member.line, member.column, member.name.get ( ), side == 0 ? " is a map with a key the generator cannot use: " : " is a map to a type the generator does not know; a struct in a map is marked [[lathe::value]]: ", given.name.get ( ) );

				}

				if ( known && !model_keys ( sides [ 0 ].kind ) )
					fail ( one.file, member.line, member.column, member.name.get ( ), " is a map whose key is not a whole number, an enum, a lathe::entity or a lathe::asset", nullptr );

				if ( !known || !model_keys ( sides [ 0 ].kind ) )
					continue;

				field.kind = model_kind::BUFFER;
				field.item = model_kind::RECORD;
				field.keyed = true;
				field.item_record = model_entry_type ( out, sides, words );

			} else {

				int32_t found_enum = model_find_text ( enums, kind.name, one.space );

				if ( found_enum >= 0 ) {

					field.kind = enum_kinds [ found_enum ];
					field.choices = enum_choices [ found_enum ];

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

		if ( out.types [ index ].role == model_role::ROW && model_holds_links ( out, index ) )
			fail ( one.file, one.line, one.column, one.name.get ( ), " is filled from a table, so it cannot hold a lathe::entity, lathe::text or lathe::buffer; use const char* for words", nullptr );

		if ( out.types [ index ].guessed && ( !model_has_whole ( out.types [ index ], "guess" ) || !model_has_whole ( out.types [ index ], "target" ) ) )
			fail ( one.file, one.line, one.column, one.name.get ( ), " is guessed, so it needs int32_t guess and int32_t target", nullptr );

	}

	for ( const model_source& source : sources ) {

		for ( const declaration& one : source.unit->declarations ) {

			int32_t index = one.kind == declared_kind::STRUCT ? model_find_type ( out, one.name, one.space ) : MODEL_NONE;

			if ( index == MODEL_NONE || out.types [ index ].builtin )
				continue;

			for ( const declared_member& member : one.members )
				for ( const model_field& field : out.types [ index ].fields )
					if ( field.name == member.name && field.item == model_kind::RECORD && model_holds_stored ( out, field.item_record ) )
						fail ( one.file, member.line, member.column, member.name.get ( ), field.keyed ? " is a map to values that keep text or lists of their own; a map holds plain data" : " is a list of items that keep text or lists of their own; a list holds plain data", nullptr );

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
				else if ( attribute.name == "importer" )
					model_read_importer ( one, attribute, *source.unit, out, report );
				else if ( attribute.name == "check" )
					model_read_check ( one, attribute, *source.unit, out, report );
				else if ( attribute.name == "upgrade" )
					model_read_upgrade ( one, attribute, *source.unit, out, report );
				else if ( attribute.name == "action" || attribute.name == "tool" )
					model_read_errand ( one, attribute, *source.unit, out, report );
				else if ( attribute.name == "builder" )
					model_read_builder ( one, attribute, *source.unit, out, report );
				else if ( attribute.name == "test" )
					model_read_trial ( one, attribute, *source.unit, out, report );
				else if ( attribute.name == "window" || attribute.name == "inspector" )
					model_read_pane ( one, attribute, *source.unit, out, report );
				else
					unknown ( one, attribute, function_words, 10 );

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

				} else if ( argument.name == "ahead" ) {

					made.ahead = true;

				} else if ( argument.name == "always" ) {

					made.always = true;

				} else if ( argument.name == "scene" ) {

					if ( argument.values.count ( ) != 1 || !argument.values [ 0 ].ends ( ".scene" ) )
						fail ( one.file, system->line, system->column, made.name.get ( ), " needs the path of one scene, as in scene ( \"scenes/shop.scene\" )", nullptr );
					else if ( !made.scene.empty ( ) )
						fail ( one.file, system->line, system->column, made.name.get ( ), " names two scenes; a system belongs to one scene or to all of them", nullptr );
					else
						made.scene = argument.values [ 0 ];

				} else {

					stock::writer message;
					stock::text suggestion = model_suggest ( argument.name.get ( ), system_words, 14 );

					message.add ( argument.name ).add ( " is not a system option" );

					if ( !suggestion.empty ( ) )
						message.add ( "; did you mean " ).add ( suggestion ).letter ( '?' );

					report.add ( problem_level::ERROR, one.file.get ( ), system->line, system->column, message );

				}

			}

			bool swaps = made.when == model_phase::BEFORE_SWAP || made.when == model_phase::AFTER_SWAP;

			if ( !phased )
				fail ( one.file, one.line, one.column, made.name.get ( ), " needs its phase, as in lathe::system ( tick )", nullptr );
			else if ( swaps && ( made.ahead || made.always ) )
				fail ( one.file, one.line, one.column, made.name.get ( ), " runs once around a swap of code; ahead and always are for systems of a tick phase", nullptr );
			else if ( swaps && !made.scene.empty ( ) )
				fail ( one.file, one.line, one.column, made.name.get ( ), " runs once around a swap of code, for the whole game; it cannot belong to one scene", nullptr );
			else if ( made.ahead && !model_tick_phase ( made.when ) )
				fail ( one.file, one.line, one.column, made.name.get ( ), " runs every frame already; only a system of a tick phase can also run ahead", nullptr );
			else if ( made.always && !model_tick_phase ( made.when ) )
				fail ( one.file, one.line, one.column, made.name.get ( ), " runs every frame, paused or not; only a system of a tick phase can be marked always", nullptr );

			for ( const declared_parameter& parameter : one.parameters ) {

				model_parameter given;
				const type_ref& kind = source.unit->types [ parameter.type ];

				given.name = parameter.name;
				given.type_text = model_type_text ( *source.unit, parameter.type, one.space, out );

				if ( kind.name == "lathe::query" ) {

					given.kind = parameter_kind::QUERY;

					for ( int32_t part : kind.arguments ) {

						const type_ref& term = source.unit->types [ part ];

						if ( term.name == "lathe::entity" ) {

							if ( term.is_reference && !term.is_const )
								fail ( one.file, one.line, one.column, made.name.get ( ), " cannot change which entity a row belongs to; ask for lathe::entity without the &", nullptr );

							continue;

						}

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

					if ( given.terms.empty ( ) && !kind.arguments.empty ( ) && source.unit->types [ kind.arguments [ 0 ] ].name == "lathe::entity" )
						fail ( one.file, one.line, one.column, made.name.get ( ), " queries entities without saying which: name a component or a tag they have", nullptr );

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

				} else if ( kind.name == "lathe::online" ) {

					given.kind = parameter_kind::ONLINE;

					if ( made.when != model_phase::FRAME )
						fail ( one.file, one.line, one.column, made.name.get ( ), " is not in the frame phase, the only one that can host, join or leave a game", nullptr );

				} else if ( kind.name == "lathe::controls" ) {

					given.kind = parameter_kind::CONTROLS;

					if ( made.when != model_phase::FRAME )
						fail ( one.file, one.line, one.column, made.name.get ( ), " is not in the frame phase, the only one that reads this player's own controls", nullptr );

				} else if ( kind.name == "lathe::seats" ) {

					given.kind = parameter_kind::SEATS;
					given.terms.push ( model_term { model_find_type ( out, stock::text ( "lathe::network" ), one.space ), true } );

					if ( made.when == model_phase::DRAW )
						fail ( one.file, one.line, one.column, made.name.get ( ), " draws and cannot change what a player may do", nullptr );

				} else if ( kind.name == "lathe::web" ) {

					given.kind = parameter_kind::WEB;

					if ( made.when == model_phase::DRAW )
						fail ( one.file, one.line, one.column, made.name.get ( ), " draws and cannot ask the web", nullptr );

				} else if ( kind.name == "lathe::saves" ) {

					given.kind = parameter_kind::SAVES;

					if ( made.when != model_phase::FRAME )
						fail ( one.file, one.line, one.column, made.name.get ( ), " is not in the frame phase, the only one that can save or load a game", nullptr );

				} else if ( kind.name == "lathe::choices" ) {

					given.kind = parameter_kind::CHOICES;

					if ( made.when != model_phase::FRAME )
						fail ( one.file, one.line, one.column, made.name.get ( ), " is not in the frame phase, the only one that knows what this player chose", nullptr );

				} else if ( kind.name == "lathe::photos" ) {

					given.kind = parameter_kind::PHOTOS;

					if ( made.when != model_phase::FRAME )
						fail ( one.file, one.line, one.column, made.name.get ( ), " is not in the frame phase, the only one that can take a photo", nullptr );

				} else if ( kind.name == "lathe::replay" ) {

					given.kind = parameter_kind::REPLAY;

					if ( !model_tick_phase ( made.when ) )
						fail ( one.file, one.line, one.column, made.name.get ( ), " does not run on the tick, where a recording is marked", nullptr );

				} else if ( kind.name == "lathe::report" ) {

					given.kind = parameter_kind::REPORT;

				} else if ( kind.name == "lathe::sketch" ) {

					given.kind = parameter_kind::SKETCH;

					if ( !model_tick_phase ( made.when ) && made.when != model_phase::INPUT && made.when != model_phase::FRAME )
						fail ( one.file, one.line, one.column, made.name.get ( ), " sketches in the world, so it runs on the tick or in the frame phase", nullptr );

				} else if ( kind.name == "lathe::assets" || kind.name == "lathe::parts" || kind.name == "lathe::tables" ) {

					given.kind = parameter_kind::ASSETS;

				} else if ( kind.name == "lathe::rays" ) {

					const char* const touched [ ] = {

						"lathe::position", "lathe::rotation", "lathe::scale", "lathe::position_2d", "lathe::rotation_2d", "lathe::scale_2d", "lathe::parent", "lathe::children", "lathe::enclosure", "lathe::handover_2d",
						"lathe::rigid_body_3d", "lathe::rigid_body_2d", "lathe::collider_3d", "lathe::collider_2d", "lathe::plane_3d", "lathe::tile_map_2d", "lathe::flatten_3d", "lathe::outline_2d", "lathe::heights_3d", "lathe::broken_3d", "lathe::voxels_3d",
						"lathe::conveyor_3d", "lathe::conveyor_2d", "lathe::one_way_3d", "lathe::one_way_2d", "lathe::force_zone_3d", "lathe::force_zone_2d", "lathe::mesh_3d", "lathe::model_3d", "lathe::physics_settings", "lathe::scene_physics", "lathe::tick",
						"lathe::skeleton_3d", "lathe::animator_3d", "lathe::pace_3d", "lathe::rig_3d", "lathe::stances_3d", "lathe::legs_3d", "lathe::feet_3d", "lathe::ik_3d", "lathe::tie_3d", "lathe::net_entity", "lathe::net_lent", "lathe::net_ahead"

					};

					given.kind = parameter_kind::RAYS;

					for ( const char* name : touched ) {

						int32_t type = model_find_type ( out, stock::text ( name ), one.space );

						if ( type != MODEL_NONE )
							given.terms.push ( model_term { type, false } );

					}

				} else if ( kind.name == "lathe::ways" ) {

					const char* touched [ 3 ] = { "lathe::nav_mesh_3d", "lathe::nav_agent_3d", "lathe::nav_costs_3d" };

					given.kind = parameter_kind::WAYS;

					for ( const char* name : touched ) {

						int32_t type = model_find_type ( out, stock::text ( name ), one.space );

						if ( type != MODEL_NONE )
							given.terms.push ( model_term { type, false } );

					}

				} else if ( kind.name == "lathe::tiles" ) {

					const char* touched [ 9 ] = { "lathe::position", "lathe::rotation", "lathe::scale", "lathe::position_2d", "lathe::rotation_2d", "lathe::scale_2d", "lathe::parent", "lathe::children", "lathe::tile_map_2d" };

					given.kind = parameter_kind::TILES;

					for ( const char* name : touched ) {

						int32_t type = model_find_type ( out, stock::text ( name ), one.space );

						if ( type != MODEL_NONE )
							given.terms.push ( model_term { type, false } );

					}

				} else if ( kind.name == "lathe::family" ) {

					const char* touched [ 8 ] = { "lathe::position", "lathe::rotation", "lathe::scale", "lathe::position_2d", "lathe::rotation_2d", "lathe::scale_2d", "lathe::parent", "lathe::children" };

					given.kind = parameter_kind::FAMILY;

					for ( const char* name : touched ) {

						int32_t type = model_find_type ( out, stock::text ( name ), one.space );

						if ( type != MODEL_NONE )
							given.terms.push ( model_term { type, false } );

					}

				} else if ( kind.name == "lathe::tags" ) {

					given.kind = parameter_kind::TAGS;

				} else if ( kind.name == "lathe::kept" ) {

					given.kind = parameter_kind::KEPT;

				} else if ( kind.name == "lathe::random" ) {

					const char* touched [ 3 ] = { "lathe::random_settings", "lathe::tick", "lathe::net_entity" };

					given.kind = parameter_kind::RANDOM;

					for ( const char* name : touched ) {

						int32_t type = model_find_type ( out, stock::text ( name ), one.space );

						if ( type != MODEL_NONE )
							given.terms.push ( model_term { type, false } );

					}

				} else if ( kind.name == "lathe::rows" && kind.arguments.count ( ) == 1 ) {

					given.kind = parameter_kind::ROWS;
					given.type = model_find_type ( out, source.unit->types [ kind.arguments [ 0 ] ].name, one.space );

					if ( given.type == MODEL_NONE || out.types [ given.type ].role != model_role::ROW )
						fail ( one.file, one.line, one.column, made.name.get ( ), " reads rows of a type that is not marked lathe::row: ", source.unit->types [ kind.arguments [ 0 ] ].name.get ( ) );

				} else if ( ( kind.name == "lathe::events" || kind.name == "lathe::emit" ) && kind.arguments.count ( ) == 1 ) {

					given.kind = kind.name == "lathe::events" ? parameter_kind::EVENTS : parameter_kind::EMIT;
					given.type = model_find_type ( out, source.unit->types [ kind.arguments [ 0 ] ].name, one.space );

					if ( given.type == MODEL_NONE || out.types [ given.type ].role != model_role::EVENT )
						fail ( one.file, one.line, one.column, made.name.get ( ), " reads or sends something that is not an event: ", source.unit->types [ kind.arguments [ 0 ] ].name.get ( ) );

				} else if ( ( kind.name == "lathe::gained" || kind.name == "lathe::lost" ) && kind.arguments.count ( ) == 1 ) {

					int32_t type = model_find_type ( out, source.unit->types [ kind.arguments [ 0 ] ].name, one.space );

					if ( type == MODEL_NONE || ( out.types [ type ].role != model_role::COMPONENT && out.types [ type ].role != model_role::TAG ) ) {

						fail ( one.file, one.line, one.column, made.name.get ( ), " waits for something that is not a component: ", source.unit->types [ kind.arguments [ 0 ] ].name.get ( ) );

						continue;

					}

					if ( !model_tick_phase ( made.when ) )
						fail ( one.file, one.line, one.column, made.name.get ( ), " does not run on the tick, where components come and go: ", out.types [ type ].name.get ( ) );

					if ( out.types [ type ].frame )
						fail ( one.file, one.line, one.column, made.name.get ( ), " runs on the tick and cannot see frame state: ", out.types [ type ].name.get ( ) );

					given.kind = parameter_kind::EVENTS;
					given.type = model_told_type ( out, type, kind.name == "lathe::gained" ? model_told::GAINED : model_told::LOST, made.name );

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

			stock::writer unsplit;

			if ( made.parallel && !model_splits ( out, made, unsplit ) )
				fail ( one.file, one.line, one.column, made.name.get ( ), unsplit.get ( ), nullptr );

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

bool code::model_number ( const stock::text& from, double& out ) {

	bool marked = from.ends ( "f" ) && from.find ( "." ) >= 0;

	return stock::scan_real ( from.get ( ), from.size ( ) - ( marked ? 1 : 0 ), out ).fine;

}

void code::model_read_block ( const declaration& one, const declared_unit& unit, bool header, model& out, problems& report ) {

	model_block made;
	stock::writer full;

	auto fail = [ & ] ( int32_t line, int32_t column, const stock::text& name, const char* what ) {

		stock::writer message;

		message.add ( name ).add ( what );
		report.add ( problem_level::ERROR, one.file.get ( ), line, column, message );

	};

	if ( !one.space.empty ( ) )
		full.add ( one.space ).add ( "::" );

	full.add ( one.name );
	made.name = full.take ( );
	made.register_name = one.name;

	if ( !header )
		fail ( one.line, one.column, made.name, " is a sound block, so it belongs in a header the generated code can include" );

	if ( one.has_bases || one.has_virtual )
		fail ( one.line, one.column, made.name, " is stored as plain data, so it cannot have base classes or virtual functions" );

	if ( !one.has_functions )
		fail ( one.line, one.column, made.name, " is a sound block, so it needs void run ( lathe::sound_span& span )" );

	for ( const declared_argument& argument : declare_find_attribute ( one.attributes, "sound_block" )->arguments ) {

		if ( argument.name == "stereo" )
			made.stereo = true;
		else
			fail ( one.line, one.column, stock::text ( "lathe::sound_block" ), " takes only stereo" );

	}

	for ( const declared_member& member : one.members ) {

		const declared_attribute* marked = declare_find_attribute ( member.attributes, "setting" );
		double least = 0.0;
		double most = 0.0;

		if ( !marked )
			continue;

		bool ranged = marked->arguments.count ( ) == 2 && model_number ( marked->arguments [ 0 ].name, least ) && model_number ( marked->arguments [ 1 ].name, most ) && most > least;

		if ( unit.types [ member.type ].name != "float" || member.count != 1 || member.is_static )
			fail ( member.line, member.column, member.name, " is a setting of a sound block, which is one float" );
		else if ( !ranged )
			fail ( member.line, member.column, member.name, " needs its least and most, as in lathe::setting ( 20, 2000 )" );
		else if ( made.knobs.count ( ) >= MODEL_KNOBS_MOST )
			fail ( member.line, member.column, member.name, " is one setting too many; a sound block has at most 8" );
		else
			made.knobs.push ( { member.name, marked->arguments [ 0 ].name, marked->arguments [ 1 ].name } );

	}

	out.blocks.push ( stock::move ( made ) );

}

void code::model_read_check ( const declaration& one, const declared_attribute& marked, const declared_unit& unit, model& out, problems& report ) {

	model_check made;
	stock::writer full;
	double version = 0.0;

	auto fail = [ & ] ( const stock::text& first, const char* what ) {

		report.add ( problem_level::ERROR, one.file.get ( ), marked.line, marked.column, stock::writer ( ).add ( first ).add ( what ) );

	};

	full.add ( "::" );

	if ( !one.space.empty ( ) )
		full.add ( one.space ).add ( "::" );

	made.name = one.name;
	made.space = one.space;
	made.function = full.add ( one.name ).take ( );

	for ( const declared_argument& argument : marked.arguments ) {

		if ( argument.name == "version" ) {

			if ( argument.values.count ( ) != 1 || !model_number ( argument.values [ 0 ], version ) || version < 0.0 || version > 4294967295.0 || static_cast < double > ( static_cast < uint32_t > ( version ) ) != version )
				fail ( made.name, " takes a whole number as its version, as in version ( 2 )" );
			else
				made.version = argument.values [ 0 ];

			continue;

		}

		if ( argument.name.empty ( ) || argument.name.find ( "." ) >= 0 || argument.name.find ( "\"" ) >= 0 || argument.name.find ( "\\" ) >= 0 || argument.name.find ( "/" ) >= 0 || argument.name.find ( " " ) >= 0 )
			fail ( argument.name, " cannot be the ending of the files a check looks at; give it without its dot, as in \"csv\"" );
		else if ( made.endings.find ( argument.name ) < 0 )
			made.endings.push ( argument.name );

	}

	bool shaped = one.parameters.count ( ) == 2;

	for ( int32_t i = 0; shaped && i < 2; i++ ) {

		const type_ref& given = unit.types [ one.parameters [ i ].type ];

		shaped = given.is_reference && given.is_const == ( i == 0 ) && given.name == ( i == 0 ? "lathe::import_source" : "lathe::check_notes" );

	}

	if ( !shaped )
		fail ( made.name, " is a check, so it takes const lathe::import_source& from, lathe::check_notes& notes" );

	if ( made.endings.empty ( ) )
		fail ( made.name, " needs the ending of the files it looks at, as in lathe::check ( \"csv\" )" );

	out.checks.push ( stock::move ( made ) );

}

void code::model_read_errand ( const declaration& one, const declared_attribute& marked, const declared_unit& unit, model& out, problems& report ) {

	model_errand made;
	stock::writer full;

	auto fail = [ & ] ( const stock::text& first, const char* what ) {

		report.add ( problem_level::ERROR, one.file.get ( ), marked.line, marked.column, stock::writer ( ).add ( first ).add ( what ) );

	};

	full.add ( "::" );

	if ( !one.space.empty ( ) )
		full.add ( one.space ).add ( "::" );

	made.name = one.name;
	made.space = one.space;
	made.function = full.add ( one.name ).take ( );

	made.aims = marked.name == "tool";

	for ( const declared_argument& argument : marked.arguments ) {

		bool worded = argument.values.count ( ) == 1 && !argument.values [ 0 ].empty ( );

		if ( argument.values.empty ( ) && made.title.empty ( ) && argument.name != "tip" && argument.name != "menu" && argument.name != "keys" )
			made.title = argument.name;
		else if ( argument.name == "tip" && worded )
			made.tip = argument.values [ 0 ];
		else if ( argument.name == "menu" && worded )
			made.menu = argument.values [ 0 ];
		else if ( argument.name == "keys" && worded )
			made.keys = argument.values [ 0 ];
		else
			fail ( argument.name, " is not a part of an action; it takes its title, tip ( \"...\" ), menu ( \"...\" ) and keys ( \"...\" )" );

	}

	if ( made.title.empty ( ) )
		fail ( made.name, " needs the title people see, as in lathe::action ( \"Scatter trees\" )" );

	bool handed = !one.parameters.empty ( );

	if ( handed ) {

		const type_ref& first = unit.types [ one.parameters [ 0 ].type ];

		handed = first.name == ( made.aims ? "lathe::aim" : "lathe::desk" ) && first.is_reference && !first.is_const && ( !made.aims || one.parameters.count ( ) == 1 );

	}

	if ( !handed )
		fail ( made.name, made.aims ? " is a scene tool, so it takes one parameter, lathe::aim& at" : " is an action, so its first parameter is lathe::desk& at" );

	for ( int32_t i = 1; handed && i < one.parameters.count ( ); i++ ) {

		const declared_parameter& given = one.parameters [ i ];
		const type_ref& kind = unit.types [ given.type ];
		bool plain = !kind.is_reference && !kind.is_pointer;
		model_input input;

		input.name = given.name;
		input.required = !given.has_default;
		input.written = kind.is_pointer ? stock::text ( "const char*" ) : kind.name;

		if ( plain && ( kind.name == "float" || kind.name == "double" ) )
			input.kind = stock::text ( "NUMBER" );
		else if ( plain && ( kind.name == "int32_t" || kind.name == "int" ) )
			input.kind = stock::text ( "WHOLE" );
		else if ( plain && kind.name == "bool" )
			input.kind = stock::text ( "TRUTH" );
		else if ( kind.name == "char" && kind.is_const && kind.is_pointer )
			input.kind = stock::text ( "TEXT" );
		else
			fail ( given.name, " cannot be given to an action; a parameter is a float, an int32_t, a bool or a const char*" );

		if ( given.name.empty ( ) )
			fail ( made.name, " has a parameter without a name; the name is what people type" );

		if ( given.has_default ) {

			double number = 0.0;
			stock::text value = given.fallback;

			if ( input.kind == "NUMBER" && ( value.ends ( "f" ) || value.ends ( "F" ) ) )
				value = value.part ( 0, value.size ( ) - 1 );

			bool counts = input.kind == "NUMBER" || input.kind == "WHOLE";

			if ( ( counts && !model_number ( value, number ) ) || ( input.kind == "TRUTH" && value != "true" && value != "false" ) || ( input.kind == "TEXT" && !given.has_words ) )
				fail ( given.name, " needs a plain value as its default, such as 4, 0.5f, true or \"oak\"" );

			input.fallback = value;

		}

		made.inputs.push ( stock::move ( input ) );

	}

	for ( const model_errand& other : out.errands )
		if ( other.function == made.function )
			fail ( made.name, " is an action twice; two actions cannot share a name" );

	out.errands.push ( stock::move ( made ) );

}

void code::model_read_pane ( const declaration& one, const declared_attribute& marked, const declared_unit& unit, model& out, problems& report ) {

	model_errand made;
	stock::writer full;

	auto fail = [ & ] ( const stock::text& first, const char* what ) {

		report.add ( problem_level::ERROR, one.file.get ( ), marked.line, marked.column, stock::writer ( ).add ( first ).add ( what ) );

	};

	full.add ( "::" );

	if ( !one.space.empty ( ) )
		full.add ( one.space ).add ( "::" );

	made.name = one.name;
	made.space = one.space;
	made.function = full.add ( one.name ).take ( );
	made.shows = true;

	bool inspects = marked.name == "inspector";

	for ( const declared_argument& argument : marked.arguments ) {

		if ( argument.values.empty ( ) && made.title.empty ( ) && argument.name != "tip" )
			made.title = argument.name;
		else if ( argument.name == "tip" && argument.values.count ( ) == 1 && !argument.values [ 0 ].empty ( ) )
			made.tip = argument.values [ 0 ];
		else
			fail ( argument.name, " is not a part of it; it takes its title and tip ( \"...\" )" );

	}

	if ( made.title.empty ( ) && inspects )
		made.title = one.name;

	if ( made.title.empty ( ) )
		fail ( made.name, " needs the title people see, as in lathe::window ( \"Level check\" )" );

	bool handed = one.parameters.count ( ) == ( inspects ? 2 : 1 );

	if ( handed ) {

		const type_ref& first = unit.types [ one.parameters [ 0 ].type ];

		handed = first.name == "lathe::pane" && first.is_reference && !first.is_const;

	}

	if ( !handed )
		fail ( made.name, inspects ? " is an inspector, so it takes lathe::pane& at and the component it shows, such as const fence& what" : " is a window, so it takes one parameter, lathe::pane& at" );

	if ( handed && inspects ) {

		const type_ref& kind = unit.types [ one.parameters [ 1 ].type ];
		int32_t type = kind.is_reference && kind.is_const ? model_find_type ( out, kind.name, one.space ) : MODEL_NONE;

		if ( type == MODEL_NONE || out.types [ type ].role != model_role::COMPONENT )
			fail ( made.name, " needs a component to show, as a const reference such as const fence& what" );
		else
			made.parts.push ( type );

	}

	for ( const model_errand& other : out.errands )
		if ( other.function == made.function )
			fail ( made.name, " is an action, a builder, a window or an inspector twice; two of them cannot share a name" );

	out.errands.push ( stock::move ( made ) );

}

void code::model_read_builder ( const declaration& one, const declared_attribute& marked, const declared_unit& unit, model& out, problems& report ) {

	model_errand made;
	stock::writer full;

	auto fail = [ & ] ( const stock::text& first, const char* what ) {

		report.add ( problem_level::ERROR, one.file.get ( ), marked.line, marked.column, stock::writer ( ).add ( first ).add ( what ) );

	};

	full.add ( "::" );

	if ( !one.space.empty ( ) )
		full.add ( one.space ).add ( "::" );

	made.name = one.name;
	made.space = one.space;
	made.function = full.add ( one.name ).take ( );

	for ( const declared_argument& argument : marked.arguments ) {

		if ( argument.values.empty ( ) && made.title.empty ( ) && argument.name != "tip" )
			made.title = argument.name;
		else if ( argument.name == "tip" && argument.values.count ( ) == 1 && !argument.values [ 0 ].empty ( ) )
			made.tip = argument.values [ 0 ];
		else
			fail ( argument.name, " is not a part of a builder; it takes its title and tip ( \"...\" )" );

	}

	if ( made.title.empty ( ) )
		fail ( made.name, " needs the title people see, as in lathe::builder ( \"Fence\" )" );

	for ( int32_t i = 0; i < one.parameters.count ( ); i++ ) {

		const type_ref& kind = unit.types [ one.parameters [ i ].type ];

		if ( i == 0 ) {

			if ( kind.name != "lathe::desk" || !kind.is_reference || kind.is_const )
				fail ( made.name, " is a builder, so its first parameter is lathe::desk& at" );

			continue;

		}

		int32_t type = kind.is_reference && kind.is_const ? model_find_type ( out, kind.name, one.space ) : MODEL_NONE;

		if ( type == MODEL_NONE || out.types [ type ].role != model_role::COMPONENT )
			fail ( one.parameters [ i ].name.empty ( ) ? made.name : one.parameters [ i ].name, " is not a component to build from; a builder takes components as const references, such as const fence& what" );
		else
			made.parts.push ( type );

	}

	if ( one.parameters.count ( ) < 2 )
		fail ( made.name, " is a builder, so it takes lathe::desk& at and the component it builds from, such as const fence& what" );

	for ( const model_errand& other : out.errands )
		if ( other.function == made.function )
			fail ( made.name, " is an action or a builder twice; two of them cannot share a name" );

	out.errands.push ( stock::move ( made ) );

}

void code::model_read_trial ( const declaration& one, const declared_attribute& marked, const declared_unit& unit, model& out, problems& report ) {

	model_trial made;
	stock::writer full;

	auto fail = [ & ] ( const stock::text& first, const char* what ) {

		report.add ( problem_level::ERROR, one.file.get ( ), marked.line, marked.column, stock::writer ( ).add ( first ).add ( what ) );

	};

	full.add ( "::" );

	if ( !one.space.empty ( ) )
		full.add ( one.space ).add ( "::" );

	made.name = one.name;
	made.space = one.space;
	made.function = full.add ( one.name ).take ( );
	made.file = one.file;
	made.line = marked.line;

	for ( const declared_argument& argument : marked.arguments ) {

		bool worded = argument.values.count ( ) == 1;

		if ( argument.values.empty ( ) && made.title.empty ( ) && argument.name != "scene" && argument.name != "most" )
			made.title = argument.name;
		else if ( argument.name == "scene" && worded && argument.values [ 0 ].ends ( ".scene" ) )
			made.scene = argument.values [ 0 ];
		else if ( argument.name == "most" && worded && model_number ( argument.values [ 0 ], made.most ) && made.most > 0.0 )
			continue;
		else
			fail ( argument.name, " is not a part of a test; it takes its title, the scene it starts in, as in scene ( \"scenes/shop.scene\" ), and the seconds of game time it may take, as in most ( 120 )" );

	}

	if ( made.title.empty ( ) )
		fail ( made.name, " needs the title people see, as in lathe::test ( \"A dropped crate lands\" )" );

	bool handed = one.parameters.count ( ) == 1;

	if ( handed ) {

		const type_ref& first = unit.types [ one.parameters [ 0 ].type ];

		handed = first.name == "lathe::trial" && first.is_reference && !first.is_const;

	}

	if ( !handed )
		fail ( made.name, " is a test, so it takes lathe::trial& at and nothing else" );

	for ( const model_trial& other : out.trials )
		if ( other.function == made.function )
			fail ( made.name, " is a test twice; two tests cannot share a name" );

	out.trials.push ( stock::move ( made ) );

}

void code::model_read_importer ( const declaration& one,const declared_attribute& marked, const declared_unit& unit, model& out, problems& report ) {

	const char* kinds [ ] = { "picture", "model", "sound", "data" };
	model_importer made;
	stock::writer full;
	double version = 0.0;

	auto fail = [ & ] ( const stock::text& first, const char* what ) {

		report.add ( problem_level::ERROR, one.file.get ( ), marked.line, marked.column, stock::writer ( ).add ( first ).add ( what ) );

	};

	full.add ( "::" );

	if ( !one.space.empty ( ) )
		full.add ( one.space ).add ( "::" );

	made.name = one.name;
	made.space = one.space;
	made.function = full.add ( one.name ).take ( );

	for ( const declared_argument& argument : marked.arguments ) {

		bool kind = false;

		for ( const char* known : kinds )
			kind = kind || argument.name == known;

		if ( argument.name == "version" ) {

			if ( argument.values.count ( ) != 1 || !model_number ( argument.values [ 0 ], version ) || version < 0.0 || version > 4294967295.0 || static_cast < double > ( static_cast < uint32_t > ( version ) ) != version )
				fail ( made.name, " takes a whole number as its version, as in version ( 2 )" );
			else
				made.version = argument.values [ 0 ];

			continue;

		}

		if ( kind && made.kind.empty ( ) ) {

			made.kind = argument.name;

			continue;

		}

		if ( content::links_reserved ( argument.name ) || argument.name.find ( "." ) >= 0 || argument.name.find ( "\"" ) >= 0 || argument.name.find ( "\\" ) >= 0 || argument.name.find ( " " ) >= 0 )
			fail ( argument.name, " cannot be the ending of an importer; give one the engine does not read itself, without its dot, as in \"hut\"" );
		else if ( made.endings.find ( argument.name ) < 0 )
			made.endings.push ( argument.name );

	}

	bool shaped = one.parameters.count ( ) == 2;

	for ( int32_t i = 0; shaped && i < 2; i++ ) {

		const type_ref& given = unit.types [ one.parameters [ i ].type ];

		shaped = given.is_reference && given.is_const == ( i == 0 ) && given.name == ( i == 0 ? "lathe::import_source" : "lathe::import_result" );

	}

	if ( !shaped )
		fail ( made.name, " is an importer, so it takes const lathe::import_source& from, lathe::import_result& into" );

	if ( made.kind.empty ( ) || made.endings.empty ( ) )
		fail ( made.name, " needs what it makes and the ending it reads, as in lathe::importer ( model, \"hut\" ); it can make a picture, a model, a sound or data" );

	for ( const model_importer& other : out.importers )
		for ( const stock::text& ending : made.endings )
			if ( other.endings.find ( ending ) >= 0 )
				fail ( made.name, stock::writer ( ).add ( " reads ." ).add ( ending ).add ( ", and so does " ).add ( other.name ).get ( ) );

	out.importers.push ( stock::move ( made ) );

}

void code::model_read_upgrade ( const declaration& one, const declared_attribute& marked, const declared_unit& unit, model& out, problems& report ) {

	bool shaped = one.parameters.count ( ) == 2 && marked.arguments.empty ( );
	int32_t type = MODEL_NONE;

	auto fail = [ & ] ( const char* what ) {

		report.add ( problem_level::ERROR, one.file.get ( ), marked.line, marked.column, stock::writer ( ).add ( one.name ).add ( what ) );

	};

	for ( int32_t i = 0; shaped && i < 2; i++ ) {

		const type_ref& given = unit.types [ one.parameters [ i ].type ];

		shaped = given.is_reference && given.is_const == ( i == 0 ) && ( i == 1 || given.name == "lathe::older" );
		type = i == 1 && shaped ? model_find_type ( out, given.name, one.space ) : MODEL_NONE;

	}

	if ( type == MODEL_NONE || out.types [ type ].builtin || out.types [ type ].role == model_role::TAG ) {

		fail ( " is an upgrade, so it takes what was saved and one of the game's own types, as in void mend ( const lathe::older& from, enemy& now )" );

		return;

	}

	model_type& of = out.types [ type ];

	if ( of.version < 2 )
		fail ( " upgrades a type that has no version yet; mark the type lathe::version ( 2 )" );
	else if ( !of.upgrade.empty ( ) )
		fail ( stock::writer ( ).add ( " upgrades " ).add ( of.name ).add ( ", and so does " ).add ( of.upgrade_name ).take ( ).get ( ) );

	stock::writer full;

	full.add ( "::" );

	if ( !one.space.empty ( ) )
		full.add ( one.space ).add ( "::" );

	of.upgrade = full.add ( one.name ).take ( );
	of.upgrade_name = one.name;
	of.upgrade_space = one.space;

}

bool code::model_holds_links ( const model& in, int32_t type ) {

	for ( const model_field& field : in.types [ type ].fields )
		if ( field.kind == model_kind::ENTITY || field.kind == model_kind::TEXT || field.kind == model_kind::BUFFER || ( field.kind == model_kind::RECORD && field.record != MODEL_NONE && model_holds_links ( in, field.record ) ) )
			return true;

	return false;

}

bool code::model_holds_stored ( const model& in, int32_t type ) {

	for ( const model_field& field : in.types [ type ].fields )
		if ( field.kind == model_kind::TEXT || field.kind == model_kind::BUFFER || ( field.kind == model_kind::RECORD && field.record != MODEL_NONE && model_holds_stored ( in, field.record ) ) )
			return true;

	return false;

}

bool code::model_outside ( parameter_kind which ) {

	return which == parameter_kind::SOUNDS || which == parameter_kind::ONLINE || which == parameter_kind::CONTROLS || which == parameter_kind::SEATS || which == parameter_kind::WEB || which == parameter_kind::SAVES || which == parameter_kind::CHOICES || which == parameter_kind::PHOTOS || which == parameter_kind::REPLAY || which == parameter_kind::UI;

}

bool code::model_takes ( const model_system& of, bool ( *kind ) ( parameter_kind which ) ) {

	for ( const model_parameter& given : of.parameters )
		if ( kind ( given.kind ) )
			return true;

	return false;

}

bool code::model_keeps ( const model_system& of ) {

	bool kept = false;
	bool commands = false;

	for ( const model_parameter& given : of.parameters ) {

		kept = kept || given.kind == parameter_kind::KEPT;
		commands = commands || given.kind == parameter_kind::COMMANDS;

	}

	return kept && commands;

}

bool code::model_moves ( const model_system& of, const model_parameter& seen ) {

	for ( const model_parameter& given : of.parameters )
		for ( const model_term& term : given.terms )
			for ( const model_term& read : seen.terms )
				if ( term.write && term.type == read.type )
					return true;

	return false;

}

bool code::model_splits ( const model& in, const model_system& of, stock::writer& why ) {

	const model_parameter* first = nullptr;

	if ( of.when == model_phase::DRAW ) {

		why.add ( " draws in order, so it cannot be split across cores" );

		return false;

	}

	for ( const model_parameter& given : of.parameters ) {

		bool ordered = model_outside ( given.kind );

		if ( ordered || given.kind == parameter_kind::RESOURCE_WRITE ) {

			why.add ( " is split across cores, so it cannot " ).add ( ordered ? "use " : "write " ).add ( ordered ? given.type_text : in.types [ given.type ].name );

			return false;

		}

		if ( given.kind == parameter_kind::FAMILY && model_moves ( of, given ) ) {

			why.add ( " is split across cores and moves things, so it cannot use lathe::family, which reads where they are" );

			return false;

		}

		if ( given.kind == parameter_kind::QUERY && !first )
			first = &given;

	}

	if ( !first ) {

		why.add ( " has no query to split across cores" );

		return false;

	}

	for ( const model_parameter& given : of.parameters ) {

		if ( &given == first )
			continue;

		for ( const model_term& term : given.terms ) {

			if ( given.kind == parameter_kind::QUERY && term.write ) {

				why.add ( " is split by its first query, so the others only read, but one writes " ).add ( in.types [ term.type ].name );

				return false;

			}

			for ( const model_term& own : first->terms ) {

				if ( own.type != term.type || !own.write )
					continue;

				why.add ( " is split across cores, so what it writes cannot be read from other entities: " ).add ( in.types [ term.type ].name );

				return false;

			}

		}

	}

	return true;

}

void code::model_builtins ( model& into ) {
	stock::list < int32_t > placed;

	for ( int32_t t = 0; t < world::listing_count; t++ ) {

		const world::type_row& row = world::listing_rows [ t ];

		placed.push ( row.options.inner ? MODEL_NONE : into.types.count ( ) );

		if ( row.options.inner )
			continue;

		model_type made;

		made.name = stock::writer ( ).add ( "lathe::" ).add ( row.name ).take ( );
		made.register_name = stock::text ( row.name );
		made.role = static_cast < model_role > ( row.options.role );
		made.frame = row.options.clock == world::type_clock::FRAME;
		made.replicated = row.options.replicated;
		made.builtin = true;

		for ( int32_t f = 0; f < row.count; f++ ) {

			const world::field_row& listed = row.fields [ f ];

			if ( listed.options.spare )
				continue;

			model_field field;

			field.name = stock::text ( listed.name );
			field.kind = static_cast < model_kind > ( listed.shape.kind );
			field.count = listed.shape.count;

			for ( int32_t v = 0; listed.shape.record && v < t; v++ )
				if ( world::listing_rows [ v ].slot == listed.shape.record )
					field.record = placed [ v ];

			for ( int32_t earlier = 0; earlier < t && listed.shape.record; earlier++ )
				if ( listed.shape.record == world::listing_rows [ earlier ].slot )
					field.record = model_find_type ( into, stock::writer ( ).add ( "lathe::" ).add ( world::listing_rows [ earlier ].name ).take ( ), stock::text ( ) );

			made.fields.push ( stock::move ( field ) );

		}

		into.types.push ( stock::move ( made ) );

	}

}

bool code::model_plain ( const model& in, const stock::text& name, const stock::text& space, model_field& out, stock::text& words ) {

	words = name;

	if ( model_scalar ( name, out.kind ) )
		return true;

	if ( name == "lathe::entity" || name == "lathe::asset" ) {

		out.kind = name == "lathe::entity" ? model_kind::ENTITY : model_kind::ASSET;

		return true;

	}

	int32_t record = model_find_type ( in, name, space );

	if ( record == MODEL_NONE || in.types [ record ].role == model_role::TAG )
		return false;

	out.kind = model_kind::RECORD;
	out.record = record;
	words = stock::writer ( ).add ( "::" ).add ( in.types [ record ].name ).take ( );

	return true;

}

bool code::model_keys ( model_kind kind ) {

	switch ( kind ) {

		case model_kind::INT8:
		case model_kind::INT16:
		case model_kind::INT32:
		case model_kind::INT64:
		case model_kind::UINT8:
		case model_kind::UINT16:
		case model_kind::UINT32:
		case model_kind::UINT64:
		case model_kind::ENUM:
		case model_kind::ENTITY:
		case model_kind::ASSET: return true;
		default: return false;

	}

}

int32_t code::model_entry_type ( model& in, const model_field* sides, const stock::text* words ) {

	stock::text name = stock::writer ( ).add ( "lathe::map_entry < " ).add ( words [ 0 ] ).add ( ", " ).add ( words [ 1 ] ).add ( " >" ).take ( );
	model_type made;

	for ( int32_t i = 0; i < in.types.count ( ); i++ )
		if ( in.types [ i ].name == name )
			return i;

	made.name = name;

	stock::text said [ 2 ];

	for ( int32_t i = 0; i < 2; i++ )
		said [ i ] = words [ i ].find ( "::" ) == 0 ? words [ i ].part ( 2, words [ i ].size ( ) - 2 ) : words [ i ];

	made.register_name = stock::writer ( ).add ( said [ 0 ] ).add ( " to " ).add ( said [ 1 ] ).take ( );
	made.role = model_role::VALUE;
	made.fields.push ( sides [ 0 ] );
	made.fields.push ( sides [ 1 ] );
	in.types.push ( stock::move ( made ) );

	return in.types.count ( ) - 1;

}

int32_t code::model_told_type ( model& in, int32_t of, model_told told, const stock::text& system ) {

	bool lost = told == model_told::LOST;
	stock::text name = stock::writer ( ).add ( lost ? "lost " : "gained " ).add ( in.types [ of ].register_name ).add ( " for " ).add ( system ).take ( );
	model_type made;
	model_field who;

	for ( int32_t i = 0; i < in.types.count ( ); i++ )
		if ( in.types [ i ].register_name == name )
			return i;

	made.name = stock::writer ( ).add ( lost ? "lathe::lost_event < ::" : "lathe::gained_event < ::" ).add ( in.types [ of ].name ).add ( " >" ).take ( );
	made.register_name = name;
	made.role = model_role::EVENT;
	made.told = told;
	made.of = of;
	who.name = stock::text ( "who" );
	who.kind = model_kind::ENTITY;
	made.fields.push ( stock::move ( who ) );

	if ( lost && in.types [ of ].role != model_role::TAG ) {

		model_field was;

		was.name = stock::text ( "was" );
		was.kind = model_kind::RECORD;
		was.record = of;
		made.fields.push ( stock::move ( was ) );

	}

	in.types.push ( stock::move ( made ) );

	return in.types.count ( ) - 1;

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

int32_t code::model_find_text ( const stock::list < stock::text >& in, const stock::text& name, const stock::text& space ) {

	stock::writer qualified;

	qualified.add ( space ).add ( "::" ).add ( name );

	for ( int32_t i = in.count ( ) - 1; i >= 0; i-- )
		if ( in [ i ] == name || in [ i ] == qualified.get ( ) )
			return i;

	return -1;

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

	const char* names [ 8 ] = { "input", "before_tick", "tick", "after_tick", "frame", "draw", "before_swap", "after_swap" };

	for ( int32_t i = 0; i < 8; i++ ) {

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

bool code::model_has_whole ( const model_type& type, const char* name ) {

	for ( const model_field& field : type.fields )
		if ( field.name == name && field.kind == model_kind::INT32 && field.count == 1 )
			return true;

	return false;

}