#ifndef MERKLE_HPP
#define MERKLE_HPP

namespace merkle_interface {
    class c_merkle {
    public:
        static bc::hash_digest create( bc::hash_list& leaves, bool verbose = false );

    public:
        static bc::hash_list   leaves_from_display( const std::vector<std::string>& txids );
        static std::string             to_display( const bc::hash_digest& digest );
        static std::string             to_internal( const bc::hash_digest& digest );

    public:
        static bc::hash_digest root_from_display( const std::vector<std::string>& txids, bool verbose = false );
    };

}

#endif
