/**
 * @file globals.hpp
 * @brief GLobal values and structure definitions.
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

#define DEBUG_MODE 1                    /* To enable/disable Debug log outputs                              */

#define SLEEP_TUNE 100                  /* To tune the sleep time per cycle for Producer                    */ 

// Generates csv input file and also precomputed for cross checking
//#define GENERATE_CSV_MODE               /* To switch between normal mode or generate csv files for testing  */

// --- Constants --- 
const size_t VALUES_PER_CYCLE = 2;      /* Fixed number of values produced / consumed in one loop iteration */
const size_t BUFFER_CAPACITY = 512;     /* Maximum size of the circular buffer(to prevent memory overflow)  */
const int NUM_PAST_INPUTS = 4;          /* Number of Past elements needed for filtering an element          */
const int NUM_FUTURE_INPUTS = 4;        /* Number of Future elements needed for filtering an element        */
const int FILTER_WINDOW_SIZE = NUM_PAST_INPUTS + NUM_FUTURE_INPUTS + 1; /* Filter Window Size               */

// Structure for storing outputs from each block
struct BlockOutput {
    std::vector<uint8_t> buffer;                            /* Buffer to store the filtered element per block output            */
    std::vector<std::vector<double>> dot_products_vector;   /* Vector of dot products for each filtered element                 */
    std::vector<double> scalar_sum;                         /* Vector of scalar sum of dot products for each filtered element   */
    std::vector<bool> threshold_output;                     /* Final output after applying threshold                            */
};

// --- Shared Data Structure for Thread Safety --- 
struct ThreadBuffer {
    std::mutex mtx;
    BlockOutput block_output;
    std::condition_variable cv_producer;
    std::condition_variable cv_consumer;
    //RingBuffer<uint8_t, 1024> buffer;
    bool exit_flag = false;
};


// --- Global Inputs --- 
struct GlobalInputs{ 

    int columns = 10;
    uint64_t nanoseconds = 1000000;     /* Default to 1 second                  */
    int threshold = 50;         

    int test_mode = 0;                  /* To enable various test modes         */
    long long iterations = 10000000;    /* To stop execution after iterations   */

    std::string file_name;

    const double filter_window[FILTER_WINDOW_SIZE]  = {
        0.00025177,     /* k-4th    */
        0.008666992,    /* k-3rd    */
        0.078025818,    /* k-2nd    */
        0.24130249,     /* k-1st    */
        0.343757629,    /* kth      */
        0.24130249,     /* k+1th    */
        0.078025818,    /* k+2nd    */
        0.008666992,    /* k+3rd    */
        0.000125885     /* k+4th    */

    };

    // Constructor — runs automatically on creation
    GlobalInputs() {
        init_lookup();
    }


    // Lookup table for sppeding up weighted sum of filter window
    alignas(32) double lookup[FILTER_WINDOW_SIZE][256];
    void init_lookup() {
        for (int i = 0; i < FILTER_WINDOW_SIZE; ++i)
            for (int v = 0; v < 256; ++v)
                lookup[i][v] = v * filter_window[i];
    }

};

