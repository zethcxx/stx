#include <catch2/catch_test_macros.hpp>
#include <lbyte/stx/own.hpp>

#include <cstdlib>
#include <memory>
#include <type_traits>
#include <utility>

using namespace lbyte::stx;

namespace {
    struct FakeResource {
        int value = 0;
    };

    inline int destroy_calls = 0;
    inline int destroyed_value = -1;

    inline void fake_destroy( FakeResource* p ) noexcept
    {
        ++destroy_calls;
        if ( p )
            destroyed_value = p->value;
    }

    inline int int_destroy_calls = 0;

    inline int fake_destroy_int( FakeResource* p ) noexcept
    {
        ++int_destroy_calls;
        return p ? p->value : -1;   // non-void return must be ignored
    }

    // Declared while Opaque is incomplete: the alias must be formable here.
    struct Opaque;
    inline int opaque_calls = 0;
    inline void opaque_destroy( Opaque* p ) noexcept;
    using OpaquePtr = own::owned<Opaque, &opaque_destroy>;
    static_assert( sizeof(OpaquePtr) == sizeof(void*) );

    struct Opaque {
        int value = 0;
    };

    inline void opaque_destroy( Opaque* p ) noexcept
    {
        ++opaque_calls;
        delete p;
    }

    inline FakeResource* fake_factory( int v )
    {
        return new FakeResource{ v };
    }

    struct Pool {
        int releases = 0;
        void release( FakeResource* p ) noexcept { ++releases; delete p; }
    };

    struct pool_deleter {
        Pool* pool;
        void operator()( FakeResource* p ) const noexcept { pool->release( p ); }
    };

    inline int bound_free_calls = 0;
    inline void* bound_free_pointer = nullptr;

    inline void* fake_alloc_void() noexcept
    {
        return reinterpret_cast<void*>( static_cast<uptr>( 0xC0FFEE ) );
    }

    inline void fake_free_void( void* p, unsigned long flags, unsigned mode ) noexcept
    {
        ++bound_free_calls;
        bound_free_pointer = p;
        (void)flags;
        (void)mode;
    }

    inline constexpr auto release_void =
        fn::bind<&fake_free_void, fn::self, 0, 2>();
}

TEST_CASE("Own: owned is a compact std::unique_ptr")
{
    using P = own::owned<FakeResource, &fake_destroy>;

    STATIC_REQUIRE( sizeof(P) == sizeof(void*) );
    using base = std::unique_ptr<FakeResource, own::fn_deleter<&fake_destroy>>;
    STATIC_REQUIRE(( std::is_base_of_v<base, P> ));
    STATIC_REQUIRE(( std::is_convertible_v<P, base> ));
    STATIC_REQUIRE(( !std::is_copy_constructible_v<P> ));
    STATIC_REQUIRE(( std::is_nothrow_move_constructible_v<P> ));

    destroy_calls = 0;
    {
        P p{ new FakeResource{ 7 } };
        REQUIRE( p );
        REQUIRE( p->value == 7 );
        REQUIRE( p.get() != nullptr );
    }
    REQUIRE( destroy_calls == 1 );
    REQUIRE( destroyed_value == 7 );
}

TEST_CASE("Own: check_null skips the deleter for null")
{
    using P = own::owned<FakeResource, &fake_destroy>;

    destroy_calls = 0;
    {
        P p{ nullptr };
        REQUIRE_FALSE( p );
    }
    REQUIRE( destroy_calls == 0 );

    destroy_calls = 0;
    {
        P p{ new FakeResource{ 3 } };
        p.reset();
        REQUIRE( destroy_calls == 1 );
        p.reset();          // already null -> no second call
        REQUIRE( destroy_calls == 1 );
    }
    REQUIRE( destroy_calls == 1 );
}

TEST_CASE("Own: no_check calls the deleter on null")
{
    using P = own::owned<FakeResource, &fake_destroy, own::flags::no_check>;

    destroy_calls = 0;
    destroyed_value = -1;
    {
        P p{ nullptr };
    }
    REQUIRE( destroy_calls == 1 );
    REQUIRE( destroyed_value == -1 );

    // release() transfers the resource, but no_check still calls destroy(nullptr)
    // at scope exit. Harmless for APIs where f(nullptr) is documented safe.
    destroy_calls = 0;
    {
        P p{ new FakeResource{ 8 } };
        delete p.release();
        REQUIRE( destroy_calls == 0 );
    }
    REQUIRE( destroy_calls == 1 );
}

TEST_CASE("Own: non-void destroy return is ignored")
{
    using P = own::owned<FakeResource, &fake_destroy_int>;

    int_destroy_calls = 0;
    {
        P p{ new FakeResource{ 11 } };
    }
    REQUIRE( int_destroy_calls == 1 );
}

TEST_CASE("Own: adopt deduces T and carries the flags")
{
    destroy_calls = 0;
    {
        auto p = own::adopt<&fake_destroy>(new FakeResource{ 21 });
        STATIC_REQUIRE(( std::is_same_v<decltype(p),
                                        own::owned<FakeResource, &fake_destroy>> ));
        REQUIRE( p->value == 21 );
    }
    REQUIRE( destroy_calls == 1 );

    destroy_calls = 0;
    {
        auto p = own::adopt<&fake_destroy, own::flags::no_check>(
            static_cast<FakeResource*>( nullptr ));
        STATIC_REQUIRE(( std::is_same_v<decltype(p),
                                        own::owned<FakeResource, &fake_destroy,
                                                   own::flags::no_check>> ));
        REQUIRE_FALSE( p );
    }
    REQUIRE( destroy_calls == 1 );
}

TEST_CASE("Own: adopt deduces T from a bound self parameter")
{
    STATIC_REQUIRE( fn::bind_has_typed_self_v<decltype( release_void )> );
    STATIC_REQUIRE( std::is_same_v<fn::bind_self_element_t<decltype( release_void )>, void> );

    bound_free_calls = 0;
    bound_free_pointer = nullptr;
    {
        auto p = own::adopt<release_void>( fake_alloc_void() );
        STATIC_REQUIRE(( std::is_same_v<decltype(p),
                                        own::owned<void, release_void>> ));
        STATIC_REQUIRE( sizeof(p) == sizeof(void*) );
        REQUIRE( p.get() != nullptr );
    }
    REQUIRE( bound_free_calls == 1 );
    REQUIRE( bound_free_pointer != nullptr );

    bound_free_calls = 0;
    {
        auto p = own::adopt<
            fn::bind<&fake_free_void, fn::self, 0, 2>()
        >( fake_alloc_void() );
        REQUIRE( p.get() != nullptr );
    }
    REQUIRE( bound_free_calls == 1 );

    // An explicitly typed owner still works: u8* converts to the bound void*.
    bound_free_calls = 0;
    {
        auto* raw = reinterpret_cast<u8*>( static_cast<uptr>( 0xDECAF ) );
        own::owned<u8, release_void> p{ raw };
        REQUIRE( p.get() == raw );
    }
    REQUIRE( bound_free_calls == 1 );
}

TEST_CASE("Own: make deduces T from a bound self parameter")
{
    bound_free_calls = 0;
    {
        auto p = own::make<release_void>( fake_alloc_void );
        STATIC_REQUIRE(( std::is_same_v<decltype(p),
                                        own::owned<void, release_void>> ));
        REQUIRE( p.get() != nullptr );
    }
    REQUIRE( bound_free_calls == 1 );
}

TEST_CASE("Own: make deduces T from the factory result")
{
    SECTION("plain C-style factory")
    {
        destroy_calls = 0;
        {
            auto p = own::make<&fake_destroy>(fake_factory, 42);
            STATIC_REQUIRE(( std::is_same_v<decltype(p),
                                            own::owned<FakeResource, &fake_destroy>> ));
            REQUIRE( p->value == 42 );
        }
        REQUIRE( destroy_calls == 1 );
    }

    SECTION("lambda factory forwards arguments")
    {
        destroy_calls = 0;
        {
            auto p = own::make<&fake_destroy>(
                []( int v ) { return new FakeResource{ v }; }, 5 );
            REQUIRE( p->value == 5 );
        }
        REQUIRE( destroy_calls == 1 );
    }

    SECTION("null factory result under no_check")
    {
        destroy_calls = 0;
        {
            auto p = own::make<&fake_destroy, own::flags::no_check>(
                []() -> FakeResource* { return nullptr; });
            REQUIRE_FALSE( p );
        }
        REQUIRE( destroy_calls == 1 );
    }
}

TEST_CASE("Own: void element type with std::free")
{
    auto buf = own::make<&std::free>(std::malloc, 64);
    STATIC_REQUIRE(( std::is_same_v<decltype(buf), own::owned<void, &std::free>> ));
    REQUIRE( buf != nullptr );

    auto raw = own::adopt<&std::free, own::flags::no_check>(
        static_cast<void*>( nullptr ));
    STATIC_REQUIRE(( std::is_same_v<decltype(raw),
                                    own::owned<void, &std::free,
                                               own::flags::no_check>> ));
    REQUIRE_FALSE( raw );
}

TEST_CASE("Own: incomplete opaque type")
{
    opaque_calls = 0;
    {
        OpaquePtr p{ nullptr };
        REQUIRE_FALSE( p );
    }
    REQUIRE( opaque_calls == 0 );

    opaque_calls = 0;
    {
        OpaquePtr p{ new Opaque{ 4 } };
        REQUIRE( p->value == 4 );
    }
    REQUIRE( opaque_calls == 1 );
}

TEST_CASE("Own: adopt_with supports a stateful deleter")
{
    Pool pool;
    {
        auto p = own::adopt_with( new FakeResource{ 9 }, pool_deleter{ &pool } );
        STATIC_REQUIRE(( std::is_same_v<decltype(p),
                                        std::unique_ptr<FakeResource, pool_deleter>> ));
        REQUIRE( p->value == 9 );
    }
    REQUIRE( pool.releases == 1 );
}

TEST_CASE("Own: as_mut is an explicit const_cast")
{
    FakeResource r{ 5 };
    const FakeResource* cp = &r;

    STATIC_REQUIRE(( std::is_same_v<decltype(own::as_mut(cp)), FakeResource*> ));
    auto* m = own::as_mut( cp );
    m->value = 7;
    REQUIRE( r.value == 7 );

    const void* vp = &r;
    STATIC_REQUIRE(( std::is_same_v<decltype(own::as_mut(vp)), void*> ));
}

TEST_CASE("Own: move and release transfer ownership")
{
    destroy_calls = 0;
    {
        auto a = own::adopt<&fake_destroy>(new FakeResource{ 1 });
        auto b = std::move( a );
        REQUIRE_FALSE( a );
        REQUIRE( b->value == 1 );
        REQUIRE( destroy_calls == 0 );
    }
    REQUIRE( destroy_calls == 1 );

    destroy_calls = 0;
    {
        auto p = own::adopt<&fake_destroy>(new FakeResource{ 2 });
        auto* raw = p.release();
        REQUIRE_FALSE( p );
        REQUIRE( raw->value == 2 );
        REQUIRE( destroy_calls == 0 );
        delete raw;
    }
    REQUIRE( destroy_calls == 0 );
}
