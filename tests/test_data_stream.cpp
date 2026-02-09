#include "../external/catch2/catch_amalgamated.hpp"
#include "secure_socket/stream/data_stream.h"

#include <vector>
#include <thread>
#include <chrono>
#include <atomic>

using namespace std;

TEST_CASE("DataStream inicializa correctamente", "[DataStream]") {
    DataStream ds(100);

    REQUIRE(ds.get_base() == 100);
    REQUIRE(ds.get_expected_seq_num() == 100);
}

TEST_CASE("Escritura secuencial simple", "[DataStream]") {
    DataStream ds(1);

    vector<uint8_t> data = {1, 2, 3, 4};
    ds.write(1, data);

    auto [base, out] = ds.read_first(10);

    REQUIRE(base == 1);
    REQUIRE(out == data);
}

TEST_CASE("Escritura fuera de orden crea agujero", "[DataStream]") {
    DataStream ds(0);

    ds.write(4, {5, 6});
    ds.write(0, {1, 2});

    REQUIRE(ds.get_expected_seq_num() == 2);

    auto [base, out] = ds.read_first(10);

    REQUIRE(base == 0);
    REQUIRE(out == vector<uint8_t>{1, 2});
}

TEST_CASE("Completar agujero permite lectura continua", "[DataStream]") {
    DataStream ds(0);

    ds.write(4, {5, 6});
    ds.write(0, {1, 2});
    ds.write(2, {3, 4});

    auto [base, out] = ds.read_first(10);

    REQUIRE(out == vector<uint8_t>{1, 2, 3, 4, 5, 6});
}

TEST_CASE("Completar múltiples agujeros permite lectura continua", "[DataStream]") {
    DataStream ds(0);

    ds.write(0, {1, 2});
    ds.write(4, {5, 6});
    ds.write(8, {9, 10});

    ds.write(1, {2, 3, 4, 5, 6, 7, 8, 9});

    auto [base, out] = ds.read_first(10);

    REQUIRE(out == vector<uint8_t>{1, 2, 3, 4, 5, 6, 7, 8, 9, 10});
}

TEST_CASE("remove_first elimina bytes contiguos", "[DataStream]") {
    DataStream ds(0);

    ds.write(0, {1, 2, 3, 4, 5});
    ds.remove_first(3);

    REQUIRE(ds.get_base() == 3);

    auto [base, out] = ds.read_first(10);
    REQUIRE(out == vector<uint8_t>{4, 5});
}

TEST_CASE("remove_until elimina hasta seq_num", "[DataStream]") {
    DataStream ds(10);

    REQUIRE(ds.get_base() == 10);

    ds.write(10, {1, 2, 3, 4, 5});

    REQUIRE(ds.get_base() == 10);

    ds.remove_until(13);

    REQUIRE(ds.get_base() == 13);

    auto [base, out] = ds.read_first(10);
    REQUIRE(out == vector<uint8_t>{4, 5});
}

TEST_CASE("remove se detiene en agujero", "[DataStream]") {
    DataStream ds(0);

    ds.write(0, {1, 2});
    ds.write(4, {5, 6});

    ds.remove_first(10);

    REQUIRE(ds.get_base() == 2);
}

TEST_CASE("write sin seq_num escribe en expected_seq_num", "[DataStream]") {
    DataStream ds(0);

    ds.write(0, {1, 2});
    unsigned seq = ds.write({3, 4});

    REQUIRE(seq == 2);

    auto [base, out] = ds.read_first(10);
    REQUIRE(out == vector<uint8_t>{1, 2, 3, 4});
}

TEST_CASE("wait_for_data bloquea hasta que haya datos", "[DataStream][thread]") {
    DataStream ds(0);

    bool woke_up = false;

    thread t([&] {
        ds.wait_for_data();
        woke_up = true;
    });

    this_thread::sleep_for(chrono::milliseconds(100));
    REQUIRE(woke_up == false);

    ds.write(0, {1});

    t.join();
    REQUIRE(woke_up == true);
}

TEST_CASE("wait_for_empty retorna cuando se vacía", "[DataStream][thread]") {
    DataStream ds(0);
    ds.write(0, {1, 2, 3});

    bool empty = false;

    thread t([&] {
        ds.wait_for_empty(500);
        empty = true;
    });

    this_thread::sleep_for(chrono::milliseconds(100));
    ds.remove_first(10);

    t.join();
    REQUIRE(empty == true);
}
