/**
 * @file  main.hpp
 * @brief Declarations for main.cpp.
 * @author
 *   Anugrah
 * @date
 *   2025-10-21
 */
#pragma once
#include <Windows.h>

#include "globals.hpp"
#include "ring_buffer.hpp"

 /**
  * @brief Generates a random value.
  * @return uint8_t random value betwee 0 - 255.
  * @note
  */
uint8_t get_random_value();

/**
 * @brief Sleeps the cpu in busy wait condition for given nanoseconds
 * @param sleep value in nanoseconds
 * @note
 */
void sleep_ns_busy(uint64_t nanoseconds);

/**
 * @brief Producer Thread
 * @param shared_buffer - To share generated values to consumer
 * @param GlobalInputs	- For storing global values and user inputs
 */
template <typename T, std::size_t N>
void producer_thread(RingBuffer<T, N>& shared_buffer, const GlobalInputs inputs);

/**
 * @brief Consumer Thread
 * @param shared_buffer - To retreive generated values from producer
 * @param GlobalInputs	- For storing global values and user inputs
 */
template <typename T, std::size_t N>
void consumer_thread(RingBuffer<T, N>& shared_buffer, const GlobalInputs inputs);