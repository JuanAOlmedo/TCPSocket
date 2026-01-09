#pragma once
#include <unistd.h>
#include <array>
#include <mutex>
#include <vector>
#include <list>
#include <condition_variable>

#define BUFF_SIZE 65536

using namespace std;

class DataStream {
private:
	array<uint8_t, BUFF_SIZE> stream;
	list<pair<unsigned, unsigned>> blocks;
	unsigned base;
	bool empty;
	mutex mtx;
	condition_variable empty_cv;
	void insert_block(unsigned seq, unsigned size);
	unsigned normalize(unsigned pos);

public:
    DataStream() = default;
    DataStream(const DataStream&) = delete;
    DataStream& operator=(const DataStream&) = delete;
    DataStream(DataStream&&) = delete;
    DataStream& operator=(DataStream&&) = delete;

    // Crea un stream donde el primer byte se marca con el número base
	DataStream(unsigned base);
	// Espera a que haya datos en el stream
	void wait_for_data();
	// Espera a que se vacíe un máximo de time milisegundos
	void wait_for_empty(unsigned time);
	// Elimina hasta los primeros max_bytes del stream (si es que los hay)
	// si se encuentra un agujero, se para de borrar.
	unsigned remove_first(unsigned max_bytes);
	// Elimina hasta el byte seq_num del stream
	// si se encuentra un agujero, se para de borrar.
	unsigned remove_until(unsigned seq_num);
	// Lee hasta los primeros max_bytes del stream (si es que los hay)
	pair<unsigned, vector<uint8_t>> read_first(unsigned max_bytes);
	// Escribe bytes a partir del byte con número seq_num
	void write(unsigned seq_num, const vector<uint8_t> &bytes);
	// Escribe bytes a partir del primer agujero en el stream
	unsigned write(const vector<uint8_t> &bytes);
	// Devuelve el número del primer byte del stream
	unsigned get_base();
	// Devuelve el número del primer byte del primer agujero del stream
	unsigned get_expected_seq_num();
};