#include "os/network/trusted/trusted.h"
#include "stock/codecs/base64/base64.h"
#include "stock/strings/writer/writer.h"
#include "os/files/files/files.h"
#include "os/process/library/library.h"
#include "os/windows/crypto/crypto.h"

#if defined ( _WIN32 )

bool os::trusted_for ( const trusted_piece* chain, int32_t count, stock::list < uint8_t >& letters ) {

	void* library = library_open ( "crypt32.dll" );

	if ( !library || count <= 0 )
		return false;

	win32_store_open store_open = reinterpret_cast < win32_store_open > ( library_find ( library, "CertOpenStore" ) );
	win32_store_add store_add = reinterpret_cast < win32_store_add > ( library_find ( library, "CertAddEncodedCertificateToStore" ) );
	win32_store_close store_close = reinterpret_cast < win32_store_close > ( library_find ( library, "CertCloseStore" ) );
	win32_certificate_free certificate_free = reinterpret_cast < win32_certificate_free > ( library_find ( library, "CertFreeCertificateContext" ) );
	win32_chain_get chain_get = reinterpret_cast < win32_chain_get > ( library_find ( library, "CertGetCertificateChain" ) );
	win32_chain_free chain_free = reinterpret_cast < win32_chain_free > ( library_find ( library, "CertFreeCertificateChain" ) );
	void* store = store_open && store_add && store_close && certificate_free && chain_get && chain_free ? store_open ( WIN32_STORE_IN_MEMORY, 0, 0, 0, nullptr ) : nullptr;

	if ( !store )
		return false;

	const char* for_servers = "1.3.6.1.5.5.7.3.1";
	const win32_certificate* leaf = nullptr;
	const win32_chain* found = nullptr;
	win32_chain_wish wish = { sizeof ( win32_chain_wish ), { WIN32_USAGE_ANY_OF, { 1, &for_servers } } };
	bool trusted = false;

	for ( int32_t i = 0; i < count; i++ )
		store_add ( store, WIN32_X509, chain [ i ].bytes, static_cast < uint32_t > ( chain [ i ].size ), WIN32_STORE_ALWAYS, i == 0 ? &leaf : nullptr );

	if ( leaf && chain_get ( nullptr, leaf, nullptr, store, &wish, WIN32_CHAIN_FETCH_NOTHING, nullptr, &found ) != 0 ) {

		if ( found->errors == 0 && found->count > 0 && found->lines [ 0 ]->count > 0 ) {

			const win32_certificate& top = *found->lines [ 0 ]->pieces [ found->lines [ 0 ]->count - 1 ]->certificate;
			stock::writer page;

			page.add ( "-----BEGIN CERTIFICATE-----\n" ).add ( stock::base64_write ( top.bytes, top.size ) ).add ( "\n-----END CERTIFICATE-----\n" );
			letters.add ( reinterpret_cast < const uint8_t* > ( page.get ( ) ), page.size ( ) );
			trusted = true;

		}

		chain_free ( found );

	}

	if ( leaf )
		certificate_free ( leaf );

	store_close ( store, 0 );

	return trusted;

}

#elif defined ( __linux__ )

bool os::trusted_for ( const trusted_piece*, int32_t, stock::list < uint8_t >& letters ) {

	const char* known [ 5 ] = { "/etc/ssl/certs/ca-certificates.crt", "/etc/pki/tls/certs/ca-bundle.crt", "/etc/ssl/ca-bundle.pem", "/etc/pki/ca-trust/extracted/pem/tls-ca-bundle.pem", "/etc/ssl/cert.pem" };

	for ( const char* path : known )
		if ( file_load ( stock::text ( path ), letters ) == file_error::NONE && !letters.empty ( ) )
			return true;

	return false;

}

#endif