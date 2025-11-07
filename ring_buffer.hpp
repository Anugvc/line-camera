/**
 * @file ring_buffer.hpp
 * @brief Declaration of the RingBuffer template class.
 * @author
 *   Anugrah
 * @date
 *   2025-10-21
 */

#pragma once

#include <iostream> 
#include <thread> 
#include <mutex> 
#include <vector>
#include <queue> 
#include <chrono> 
#include <random> 
#include <condition_variable> 
#include <cstdlib> 
#include <limits> 
#include <array>
#include <atomic>
#include <cstddef>
#include <optional>

#include "globals.hpp"



/**
*  For pushing two consecutive values to buffer
*/
struct DataPair { uint8_t a, b; };

/**
 * @brief Lock-free single-producer single-consumer ring buffer.
 *
 * @tparam T Data type stored in buffer
 * @tparam N Buffer capacity (must be > 1)
 */
template <typename T, std::size_t N>
class RingBuffer {
public:
    static_assert(N > 1, "Buffer size must be greater than 1");
    /**
     * @brief Lock-free single-producer single-consumer ring buffer.
     *
     * @tparam T Data type stored in buffer
     * @tparam N Buffer capacity (must be > 1)
     */
    RingBuffer();

    // Disable copy
    RingBuffer(const RingBuffer&) = delete;
    RingBuffer& operator=(const RingBuffer&) = delete;

    // Push an item into the buffer (returns false if full)
    bool push(const T& item) noexcept;
    bool push_fast(const T& item) noexcept;                                    /* Not thread safe */

    // Pop an item from the buffer (returns std::nullopt if empty)
    std::optional<T> pop() noexcept;
    std::optional<T> pop_fast() noexcept;                                      /* Not thread safe */


    // Apply filter window to the oldest eligible element (From 4th index)
    /**
    * @breif apply filter window over past and future values of a key and return 
    *       weighted sum
    * @param filter_output - Store the filtered output
    * @param filter_key    - Store the actual element being filtered
    * @return bool         - true if filter apply success. false if fail
    */
    bool apply_filter_window(double& filter_output, uint8_t& filter_key);
    // Set global input structure values
    void set_global_input(const GlobalInputs& input);

    // Status helpers
    bool empty() const noexcept;
    bool empty_fast() const noexcept;                                          /* Not thread safe */
    bool full() const noexcept;                                                
    bool full_fast() const noexcept;                                           /* Not thread safe */
    std::size_t size() const noexcept;
    std::size_t size_fast() const noexcept;                                    /* Not thread safe */
    constexpr std::size_t capacity() const noexcept;

    // To set exit flag from producer. Consumer will exit when flag is set.
    bool get_exit_flag();
    void set_exit_flag(const bool flag_);

private:
    std::array<T, N> buffer_;
    std::atomic<std::size_t> head_;
    std::atomic<std::size_t> tail_;
    std::atomic<bool> exit_flag_;

    //For use in single thread (Fast functions)
    std::size_t head_fast_;
    std::size_t tail_fast_;

    GlobalInputs global_inputs_;     /* For applying filter window  (Not thread safe)  */
};


#include "ring_buffer.ipp"       /* For template instantiation  */