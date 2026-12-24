#pragma once

#include "basics.h"

namespace lathe {

	enum class import_kind : int32_t {

		PICTURE,
		MODEL,
		SOUND,
		DATA

	};

	struct import_mesh {

		const char* name = "";
		const vector3* points = nullptr;
		const vector3* normals = nullptr;
		const vector2* uvs = nullptr;
		int32_t count = 0;
		const uint32_t* corners = nullptr;
		int32_t corner_count = 0;
		const char* material = "";
		const char* picture = "";
		vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
		vector3 glow;
		float metal = 0.0f;
		float rough = 0.5f;
		bool smooth = false;

	};

	struct import_calls {

		void ( *picture ) ( void* self, int32_t width, int32_t height, const uint8_t* pixels, const float* light ) = nullptr;
		void ( *mesh ) ( void* self, const import_mesh* one ) = nullptr;
		void ( *sound ) ( void* self, int32_t channels, int32_t rate, const float* samples, int64_t frames ) = nullptr;
		void ( *data ) ( void* self, const void* bytes, int64_t size ) = nullptr;
		void ( *fail ) ( void* self, const char* words, int32_t line ) = nullptr;
		int32_t ( *number ) ( const char* letters, int32_t size, double* out ) = nullptr;

	};

	struct import_word {

		char letters [ LATHE_IMPORT_WORD_MOST ] = { };

		const char* get ( ) const {

			return letters;

		}

	};

	struct import_words {

		const import_calls* calls = nullptr;
		const char* at = "";
		const char* end = at;
		int32_t line = 1;
		bool begun = false;

		bool next ( ) {

			while ( begun && at < end && *at != '\n' )
				at++;

			begun = true;

			while ( !done ( ) || at < end ) {

				if ( *at != '\n' )
					return true;

				at++;
				line++;

			}

			return false;

		}

		bool done ( ) {

			while ( at < end && ( *at == ' ' || *at == '\t' || *at == '\r' ) )
				at++;

			return at >= end || *at == '\n';

		}

		bool word ( import_word& out ) {

			int32_t size = 0;

			if ( done ( ) )
				return false;

			bool quoted = *at == '"';

			for ( at += quoted ? 1 : 0; at < end && *at != '\n' && *at != '\r' && ( quoted ? *at != '"' : *at != ' ' && *at != '\t' ); at++ ) {

				if ( size >= LATHE_IMPORT_WORD_MOST - 1 )
					return false;

				out.letters [ size++ ] = *at;

			}

			at += quoted && at < end && *at == '"' ? 1 : 0;
			out.letters [ size ] = 0;

			return true;

		}

		bool is ( const char* wanted ) {

			const char* from = done ( ) ? end : at;

			while ( from < end && *wanted && *from == *wanted ) {

				from++;
				wanted++;

			}

			if ( done ( ) || *wanted || ( from < end && *from != ' ' && *from != '\t' && *from != '\r' && *from != '\n' ) )
				return false;

			at = from;

			return true;

		}

		bool number ( double& out ) {

			done ( );

			const char* until = at;

			while ( until < end && *until != ' ' && *until != '\t' && *until != '\r' && *until != '\n' && *until != ',' )
				until++;

			int32_t size = static_cast < int32_t > ( until - at );

			if ( size < 1 || calls->number ( at, size, &out ) != size )
				return false;

			at = until + ( until < end && *until == ',' ? 1 : 0 );

			return true;

		}

		bool number ( float& out ) {

			double read = 0.0;

			if ( !number ( read ) )
				return false;

			out = static_cast < float > ( read );

			return true;

		}

		bool number ( int32_t& out ) {

			double read = 0.0;

			if ( !number ( read ) || read < -2147483648.0 || read > 2147483647.0 || static_cast < double > ( static_cast < int32_t > ( read ) ) != read )
				return false;

			out = static_cast < int32_t > ( read );

			return true;

		}

		bool number ( vector2& out ) {

			return number ( out.x ) && number ( out.y );

		}

		bool number ( vector3& out ) {

			return number ( out.x ) && number ( out.y ) && number ( out.z );

		}

		bool number ( vector4& out ) {

			return number ( out.x ) && number ( out.y ) && number ( out.z ) && number ( out.w );

		}

	};

	struct import_source {

		const import_calls* calls = nullptr;
		const char* name = "";
		const uint8_t* bytes = nullptr;
		int64_t size = 0;

		import_words words ( ) const {

			import_words made;

			made.calls = calls;
			made.at = reinterpret_cast < const char* > ( bytes );
			made.end = made.at + size;

			return made;

		}

		template < typename type >
		bool read ( int64_t at, type& out ) const {

			int64_t wide = static_cast < int64_t > ( sizeof ( type ) );

			if ( at < 0 || wide > size || at > size - wide )
				return false;

			__builtin_memcpy ( &out, bytes + at, sizeof ( type ) );

			return true;

		}

	};

	struct import_result {

		const import_calls* calls = nullptr;
		void* self = nullptr;

		void picture ( int32_t width, int32_t height, const uint8_t* pixels ) const {

			calls->picture ( self, width, height, pixels, nullptr );

		}

		void picture ( int32_t width, int32_t height, const vector4* light ) const {

			calls->picture ( self, width, height, nullptr, light ? &light->x : nullptr );

		}

		void mesh ( const import_mesh& one ) const {

			calls->mesh ( self, &one );

		}

		void sound ( int32_t channels, int32_t rate, const float* samples, int64_t frames ) const {

			calls->sound ( self, channels, rate, samples, frames );

		}

		void data ( const void* bytes, int64_t size ) const {

			calls->data ( self, bytes, size );

		}

		void fail ( const char* words, int32_t line = 0 ) const {

			calls->fail ( self, words, line );

		}

	};

	struct importer_info {

		const char* ending = "";
		import_kind kind = import_kind::DATA;
		uint64_t stamp = 0;
		void ( *run ) ( const import_source& from, import_result& into ) = nullptr;

	};

}