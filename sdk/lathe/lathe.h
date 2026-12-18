#pragma once

typedef __INT8_TYPE__ int8_t;
typedef __INT16_TYPE__ int16_t;
typedef __INT32_TYPE__ int32_t;
typedef __INT64_TYPE__ int64_t;
typedef __UINT8_TYPE__ uint8_t;
typedef __UINT16_TYPE__ uint16_t;
typedef __UINT32_TYPE__ uint32_t;
typedef __UINT64_TYPE__ uint64_t;
typedef __SIZE_TYPE__ size_t;

#define LATHE_SDK_VERSION 1u
#define LATHE_QUERY_TERMS 16

namespace lathe {

	enum class field_kind : uint8_t {

		BOOLEAN,
		INT8,
		INT16,
		INT32,
		INT64,
		UINT8,
		UINT16,
		UINT32,
		UINT64,
		FLOAT32,
		FLOAT64,
		ENTITY,
		TEXT,
		BUFFER,
		ASSET,
		ENUM,
		RECORD

	};

	enum class type_role : uint8_t {

		COMPONENT,
		TAG,
		RESOURCE,
		EVENT,
		VALUE

	};

	enum class type_clock : uint8_t {

		TICK,
		FRAME

	};

	enum class phase : uint8_t {

		INPUT,
		BEFORE_TICK,
		TICK,
		AFTER_TICK,
		FRAME,
		DRAW

	};

	enum class access : uint8_t {

		READ,
		WRITE,
		WITH,
		WITHOUT,
		CHANGED

	};

	struct entity {

		uint32_t index = 0;
		uint32_t generation = 0;

		bool valid ( ) const {

			return generation != 0;

		}

		bool operator == ( const entity& other ) const {

			return index == other.index && generation == other.generation;

		}

	};

	struct vector2 {

		float x = 0.0f;
		float y = 0.0f;

	};

	struct vector3 {

		float x = 0.0f;
		float y = 0.0f;
		float z = 0.0f;

	};

	struct vector4 {

		float x = 0.0f;
		float y = 0.0f;
		float z = 0.0f;
		float w = 0.0f;

	};

	struct quaternion {

		float x = 0.0f;
		float y = 0.0f;
		float z = 0.0f;
		float w = 1.0f;

	};

	struct vector2d {

		double x = 0.0;
		double y = 0.0;

	};

	struct vector3d {

		double x = 0.0;
		double y = 0.0;
		double z = 0.0;

	};

	struct position {

		vector3d value;

	};

	struct rotation {

		quaternion value;

	};

	struct scale {

		vector3 value = { 1.0f, 1.0f, 1.0f };

	};

	struct position_2d {

		vector2d value;

	};

	struct rotation_2d {

		float angle = 0.0f;

	};

	struct scale_2d {

		vector2 value = { 1.0f, 1.0f };

	};

	struct tick {

		double step = 0.0;
		int64_t number = 0;

	};

	struct input {

		vector2 move;
		vector2 look;
		uint32_t buttons = 0;
		uint32_t pressed = 0;

	};

	struct text {

		uint32_t slot = 0;
		uint32_t generation = 0;

	};

	template < typename type >
	struct buffer {

		uint32_t slot = 0;
		uint32_t generation = 0;

	};

	struct chunk_view {

		int32_t count = 0;
		const entity* ids = nullptr;
		void* arrays [ LATHE_QUERY_TERMS ] = { };

	};

	struct engine;

	struct context {

		const engine* calls = nullptr;
		void* self = nullptr;
		uint32_t position = 0;

	};

	struct field_info {

		const char* name = "";
		field_kind kind = field_kind::INT32;
		int32_t offset = 0;
		int32_t count = 1;
		int32_t record = -1;
		const char* was = "";

	};

	struct type_info {

		const char* name = "";
		int32_t size = 0;
		int32_t align = 1;
		type_role role = type_role::COMPONENT;
		type_clock clock = type_clock::TICK;
		bool interpolated = false;
		const field_info* fields = nullptr;
		int32_t field_count = 0;
		const void* defaults = nullptr;

	};

	struct query_info {

		const int32_t* types = nullptr;
		const access* accesses = nullptr;
		int32_t count = 0;

	};

	struct system_info {

		const char* name = "";
		phase when = phase::TICK;
		void ( *run ) ( context& at ) = nullptr;
		const int32_t* reads = nullptr;
		int32_t read_count = 0;
		const int32_t* writes = nullptr;
		int32_t write_count = 0;
		const char* const* before = nullptr;
		int32_t before_count = 0;
		const char* const* after = nullptr;
		int32_t after_count = 0;
		const query_info* queries = nullptr;
		int32_t query_count = 0;

	};

	struct registry {

		const engine* calls = nullptr;
		void* self = nullptr;

	};

	struct engine {

		uint32_t version = LATHE_SDK_VERSION;
		int32_t ( *type_add ) ( registry* into, const type_info* info ) = nullptr;
		int32_t ( *type_find ) ( registry* into, const char* name ) = nullptr;
		int32_t ( *system_add ) ( registry* into, const system_info* info ) = nullptr;
		bool ( *chunk_next ) ( context* at, int32_t query, int32_t* walk, chunk_view* out ) = nullptr;
		void* ( *resource ) ( context* at, int32_t type, bool write ) = nullptr;
		entity ( *create ) ( context* at, const int32_t* types, int32_t count ) = nullptr;
		void ( *destroy ) ( context* at, entity which ) = nullptr;
		void ( *add ) ( context* at, entity which, int32_t type, const void* bytes, int32_t size ) = nullptr;
		void ( *remove ) ( context* at, entity which, int32_t type ) = nullptr;
		void ( *set ) ( context* at, entity which, int32_t type, const void* bytes, int32_t size ) = nullptr;
		void ( *emit ) ( context* at, int32_t type, const void* bytes, int32_t size ) = nullptr;
		const void* ( *events ) ( context* at, int32_t type, int32_t* count ) = nullptr;

	};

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

	template < typename... parts >
	struct row {

		void* places [ sizeof... ( parts ) ] = { };

		template < size_t index >
		typename pick < index, parts... >::kind get ( ) const {

			return *static_cast < typename bare_of < typename pick < index, parts... >::kind >::kind* > ( places [ index ] );

		}

	};

	template < typename... parts >
	struct query {

		context* at = nullptr;
		int32_t index = 0;

		struct iterator {

			context* at = nullptr;
			int32_t index = 0;
			int32_t walk [ 2 ] = { };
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

				const size_t sizes [ sizeof... ( parts ) ] = { sizeof ( typename bare_of < parts >::kind )... };
				row < parts... > made;

				for ( size_t i = 0; i < sizeof... ( parts ); i++ )
					made.places [ i ] = static_cast < char* > ( view.arrays [ i ] ) + sizes [ i ] * static_cast < size_t > ( place );

				return made;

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

	struct commands {

		context* at = nullptr;

		template < typename... types >
		entity create ( ) const {

			const int32_t ids [ sizeof... ( types ) + 1 ] = { id_of < types > ( )..., -1 };

			return at->calls->create ( at, ids, static_cast < int32_t > ( sizeof... ( types ) ) );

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
	struct emit {

		context* at = nullptr;

		void operator ( ) ( const type& value ) const {

			at->calls->emit ( at, id_of < type > ( ), &value, static_cast < int32_t > ( sizeof ( type ) ) );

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

		static constexpr size_t value = sizeof... ( parts );

	};

	template < size_t index, typename... parts >
	struct tuple_element < index, lathe::row < parts... > > {

		typedef typename lathe::pick < index, parts... >::kind type;

	};

}