#ifndef MAIN_CPP
#define MAIN_CPP

#include <src/includes.hpp>

namespace {
    const std::vector<std::string> block_100000 = {
        "8c14f0db3df150123e6f3dbbf30f8b955a8249b62ac1d1ff16284aefa3d06d87",
        "fff2525b8931402dd09222c50775608f75787bd2b87e56995a7bdd30f79702c4",
        "6359f0868171b1d194cbee1af2f16ea598ae8fad666d9b012c8ed2b79a236ec4",
        "e9a66845e05d5abc0ad04ec80f774a7e585c6e8db975962d069a522137b80c1d"
    };

    const std::string expected_display  = "f3e94742aca4b5ef85488dc37c06c3282295ffec960994b2c0d5ac2a25a95766";
    const std::string expected_internal = "6657a9252aacd5c0b2940996ecff952228c3067cc38d4885efb5a4ac4247e9f3";

    int g_pass = 0;
    int g_fail = 0;

    void check( const std::string& name, bool ok, const std::string& detail = std::string( ) )
    {
        if ( ok )
            ++g_pass;
        else
            ++g_fail;

        std::cout << ( ok ? "[ OK ]   " : "[KLAIDA] " ) << std::left << std::setw( 46 ) << name;

        if ( !detail.empty( ) )
            std::cout << detail;

        std::cout << "\n" << std::right;
    }

    bc::hash_digest pair_hash( const bc::hash_digest& left,
                                       const bc::hash_digest& right )
    {
        bc::data_chunk data;
        data.reserve( bc::hash_size * 2 );

        data.insert( data.end( ), left.begin( ), left.end( ) );
        data.insert( data.end( ), right.begin( ), right.end( ) );

        return bc::bitcoin_hash( data );
    }

    bc::hash_digest reference_root( const bc::hash_list& leaves )
    {
        if ( leaves.empty( ) )
            return bc::null_hash;

        if ( leaves.size( ) == 1 )
            return leaves[ 0 ];

        bc::hash_list up;

        for ( size_t i = 0; i < leaves.size( ); i += 2 )
        {
            const bc::hash_digest& left  = leaves[ i ];
            const bc::hash_digest& right = ( i + 1 < leaves.size( ) ) ? leaves[ i + 1 ] : leaves[ i ];

            up.push_back( pair_hash( left, right ) );
        }

        return reference_root( up );
    }

    void run_tests( )
    {
        std::cout << "Merkle testai ( libbitcoin-system v3.8.0 )\n\n";

        const bc::hash_list base = c_merkle::leaves_from_display( block_100000 );

        {
            bc::hash_list one( base.begin( ), base.begin( ) + 1 );

            check( "1 lapas yra pats saknis",
                   c_merkle::create( one ) == base[ 0 ] );
        }

        {
            bc::hash_list two( base.begin( ), base.begin( ) + 2 );

            check( "2 lapai: SHA256d( a || b )",
                   c_merkle::create( two ) == pair_hash( base[ 0 ], base[ 1 ] ) );
        }

        {
            bc::hash_list three( base.begin( ), base.begin( ) + 3 );

            const bc::hash_digest left     = pair_hash( base[ 0 ], base[ 1 ] );
            const bc::hash_digest right    = pair_hash( base[ 2 ], base[ 2 ] );
            const bc::hash_digest expected = pair_hash( left, right );

            check( "3 lapai: neporinis poruojamas su kopija",
                   c_merkle::create( three ) == expected );
        }

        {
            bc::hash_list five = base;
            five.push_back( base[ 0 ] );

            bc::hash_list copy = five;

            check( "5 lapu: sutampa su atskaita",
                   c_merkle::create( five ) == reference_root( copy ) );
        }

        {
            bool threw = false;

            try
            {
                c_merkle::leaves_from_display( { "abcdef" } );
            }
            catch ( const std::invalid_argument& )
            {
                threw = true;
            }

            check( "netinkamas hex ilgis atmetamas", threw );
        }

        {
            bool threw = false;

            try
            {
                c_merkle::leaves_from_display( { std::string( 64, 'z' ) } );
            }
            catch ( const std::invalid_argument& )
            {
                threw = true;
            }

            check( "ne hex simboliai atmetami", threw );
        }

        {
            std::vector<std::string> swapped = block_100000;
            std::swap( swapped[ 0 ], swapped[ 1 ] );

            check( "sukeitus lapu tvarka saknis pasikeicia",
                   c_merkle::root_from_display( swapped ) != c_merkle::root_from_display( block_100000 ) );
        }

        {
            std::vector<std::string> changed = block_100000;
            changed[ 2 ] = block_100000[ 0 ];

            check( "pakeitus lapa saknis pasikeicia",
                   c_merkle::root_from_display( changed ) != c_merkle::root_from_display( block_100000 ) );
        }

        {
            const bc::hash_digest root = c_merkle::root_from_display( block_100000 );

            check( "blokas 100000: vidine tvarka",
                   c_merkle::to_internal( root ) == expected_internal );

            check( "blokas 100000: RPC merkleroot",
                   c_merkle::to_display( root ) == expected_display );
        }

        {
            const std::vector<std::string> regtest_102 = {
                "a30d10fc7f1e4aa6cd53780a16b7547228f60b2f7ed5ca680b9cf7d800186834",
                "7d5dc082354e142a9b761a111cf7e5acecddb6ed14be423f7aa243c316e16f78"
            };

            check( "regtest blokas 102: coinbase + mokejimas",
                   c_merkle::to_display( c_merkle::root_from_display( regtest_102 ) ) == "7f73e4e7fecc53148fcef7ec5997e360d03c25ad8dd1959ae2bc7b4a3627a6a9" );
        }

        std::cout << "\nIs viso: " << ( g_pass + g_fail )
                  << " | praejo: " << g_pass
                  << " | nepraejo: " << g_fail << "\n";
    }

    void usage( )
    {
        std::cout <<
            "Naudojimas: merkle [ parinktys ]\n"
            "  ( be parinkciu )   mainnet blokas 100000 su tarpiniais lygiais\n"
            "  --test             testu rinkinys\n"
            "  --quiet            nerodyti tarpiniu lygiu\n"
            "  --txid <hex>       pridetas txid ( kartojama; pakeicia numatyta rinkini )\n";
    }

}

int main( int argc, char** argv )
{
    std::vector<std::string> txids;

    bool tests   = false;
    bool verbose = true;

    for ( int i = 1; i < argc; ++i )
    {
        const std::string argument = argv[ i ];

        if ( argument == "--test" )
            tests = true;
        else if ( argument == "--quiet" )
            verbose = false;
        else if ( argument == "--txid" && i + 1 < argc )
            txids.push_back( argv[ ++i ] );
        else
        {
            usage( );
            return 2;
        }
    }

    try
    {
        if ( tests )
        {
            run_tests( );
            return g_fail == 0 ? 0 : 1;
        }

        const bool               own = !txids.empty( );
        const std::vector<std::string>& input = own ? txids : block_100000;

        std::cout << "Libbitcoin: libbitcoin-system v3.8.0\n"
                  << "Ivestis: " << input.size( ) << " txid ( RPC rodymo tvarka )\n\n";

        for ( size_t i = 0; i < input.size( ); ++i )
            std::cout << "  " << i << ": " << input[ i ] << "\n";

        std::cout << "\n";

        const bc::hash_digest root = c_merkle::root_from_display( input, verbose );

        std::cout << "Saknis, vidine baitu tvarka : " << c_merkle::to_internal( root ) << "\n";
        std::cout << "Saknis, RPC merkleroot      : " << c_merkle::to_display( root ) << "\n";

        if ( !own )
        {
            const bool ok = ( c_merkle::to_display( root ) == expected_display );

            std::cout << "\nLaukta RPC merkleroot       : " << expected_display << "\n";
            std::cout << "Sutampa                     : " << ( ok ? "TAIP" : "NE" ) << "\n";

            return ok ? 0 : 1;
        }
    }
    catch ( const std::exception& error )
    {
        std::cout << "KLAIDA: " << error.what( ) << "\n";
        return 1;
    }

    return 0;
}

#endif
