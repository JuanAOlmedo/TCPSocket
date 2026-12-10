#include "secure_socket/stream/data_stream.hpp"
#include <algorithm>
#include <chrono>

using namespace std;

DataStream::DataStream() : base(0), empty(true) {}

DataStream::DataStream(unsigned base) {
  this->base = base;
  blocks.push_front({0, 0});
  empty = true;
}

void DataStream::wait_for_data() {
  unique_lock lock(mtx);

  if (empty)
    empty_cv.wait(lock, [this] { return !this->empty; });
}

void DataStream::wait_for_empty(unsigned time) {
  chrono::milliseconds ms{time};
  unique_lock lock(mtx);

  if (!empty)
    empty_cv.wait_for(lock, ms, [this] { return this->empty; });
}

unsigned DataStream::remove_first(unsigned max_bytes) {
  unique_lock lock(mtx);
  if (empty)
    return 0;

  auto [first_block, size] = blocks.front();

  if (size <= max_bytes) {
    blocks.pop_front();
    blocks.push_front({(first_block + size) % BUFF_SIZE, 0});

    if (BUFF_SIZE <= first_block + size)
      base += BUFF_SIZE;

    if (blocks.size() == 1) {
      empty = true;
      lock.unlock();
      empty_cv.notify_all();
    }

    return size;
  } else {
    blocks.pop_front();

    if (BUFF_SIZE <= first_block + max_bytes) {
      base += BUFF_SIZE;
      blocks.push_front(
          {(first_block + max_bytes) % BUFF_SIZE, size - max_bytes});
    } else
      blocks.push_front({first_block + max_bytes, size - max_bytes});

    return max_bytes;
  }
}

unsigned DataStream::remove_until(unsigned seq_num) {
  unique_lock lock(mtx);

  if (seq_num <= base + blocks.front().first)
    return 0;

  unsigned max_bytes = seq_num - base - blocks.front().first;
  lock.unlock();

  return remove_first(max_bytes);
}

pair<unsigned, vector<uint8_t>> DataStream::read_first(unsigned max_bytes) {
  unique_lock lock(mtx);

  if (empty)
    return {0, {}};

  auto [first_block, size] = blocks.front();

  max_bytes = min(size, max_bytes);

  if (BUFF_SIZE < first_block + max_bytes) {
    vector<uint8_t> v1 = {stream.begin() + first_block, stream.end()};
    v1.insert(v1.end(), stream.begin(),
              stream.begin() + max_bytes + first_block - BUFF_SIZE);
    return {base + first_block, v1};
  } else {
    return {base + first_block,
            {stream.begin() + first_block,
             stream.begin() + first_block + max_bytes}};
  }
}

unsigned DataStream::normalize(unsigned pos) {
  if (pos < blocks.front().first)
    return pos + BUFF_SIZE;

  return pos;
}

void DataStream::insert_block(unsigned seq, unsigned size) {
  if (size == 0)
    return;

  unsigned start = seq, end = seq + size;

  auto it = blocks.begin();

  while (it != blocks.end() && base + normalize(it->first) + it->second < start)
    it++;

  while (it != blocks.end() && base + normalize(it->first) <= end) {
    start = min(start, base + normalize(it->first));
    end = max(end, base + normalize(it->first) + it->second);
    it = blocks.erase(it);
  }

  blocks.insert(it, {(start - base) % BUFF_SIZE, end - start});
}

void DataStream::write(unsigned seq_num, const vector<uint8_t> &bytes) {
  unique_lock lock(mtx);

  for (unsigned i = max(base, seq_num); i < seq_num + bytes.size(); i++)
    stream[(i - base) % BUFF_SIZE] = bytes[i - seq_num];

  insert_block(seq_num, bytes.size());

  if (empty && bytes.size() > 0) {
    empty = false;
    lock.unlock();
    empty_cv.notify_all();
  }
}

unsigned DataStream::write(const vector<uint8_t> &bytes) {
  unique_lock lock(mtx);

  unsigned base_copy = base, first_block = blocks.front().first,
           size = blocks.front().second;

  lock.unlock();

  write(base_copy + first_block + size, bytes);
  return base_copy + first_block + size;
}

unsigned DataStream::get_base() {
  unique_lock lock(mtx);

  return base + blocks.front().first;
}

unsigned DataStream::get_expected_seq_num() {
  unique_lock lock(mtx);

  return base + blocks.front().first + blocks.front().second;
}
