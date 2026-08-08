#ifndef STORAGE_RING_BUFFER_H
#define STORAGE_RING_BUFFER_H
#include <thread> 
#include <atomic>
#include <vector>
#include <stdexcept>
#include <condition_variable>


template<typename TYPE_ELEMENT>
class RingBuffer 
{
private:
    std::vector<TYPE_ELEMENT> buffer;
    size_t head {0};  // index of the oldest element
    size_t tail {0};  // index where the next element will be written
    size_t count{0};  // current number of stored elements
    size_t size_buffer;
    std::mutex lock_buffer;

public:
    explicit RingBuffer(size_t capacity) : buffer(capacity), size_buffer(capacity) {} 

    RingBuffer(const RingBuffer&) = delete;
    RingBuffer& operator=(const RingBuffer&) = delete;

    void push(TYPE_ELEMENT value) 
    {
        std::lock_guard<std::mutex> locker(lock_buffer);
        buffer[head] = value;
               head  = (head + 1) % size_buffer;

        if (count == size_buffer) tail = (tail + 1) % buffer.size(); else ++count;
    }

    TYPE_ELEMENT& pop() 
    {
        std::lock_guard<std::mutex> locker(lock_buffer);

        if (empty()) throw std::out_of_range("[RING_BUFFER IS EMPTY]");

        TYPE_ELEMENT& value = buffer[tail];
                             tail = (tail + 1) % buffer.size(); --count;
        return value;
    }


    TYPE_ELEMENT& front() 
    {
        if (empty()) throw std::out_of_range("[RING_BUFFER IS EMPTY]");
        lock_buffer.lock(); auto& element = buffer[head]; lock_buffer.unlock();

        return element;
    }

    TYPE_ELEMENT& back() 
    {
        if (empty()) throw std::out_of_range("[RING_BUFFER IS EMPTY]");
        lock_buffer.lock(); auto& element = buffer[tail]; lock_buffer.unlock();

        return buffer[tail];
    }

    size_t available()const { return count; }
    size_t capacity() const { return buffer.size(); }
      bool empty()    const { return count == 0; }
      bool full()     const { return count == buffer.size(); }

    void clear() 
    {
        head = tail = 0;
        count = 0;
    }

};



#endif