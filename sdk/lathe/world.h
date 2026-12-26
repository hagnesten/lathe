#pragma once

#include "basics.h"
#include "input.h"
#include "assets.h"
#include "graphics.h"
#include "registry.h"
#include "engine.h"
#include "math.h"

namespace lathe {

	template < typename type >
	int32_t id_of ( );

	template < typename type >
	struct bare_of {

		typedef type kind;

	};

	template < typename type >
	struct bare_of < type& > {

		typedef type kind;

	};

	template < typename type >
	struct bare_of < const type > {

		typedef type kind;

	};

	template < typename type >
	struct bare_of < const type& > {

		typedef type kind;

	};

	template < size_t index, typename first, typename... rest >
	struct pick {

		typedef typename pick < index - 1, rest... >::kind kind;

	};

	template < typename first, typename... rest >
	struct pick < 0, first, rest... > {

		typedef first kind;

	};

	template < typename type >
	struct is_entity {

		enum : bool { value = false };

	};

	template < >
	struct is_entity < entity > {

		enum : bool { value = true };

	};

	template < typename... parts >
	struct row {

		void* places [ sizeof... ( parts ) ] = { };

		template < size_t index >
		typename pick < index, parts... >::kind get ( ) const {

			return *static_cast < typename bare_of < typename pick < index, parts... >::kind >::kind* > ( places [ index ] );

		}

	};

	template < typename... parts >
	row < parts... > row_at ( const chunk_view& view, int32_t place ) {

		const size_t sizes [ sizeof... ( parts ) ] = { sizeof ( typename bare_of < parts >::kind )... };
		const bool entities [ sizeof... ( parts ) ] = { is_entity < typename bare_of < parts >::kind >::value... };
		row < parts... > made;
		size_t term = 0;

		for ( size_t i = 0; i < sizeof... ( parts ); i++ ) {

			if ( entities [ i ] )
				made.places [ i ] = const_cast < entity* > ( view.ids + place );
			else
				made.places [ i ] = static_cast < char* > ( view.arrays [ term++ ] ) + sizes [ i ] * static_cast < size_t > ( place );

		}

		return made;

	}

	template < typename... parts >
	struct query {

		context* at = nullptr;
		int32_t index = 0;

		struct match {

			row < parts... > found;
			bool there = false;

			explicit operator bool ( ) const {

				return there;

			}

			row < parts... > operator * ( ) const {

				return found;

			}

		};

		match find ( entity which ) const {

			chunk_view view;
			match out;
			int32_t place = at->calls->chunk_find ( at, index, which, &view );

			if ( place < 0 )
				return out;

			out.found = row_at < parts... > ( view, place );
			out.there = true;

			return out;

		}

		struct iterator {

			context* at = nullptr;
			int32_t index = 0;
			int32_t walk [ 3 ] = { };
			chunk_view view;
			int32_t place = 0;
			bool done = true;

			void fetch ( ) {

				while ( true ) {

					if ( !at || !at->calls->chunk_next ( at, index, walk, &view ) ) {

						done = true;

						return;

					}

					if ( view.count > 0 ) {

						place = 0;
						done = false;

						return;

					}

				}

			}

			row < parts... > operator * ( ) const {

				return row_at < parts... > ( view, place );

			}

			entity id ( ) const {

				return view.ids [ place ];

			}

			iterator& operator ++ ( ) {

				if ( ++place >= view.count )
					fetch ( );

				return *this;

			}

			bool operator != ( const iterator& other ) const {

				return done != other.done;

			}

		};

		iterator begin ( ) const {

			iterator first;

			first.at = at;
			first.index = index;
			first.fetch ( );

			return first;

		}

		iterator end ( ) const {

			return iterator ( );

		}

	};

	template < typename type >
	struct contents {

		const type* values = nullptr;
		int32_t count = 0;

		const type* begin ( ) const {

			return values;

		}

		const type* end ( ) const {

			return values + count;

		}

		const type& operator [ ] ( int32_t index ) const {

			return values [ index ];

		}

	};

	struct commands {

		context* at = nullptr;

		template < typename... types >
		entity create ( ) const {

			const int32_t ids [ sizeof... ( types ) + 1 ] = { id_of < types > ( )..., -1 };

			return at->calls->create ( at, ids, static_cast < int32_t > ( sizeof... ( types ) ) );

		}

		entity place ( const char* pattern ) const {

			const pattern_spot spot;

			return at->calls->place ( at, pattern, &spot );

		}

		entity place ( const char* pattern, vector3d where ) const {

			pattern_spot spot;

			spot.stand = pattern_stand::AT;
			spot.at = where;

			return at->calls->place ( at, pattern, &spot );

		}

		entity place ( const char* pattern, vector3d where, quaternion turned ) const {

			pattern_spot spot;

			spot.stand = pattern_stand::AT_TURNED;
			spot.at = where;
			spot.turned = turned;

			return at->calls->place ( at, pattern, &spot );

		}

		entity place ( const char* pattern, vector2d where, float angle = 0.0f ) const {

			pattern_spot spot;

			spot.stand = pattern_stand::FLAT;
			spot.at.x = where.x;
			spot.at.y = where.y;
			spot.angle = angle;

			return at->calls->place ( at, pattern, &spot );

		}

		bool open_scene ( const char* scene ) const {

			return at->calls->open_scene ( at, scene );

		}

		bool add_scene ( const char* scene, int32_t a_tick = 200 ) const {

			return at->calls->scene_ask ( at, scene_act::ADD, scene, a_tick, nullptr );

		}

		bool drop_scene ( const char* scene ) const {

			return at->calls->scene_ask ( at, scene_act::DROP, scene, 0, nullptr );

		}

		scene_state look_scene ( const char* scene ) const {

			scene_state state = scene_state::SHUT;

			at->calls->scene_ask ( at, scene_act::LOOK, scene, 0, &state );

			return state;

		}

		void destroy ( entity which ) const {

			at->calls->destroy ( at, which );

		}

		template < typename type >
		void add ( entity which, const type& value = type ( ) ) const {

			at->calls->add ( at, which, id_of < type > ( ), &value, static_cast < int32_t > ( sizeof ( type ) ) );

		}

		template < typename type >
		void remove ( entity which ) const {

			at->calls->remove ( at, which, id_of < type > ( ) );

		}

		template < typename type >
		void set ( entity which, const type& value ) const {

			at->calls->set ( at, which, id_of < type > ( ), &value, static_cast < int32_t > ( sizeof ( type ) ) );

		}

		void attach ( entity child, entity parent, bool stay = true ) const {

			at->calls->attach ( at, child, parent, stay );

		}

		void detach ( entity child, bool stay = true ) const {

			at->calls->attach ( at, child, entity ( ), stay );

		}

		void tag ( entity which, const char* name ) const {

			int32_t found = at->calls->tag_find ( at, name );

			if ( found >= 0 )
				at->calls->add ( at, which, found, nullptr, 0 );

		}

		void untag ( entity which, const char* name ) const {

			int32_t found = at->calls->tag_find ( at, name );

			if ( found >= 0 )
				at->calls->remove ( at, which, found );

		}

		void turn_off ( entity which ) const {

			at->calls->turn ( at, which, false );

		}

		void turn_on ( entity which ) const {

			at->calls->turn ( at, which, true );

		}

		template < typename type, typename part >
		void fill ( entity which, const type& of, const buffer < part >& list, const part* values, int32_t count ) const {

			int64_t offset = reinterpret_cast < const char* > ( &list ) - reinterpret_cast < const char* > ( &of );

			at->calls->fill ( at, which, id_of < type > ( ), static_cast < int32_t > ( offset ), values, count * static_cast < int32_t > ( sizeof ( part ) ) );

		}

		template < typename part >
		contents < part > read ( const buffer < part >& list ) const {

			contents < part > out;
			int32_t size = 0;

			out.values = static_cast < const part* > ( at->calls->filled ( at, list.slot, list.generation, &size ) );
			out.count = size / static_cast < int32_t > ( sizeof ( part ) );

			return out;

		}

	};

	template < typename type >
	struct events {

		context* at = nullptr;

		const type* begin ( ) const {

			int32_t count = 0;

			return static_cast < const type* > ( at->calls->events ( at, id_of < type > ( ), &count ) );

		}

		const type* end ( ) const {

			int32_t count = 0;
			const type* first = static_cast < const type* > ( at->calls->events ( at, id_of < type > ( ), &count ) );

			return first ? first + count : first;

		}

	};

	template < typename type >
	struct gained_event {

		entity who;

	};

	template < typename type >
	struct lost_event {

		entity who;
		type was;

	};

	template < typename type >
	struct gained {

		context* at = nullptr;
		int32_t queue = -1;

		const gained_event < type >* begin ( ) const {

			int32_t count = 0;

			return static_cast < const gained_event < type >* > ( at->calls->events ( at, queue, &count ) );

		}

		const gained_event < type >* end ( ) const {

			int32_t count = 0;
			const gained_event < type >* first = static_cast < const gained_event < type >* > ( at->calls->events ( at, queue, &count ) );

			return first ? first + count : first;

		}

	};

	template < typename type >
	struct lost {

		context* at = nullptr;
		int32_t queue = -1;

		const lost_event < type >* begin ( ) const {

			int32_t count = 0;

			return static_cast < const lost_event < type >* > ( at->calls->events ( at, queue, &count ) );

		}

		const lost_event < type >* end ( ) const {

			int32_t count = 0;
			const lost_event < type >* first = static_cast < const lost_event < type >* > ( at->calls->events ( at, queue, &count ) );

			return first ? first + count : first;

		}

	};

	template < typename type >
	struct rows {

		context* at = nullptr;

		int32_t count ( ) const {

			int32_t found = 0;

			at->calls->rows_look ( at, id_of < type > ( ), &found );

			return found;

		}

		const type* begin ( ) const {

			int32_t found = 0;

			return static_cast < const type* > ( at->calls->rows_look ( at, id_of < type > ( ), &found ) );

		}

		const type* end ( ) const {

			int32_t found = 0;
			const type* first = static_cast < const type* > ( at->calls->rows_look ( at, id_of < type > ( ), &found ) );

			return first ? first + found : first;

		}

		const type* find ( const char* key ) const {

			int32_t index = at->calls->rows_find ( at, id_of < type > ( ), key );

			return index >= 0 ? begin ( ) + index : nullptr;

		}

		const type* find ( asset file ) const {

			int32_t index = at->calls->rows_held ( at, id_of < type > ( ), file.key );

			return index >= 0 ? begin ( ) + index : nullptr;

		}

		const char* key ( const type* one ) const {

			const type* first = begin ( );

			return at->calls->rows_key ( at, id_of < type > ( ), one && first ? static_cast < int32_t > ( one - first ) : -1 );

		}

	};

	struct table_row {

		context* at = nullptr;
		int32_t kind = -1;
		int32_t index = -1;
		const char* table = "";

		explicit operator bool ( ) const {

			return index >= 0;

		}

		const char* key ( ) const {

			return index >= 0 ? at->calls->rows_key ( at, kind, index ) : "";

		}

		template < typename type >
		const type* as ( ) const {

			int32_t found = 0;

			if ( index < 0 || kind != id_of < type > ( ) )
				return nullptr;

			const type* first = static_cast < const type* > ( at->calls->rows_look ( at, kind, &found ) );

			return first && index < found ? first + index : nullptr;

		}

		bool has ( const char* field ) const {

			row_value found;

			return index >= 0 && at->calls->rows_read ( at, kind, index, field, &found );

		}

		double number ( const char* field, double fallback = 0.0 ) const {

			row_value found;

			return index >= 0 && at->calls->rows_read ( at, kind, index, field, &found ) ? found.number : fallback;

		}

		const char* words ( const char* field, const char* fallback = "" ) const {

			row_value found;

			return index >= 0 && at->calls->rows_read ( at, kind, index, field, &found ) ? found.words : fallback;

		}

		asset file ( const char* field ) const {

			row_value found;

			return index >= 0 && at->calls->rows_read ( at, kind, index, field, &found ) ? found.file : asset ( );

		}

	};

	struct tables {

		context* at = nullptr;

		table_row find ( uint32_t key ) const {

			table_row out;

			out.at = at;

			if ( key != 0 && at->calls->rows_any )
				out.index = at->calls->rows_any ( at, key, &out.kind, &out.table );

			return out;

		}

		table_row find ( const char* key ) const {

			return find ( key && key [ 0 ] ? event_key ( key ) : 0u );

		}

	};

	template < typename type >
	struct emit {

		context* at = nullptr;

		void operator ( ) ( const type& value ) const {

			at->calls->emit ( at, id_of < type > ( ), &value, static_cast < int32_t > ( sizeof ( type ) ) );

		}

		void after ( double seconds, const type& value, entity who = entity ( ) ) const {

			at->calls->emit_after ( at, id_of < type > ( ), &value, static_cast < int32_t > ( sizeof ( type ) ), seconds, who );

		}

		void forget ( entity who = entity ( ) ) const {

			at->calls->emit_forget ( at, id_of < type > ( ), who );

		}

	};

	template < typename type >
	type& resource ( context& at, bool write ) {

		return *static_cast < type* > ( at.calls->resource ( &at, id_of < type > ( ), write ) );

	}

}

namespace std {

	template < typename type >
	struct tuple_size;

	template < size_t index, typename type >
	struct tuple_element;

	template < typename... parts >
	struct tuple_size < lathe::row < parts... > > {

		enum : size_t { value = sizeof... ( parts ) };

	};

	template < size_t index, typename... parts >
	struct tuple_element < index, lathe::row < parts... > > {

		typedef typename lathe::pick < index, parts... >::kind type;

	};

}