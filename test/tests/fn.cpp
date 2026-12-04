#include <catch2/catch_test_macros.hpp>
#include <lbyte/stx/fn.hpp>

using namespace lbyte::stx;

static int add_ints(int a, int b) { return a + b; }
static int multiply_ints(int a, int b) { return a * b; }
static int double_int(int val) { return val * 2; }
static int get_forty_two() { return 42; }
static double double_value(double x) { return x * 2.0; }
static int sum_four(int a, int b, int c, int d) { return a + b + c + d; }
static int* return_pointer() { static int val = 100; return &val; }

static int add3(int a, int b, int c) noexcept { return a + b + c; }
static int sub2(int a, int b) noexcept { return a - b; }

TEST_CASE("Fn: caller_t structure")
{
    SECTION("caller_t has correct function pointer type")
    {
        using sig_t = fn::caller_t<int(double, char)>;
        static_assert(std::is_same_v<sig_t::fn_t, int(*)(double, char)>);
    }

    SECTION("caller_t stores function pointer")
    {
        fn::caller_t<int(int, int)> c{add_ints};
        REQUIRE(c.fn != nullptr);
        REQUIRE(static_cast<bool>(c));
    }

    SECTION("caller_t invokes function pointer")
    {
        fn::caller_t<int(int, int)> c{multiply_ints};
        REQUIRE(c(3, 4) == 12);
    }

    SECTION("caller_t with void return")
    {
        int result = 0;
        fn::caller_t<int(int)> c{double_int};
        result = c(21);
        REQUIRE(result == 42);
    }

    SECTION("caller_t converts to bool correctly")
    {
        fn::caller_t<int()> c{nullptr};
        REQUIRE(!c);

        fn::caller_t<int()> valid_c{get_forty_two};
        REQUIRE(valid_c);
    }
}

TEST_CASE("Fn: caller factory function")
{
    SECTION("caller creates caller_t from function pointer")
    {
        auto c = fn::caller<int(int, int)>(add_ints);
        REQUIRE(c(5, 3) == 8);
    }

    SECTION("caller creates caller_t from va_s")
    {
        va_s addr{reinterpret_cast<uptr>(multiply_ints)};
        auto c = fn::caller<int(int, int)>(addr);
        REQUIRE(c(10, 3) == 30);
    }

    SECTION("caller creates caller_t from uintptr_t")
    {
        uptr addr = reinterpret_cast<uptr>(double_value);
        auto c = fn::caller<double(double)>(addr);
        REQUIRE(c(3.5) == 7.0);
    }
}

TEST_CASE("Fn: Complex signatures")
{
    SECTION("caller with many parameters")
    {
        auto c = fn::caller<int(int, int, int, int)>(sum_four);
        REQUIRE(c(1, 2, 3, 4) == 10);
    }

    SECTION("caller with no parameters")
    {
        auto c = fn::caller<int()>(get_forty_two);
        REQUIRE(c() == 42);
    }

    SECTION("caller with pointer return type")
    {
        auto c = fn::caller<int*()>(return_pointer);
        int* result = c();
        REQUIRE(*result == 100);
    }
}

TEST_CASE("Fn: bind compile-time partial application")
{
    SECTION("self in the middle")
    {
        constexpr auto b = fn::bind<&add3, 10, fn::self, 2>();
        static_assert(std::is_empty_v<decltype(b)>);
        static_assert(sizeof(b) == 1);
        static_assert(noexcept(b(1)));
        REQUIRE(b(5) == 17);
    }

    SECTION("self in the first position")
    {
        constexpr auto b = fn::bind<&sub2, fn::self, 7>();
        REQUIRE(b(10) == 3);
    }

    SECTION("self at the end")
    {
        constexpr auto b = fn::bind<&sub2, 10, fn::self>();
        REQUIRE(b(7) == 3);
    }

    SECTION("multiple self placeholders")
    {
        constexpr auto b = fn::bind<&sum_four, fn::self, 2, fn::self, 4>();
        REQUIRE(b(1, 3) == 10);
    }

    SECTION("no self placeholders")
    {
        constexpr auto b = fn::bind<&get_forty_two>();
        REQUIRE(b() == 42);
    }

    SECTION("is_bind and self traits")
    {
        constexpr auto b = fn::bind<&add3, 10, fn::self, 2>();
        static_assert(fn::is_bind_v<decltype(b)>);
        static_assert(!fn::bind_has_typed_self_v<decltype(b)>);
    }
}

TEST_CASE("Fn: bind runtime partial application")
{
    SECTION("stores runtime arguments next to self")
    {
        auto b = fn::bind<&add3>(7, fn::self, 35);
        static_assert(fn::is_bind_v<decltype(b)>);
        static_assert(!std::is_empty_v<decltype(b)>);
        static_assert(noexcept(b(1)));
        REQUIRE(b(1) == 43);
    }

    SECTION("self in the first position")
    {
        auto b = fn::bind<&sub2>(fn::self, 7);
        REQUIRE(b(10) == 3);
    }

    SECTION("captured values are copied")
    {
        int value = 20;
        auto b = fn::bind<&sub2>(value, fn::self);
        value = 100;
        REQUIRE(b(7) == 13);
    }

    SECTION("result is movable")
    {
        auto b = fn::bind<&add3>(1, 2, fn::self);
        auto moved = std::move(b);
        REQUIRE(moved(3) == 6);
    }

    SECTION("single-placeholder result is movable")
    {
        auto b = fn::bind<&double_int>(fn::self);
        auto moved = std::move(b);
        REQUIRE(moved(21) == 42);
    }
}
