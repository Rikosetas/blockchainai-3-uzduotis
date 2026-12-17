#ifndef MERKLE_CPP
#define MERKLE_CPP

#include <src/includes.hpp>

using namespace merkle_interface;

bc::hash_digest c_merkle::create( bc::hash_list& leaves, bool verbose )
{
    // tuscias
    if ( leaves.empty( ) )
        return bc::null_hash;

    // vienas lapas jau ir yra merkle rootas
    if ( leaves.size( ) == 1 )
        return leaves[ 0 ];

    while ( leaves.size( ) > 1 ) // kartojma lygis po lygio
    {
        // nelyginis skaicius
        if ( leaves.size( ) % 2 != 0 )
            leaves.push_back( leaves.back( ) ); // paskutinis dubliuojamas

        bc::hash_list next;
        next.reserve( leaves.size( ) / 2 );

        for ( auto it = leaves.begin( ); it != leaves.end( ); it += 2 )
        {
            bc::data_chunk data( bc::hash_size * 2 );

            auto writer = bc::serializer<decltype( data.begin( ) )>( data.begin( ) );

            // du 32b sujungiami i 64b
            writer.write_hash( *it );
            writer.write_hash( *( it + 1 ) );

            // bc::bitcoin_hash SHA256
            next.push_back( bc::bitcoin_hash( data ) );
        }

        leaves = next;

        if ( verbose )
        {
            std::cout << "Lygis ( " << leaves.size( ) << " mazgu ):\n";

            for ( const auto& hash : leaves )
                std::cout << "  " << bc::encode_base16( hash ) << "\n";

            std::cout << "\n";
        }
    }

    return leaves[ 0 ];
}

bc::hash_list c_merkle::leaves_from_display( const std::vector<std::string>& txids )
{
    bc::hash_list leaves;
    leaves.reserve( txids.size( ) );

    for ( size_t i = 0; i < txids.size( ); ++i )
    {
        if ( txids[ i ].size( ) != bc::hash_size * 2 )
            throw std::invalid_argument( "netinkamas txid ilgis: " + txids[ i ] );

        bc::hash_digest digest;

        // pavercia hex i 32b ir apvercia tvarka, RPC maiso tvarka atvirksciai 
        if ( !bc::decode_hash( digest, txids[ i ] ) )
            throw std::invalid_argument( "netinkamas hex: " + txids[ i ] );

        leaves.push_back( digest );
    }

    return leaves;
}

std::string c_merkle::to_display( const bc::hash_digest& digest )
{
    // 32 baitai -> apversti -> hex, kaip rodo RPC
    return bc::encode_hash( digest );
}

std::string c_merkle::to_internal( const bc::hash_digest& digest )
{
    return bc::encode_base16( digest );
}

bc::hash_digest c_merkle::root_from_display( const std::vector<std::string>& txids, bool verbose )
{
    bc::hash_list leaves = leaves_from_display( txids );

    return create( leaves, verbose );
}

#endif
