/**
 * @file ring_buffer.ipp
 * @brief Definitions of the RingBuffer template class member functions.
 * @author
 *   Anugrah
 * @date
 *   2025-10-21
 */
#pragma once
#include "ring_buffer.hpp"

template <typename T, std::size_t N>
RingBuffer<T, N>::RingBuffer()
    : head_(0), tail_(0),
      head_fast_(0), tail_fast_(0) {
    buffer_.fill(T{});
}

// ----------------------------------------------------------

template <typename T, std::size_t N>
bool RingBuffer<T, N>::push(const T& item) noexcept {
    const auto head = head_.load(std::memory_order_relaxed);
    const auto next_head = (head + 1) % N;

    // Buffer full?
    if (next_head == tail_.load(std::memory_order_acquire))
        return false;

    buffer_[head] = item;
    head_.store(next_head, std::memory_order_release);
    return true;

}

template <typename T, std::size_t N>
bool RingBuffer<T, N>::push_fast(const T& item) noexcept {
    const auto head = head_fast_;
    const auto next_head = (head + 1) % N;
    const auto tail = tail_fast_;
    // Buffer full?
    if (next_head == tail)
        return false;

    buffer_[head] = item;
    head_fast_ = next_head;
    return true;

}


// ----------------------------------------------------------

template <typename T, std::size_t N>
std::optional<T> RingBuffer<T, N>::pop() noexcept {
    const auto tail = tail_.load(std::memory_order_relaxed);

    if (tail == head_.load(std::memory_order_acquire))
        return std::nullopt; // Empty

    T item = buffer_[tail];
    tail_.store((tail + 1) % N, std::memory_order_release);
    return item;
}

template <typename T, std::size_t N>
std::optional<T> RingBuffer<T, N>::pop_fast() noexcept {
    const auto tail = tail_fast_;
    const auto head = head_fast_;
    if (tail == head)
        return std::nullopt; // Empty

    T item = buffer_[tail];
    tail_fast_ = (tail + 1) % N;
    return item;
}

// ----------------------------------------------------------


template <typename T, std::size_t N>
bool RingBuffer<T, N>::apply_filter_window(double& filter_output, uint8_t& filter_key) {

    const auto size = size_fast();
    if (size < FILTER_WINDOW_SIZE) {
        return false;                                                       /* Return false if minimum required elements are not present [9] */
    }

    double scalar_sum = 0.0;
    const int past_inputs = NUM_PAST_INPUTS;
    const int future_inputs = NUM_FUTURE_INPUTS;
    int i;

    const auto head = head_fast_;
    auto tail = tail_fast_;

    

    for (i = -past_inputs; i < future_inputs + 1; i++) {                    /* i = -4 to +4 */
        if (tail == head) {                                                 /* Return false if buffer overflow                          */
            return false;
        }

        uint8_t kth_element = buffer_[tail];
        if (i == 0) {                                                       /* Store the current filtered element                       */
            filter_key = kth_element;
        }
#if 0
        double dot_product = kth_element * inputs.filter_window[i + past_inputs]; /* filter window index = 0 - 8 */
        scalar_sum_debug += dot_product;
#else
        scalar_sum += global_inputs_.lookup[i + past_inputs][kth_element];         /* lookup precomputed weights for [0-8] */

        tail = (tail + 1) % N;
        
#endif
    }
  
    pop_fast();                                                                    /* Discard oldest element after applying filter*/

    filter_output = scalar_sum;
    bool final_output = scalar_sum >= global_inputs_.threshold ? true : false;
    return true;

}

template <typename T, std::size_t N>
void  RingBuffer<T, N>::set_global_input(const GlobalInputs& input) { /* Not thread safe. For use inside thread only */
    global_inputs_.columns     = input.columns;
    global_inputs_.nanoseconds = input.nanoseconds;
    global_inputs_.test_mode   = input.test_mode;
    global_inputs_.init_lookup();
    /* Remaining are constant */
    return;
}


// ----------------------------------------------------------

template <typename T, std::size_t N>
bool RingBuffer<T, N>::empty() const noexcept {
    return head_.load(std::memory_order_acquire) ==
        tail_.load(std::memory_order_acquire);
}

template <typename T, std::size_t N>
bool RingBuffer<T, N>::empty_fast() const noexcept {
    return head_fast_ == tail_fast_;
}
// ----------------------------------------------------------

template <typename T, std::size_t N>
bool RingBuffer<T, N>::full() const noexcept {
    const auto next = (head_.load(std::memory_order_relaxed) + 1) % N;
    return next == tail_.load(std::memory_order_acquire);
}

template <typename T, std::size_t N>
bool RingBuffer<T, N>::full_fast() const noexcept {
    const auto head = head_fast_;
    const auto next = (head + 1) % N;
    return next == tail_fast_;
}

// ----------------------------------------------------------

template <typename T, std::size_t N>
std::size_t RingBuffer<T, N>::size() const noexcept {
    const auto head = head_.load(std::memory_order_acquire);
    const auto tail = tail_.load(std::memory_order_acquire);

    if (head >= tail)
        return head - tail;
    else
        return N - (tail - head);
}

template <typename T, std::size_t N>
std::size_t RingBuffer<T, N>::size_fast() const noexcept {
    const auto head = head_fast_;
    const auto tail = tail_fast_;

    if (head >= tail)
        return head - tail;
    else
        return N - (tail - head);
}

// ----------------------------------------------------------

template <typename T, std::size_t N>
constexpr std::size_t RingBuffer<T, N>::capacity() const noexcept {
    return N;
}

template <typename T, std::size_t N>
bool RingBuffer<T, N>::get_exit_flag() {
    bool exit_flag = exit_flag_.load(std::memory_order_acquire);
    return exit_flag;
}
template <typename T, std::size_t N>
void RingBuffer<T, N>::set_exit_flag(const bool flag_) {
    exit_flag_.store(flag_, std::memory_order_release);
}

#if 0
template class RingBuffer<unsigned char>;

// Add an element to the buffer
template <typename T>
bool RingBuffer<T>::push(const T& item) {
    std::lock_guard<std::mutex> lock(mutex_);

    if (full_) {
        // Overwrite oldest element (optional)
        head_ = (head_ + 1) % capacity_;
    }

    buffer_[tail_] = item;
    tail_ = (tail_ + 1) % capacity_;

    full_ = tail_ == head_;
    return true;
}

// Remove and return the oldest element
template <typename T>
T RingBuffer<T>::pop() {
    std::lock_guard<std::mutex> lock(mutex_);

    if (empty()) {
        return 0; // nothing to pop
    }

    T value = buffer_[head_];
    full_ = false;
    head_ = (head_ + 1) % capacity_;

    return value;
}

// Check if buffer is empty
template <typename T>
bool RingBuffer<T>::empty() const {
    return (!full_ && (head_ == tail_));
}

// Check if buffer is full
template <typename T>
bool RingBuffer<T>::full() const {
    return full_;
}

// Get current number of elements
template <typename T>
size_t RingBuffer<T>::size() const {
    size_t size = capacity_;

    if (!full_) {
        if (tail_ >= head_) {
            size = tail_ - head_;
        }
        else {
            size = capacity_ + tail_ - head_;
        }
    }

    return size;
}

// Get the past and future elements for applying filter window over an element.
// k must be with in the range of total past and future inputs
template <typename T>
uint8_t RingBuffer<T>::get_kth_element(int kth_index) {
    if (-kth_index > NUM_PAST_INPUTS || kth_index > NUM_FUTURE_INPUTS) { /* Kth index should be between -4 to +4 */
        if (-kth_index > NUM_PAST_INPUTS) {
            printf("First condition -kth = %d PAST=%d\n", -kth_index, NUM_PAST_INPUTS);
        }
        else if (kth_index > NUM_FUTURE_INPUTS) {
            printf("second condition kth_index=%d FUTURE=%d\n", kth_index, NUM_FUTURE_INPUTS);
        }

        throw std::runtime_error("Invalid index!");
    }

    size_t current_size = size();
    if (NUM_PAST_INPUTS + kth_index >= current_size) {
        throw std::runtime_error("Out of range!");// Out of range
    }

    // Compute actual index in underlying array
    size_t index = (head_ + NUM_PAST_INPUTS + kth_index) % capacity_; /* Assume there is atleast 9 elements */

    return buffer_[index]; /* Ensure oldest element is popped after calling this function */
}

// Get total capacity
template <typename T>
size_t RingBuffer<T>::capacity() const {
    return capacity_;
}

// Clear buffer
template <typename T>
void RingBuffer<T>::reset() {
    std::lock_guard<std::mutex> lock(mutex_);
    head_ = tail_;
    full_ = false;
}
#endif
/*****************************************************************************/
