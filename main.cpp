/**
 * @file main.cpp
 * @brief Main function call with producer, consumer thread definitions.
 * @author
 *   Anugrah
 * @date
 *   2025-10-21
 */
#include "main.hpp"
#include "ring_buffer.hpp"
#include "test_case.hpp"

#include < softintrin.h>
#include <immintrin.h>
#include <thread>
#if 0
// For light weight sleep
static inline uint64_t rdtsc() {
    _mm_lfence();
    uint64_t t = __rdtsc();
    _mm_lfence();            // serialize after
    return t;
}
#endif


void sleep_ns_busy(uint64_t nanoseconds) {
    LARGE_INTEGER freq, start, now;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&start);

    double target_ticks = (nanoseconds / 1e9) * freq.QuadPart;

    do {
        QueryPerformanceCounter(&now);
    } while ((now.QuadPart - start.QuadPart) < target_ticks);
}


// Function to safely get a single random integer in 0-255
uint8_t get_random_value() {
#if 0
    // Standard C++ random number generation 
    static std::random_device rd;
    static std::mt19937 gen(rd());
    // Generate values in range (0 to 255) 
    static std::uniform_int_distribution<> distrib(0, 255);
    return distrib(gen);
#else
    static thread_local uint32_t seed = 123456789u;
    seed = 1664525u * seed + 1013904223u;   // classic LCG
    return static_cast<uint8_t>((seed >> 8) & 0xFF);
#endif

}


// --- Thread 1: Producer --- 
template <typename T, std::size_t N>
void producer_thread(RingBuffer<T, N>& shared_buffer, const
    GlobalInputs inputs) {

    std::cout << "[PRODUCER] Starting Data Generation Block.\n";
    int timeout_count = 0;
    int iterations = 0;


#if 0
    // Estimate CPU frequency once
    LARGE_INTEGER freq;
    QueryPerformanceFrequency(&freq);
    double cpuGHz = static_cast<double>(freq.QuadPart) / 1e9;
#endif


    if (inputs.test_mode == 3) {                                      /* Read values from file      */

        std::cout << "[PRODUCER] FILE READ: Start read from file...\n";

        std::vector<std::vector<uint8_t>>csv_data;
        try {
            std::string fname = inputs.file_name;
            csv_data = read_csv(fname, inputs.columns);
        }
        catch (const std::exception& e) {
            std::cerr << "[PRODUCER]: Error reading csv" << e.what();
            return;
        };
        auto start_total = std::chrono::high_resolution_clock::now();
        
        int cols = csv_data[0].size();
        std::cout << "[PRODUCER] FILE READ Cols = " << cols << std::endl;
            
        for (auto row : csv_data) {
            for (size_t i = 0; i + 1 <cols ; i += 2) {
                auto start = std::chrono::high_resolution_clock::now();

                // 1. Read values from csv
                int val1 = row[i];
                int val2 = row[i + 1];

                {
                    // 2. Push these two values 
                    DataPair pair{ val1, val2 };
                    shared_buffer.push(pair);

                }

                auto end = std::chrono::high_resolution_clock::now();

                auto duration = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start);

                if (duration.count() < inputs.nanoseconds) {                                           /* Sleep for remaining time of T         */
                    std::chrono::nanoseconds sleep_duration(inputs.nanoseconds - duration.count());
                    //std::this_thread::sleep_for(sleep_duration);

#if 1
                    do {
                        // busy-wait until the desired duration passes
                    } while (std::chrono::high_resolution_clock::now() - start < sleep_duration);

#else
                    //sleep_ns_busy(inputs.nanoseconds);

                    const uint64_t target_cycles = static_cast<uint64_t>(inputs.nanoseconds * cpuGHz);
                    while (rdtsc() - start_rdtsc < target_cycles) {
                        _mm_pause(); // small CPU-friendly wait
                    }
                    start_rdtsc += target_cycles;
#endif
                }

                iterations++;
            }
        }
        

        auto end_total = std::chrono::high_resolution_clock::now();

        // Calculate total duration 
        auto duration_total = std::chrono::duration_cast<std::chrono::nanoseconds>(end_total - start_total);
        std::cout << "[PRODUCER] FILE READ END: average_duration= " << duration_total.count() / iterations <<
                        " Iterations= " << iterations  << "Target Timeout= "<< inputs.nanoseconds << std::endl;
        {
            shared_buffer.set_exit_flag(true);                  /* Signal consumer thread to stop       */
        }

        return;
    
    }
    
    /******************************************** END OF FILE READ ********************************************/


    auto start_total = std::chrono::high_resolution_clock::now();

    while (true) {
        auto start = std::chrono::high_resolution_clock::now();
#if 0
        uint64_t start_rdtsc = rdtsc();                                                       /* For light weight sleep */
#endif
        // 1. Generate two random values 
        int val1 = get_random_value();
        int val2 = get_random_value();

        {
            // 2. Push these two values 
            DataPair pair{ val1, val2 };
            shared_buffer.push(pair);

        }                                                                                                      

        auto end = std::chrono::high_resolution_clock::now();

        // Calculate duration of this iteration
        auto duration = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start);
        if (duration.count() > inputs.nanoseconds && iterations > 1000) {                   /* Timeout if loop takes longer than T      */
            timeout_count++;
#if DEBUG_MODE == 1

            if (timeout_count % 10000 == 0) {
                std::cout << "[PRODUCER] Timeout : " << duration.count() << "ns " 
                    << "Timeout count : " << timeout_count 
                    << std::endl;

            }
#endif
        }
        if (duration.count() < inputs.nanoseconds) {                                           /* Sleep for remaining time of T         */
            std::chrono::nanoseconds sleep_duration(inputs.nanoseconds - duration.count() + SLEEP_TUNE);
            
#if 1
            do {
                // busy-wait until the desired duration passes
            } while (std::chrono::high_resolution_clock::now() - start < sleep_duration);
#else
            sleep_ns_busy(inputs.nanoseconds - 100);
            const uint64_t target_cycles = static_cast<uint64_t>(inputs.nanoseconds * cpuGHz);
            while (rdtsc() - start_rdtsc < target_cycles) {
                _mm_pause(); // small CPU-friendly wait
            }
            start_rdtsc += target_cycles;
#endif
        }

#if DEBUG_MODE == 1
        iterations++;                                               /* For testing                          */
        if (inputs.test_mode && iterations > inputs.iterations) {
            {
                shared_buffer.set_exit_flag(true);                  /* Signal consumer thread to stop       */
            }
            break;
        }
#endif
    }
#if DEBUG_MODE == 1
    auto end_total = std::chrono::high_resolution_clock::now();
    auto duration_total = std::chrono::duration_cast<std::chrono::nanoseconds>(end_total - start_total);
    std::cout << "[PRODUCER] END: Timeout_count=" << timeout_count<< "iterations= "<< iterations << " Average duration= " << duration_total.count() / iterations << std::endl;
#endif
    return;
}


// --- Thread 2: Consumer --- 
template <typename T, std::size_t N>
void consumer_thread(RingBuffer<T, N>& shared_buffer, const
    GlobalInputs inputs) {

    std::cout << "[CONSUMER] Starting Filter & Threshold Block.\n";
    std::cout << "\n--- Processing Output (Threshold: " << inputs.threshold << ") ---\n";

    RingBuffer<uint8_t, 1024>input_values;                              /* To push the input values from the shared buffer                      */
    RingBuffer<DataPair, 1024>consumer_shared_buffer;                   /* To store the final threshold output with the input element as a pair */


    input_values.set_global_input(inputs);

    // std::vector<long> filtered_outputs;
    // std::vector<bool> threshold_outputs;
    std::chrono::duration<double, std::nano> total_duration(0);         /*  To store total duration */
    int retry_count = 0;
    int iterations = 0;
    int timeout_count = 0;
    try {
        while (true) {

            auto start = std::chrono::high_resolution_clock::now();

            try {

               
                while (true) {                                          /* Wait until 2 values are read  */
                    auto data = shared_buffer.pop();
                    if (data) {
                        input_values.push_fast(data->a);
                        input_values.push_fast(data->b);
                        break;
                    }
#if 1
                    else {
#if 0
                        std::chrono::nanoseconds sleep_duration(100);                   /* Wait for 100 ns*/
                        auto sleep_start = std::chrono::high_resolution_clock::now();

                        do {
                            // busy-wait until the desired duration passes
                        } while (std::chrono::high_resolution_clock::now() - sleep_start < sleep_duration);

#endif

                        {   
                            const auto exit_flag = shared_buffer.get_exit_flag();       /* Exit consumer thread if signalled from producer */
                            if (exit_flag) {
#if DEBUG_MODE == 1
                               {
                                    printf("[CONSUMER] END: Total iterations=%-5d Average duraton=[%lld] ns\n",
                                        iterations,
                                        //static_cast<long long>(duration.count()),
                                        static_cast<long long>(total_duration.count() / iterations));
                               }
#endif
                                std::cout << "[CONSUMER] exit signal received from producer..." << std::endl;
                                return;
                            }
                        }

                        continue;
                    }
#endif


                }
               
                
               
            }
            catch (const std::exception& e) {
                std::cerr << "[CONSUMER] ERROR Pushing data: " << e.what() << '\n';
                break;
            }
            
            if (input_values.size_fast() < 9) {
                continue;
            }
           
            /* start applying filter window if 9 or more elements are reached */
            try {
                for(; input_values.size_fast() >= 9; )
                {
                    double filter_output;
                    uint8_t filter_element=0;
                    bool result = input_values.apply_filter_window(filter_output, filter_element);               /* Oldest value will be popped here                                */
                    if (!result) {
                        throw  std::runtime_error("[CONSUMER] Filter window apply failed!");
                    }
                    DataPair pair;
                    pair.a = filter_element;

                    if (filter_output >= inputs.threshold) {
                        pair.b = 1;
                    }
                    else {
                        pair.b = 0;

                    }
                    consumer_shared_buffer.push(pair);                                                             /* Pushes the filter element and threshold output for downstream */


                }
                iterations++;                                                                                       /* For calculating average duration   */
                auto end = std::chrono::high_resolution_clock::now();

                // Calculate duration of this iteration
                auto duration = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start);
                if (duration.count() > inputs.nanoseconds) {
                    timeout_count++;
                }
                total_duration += duration;
            }
            catch (const std::exception& e) {
                std::cerr << "[CONSUMER] ERROR: " << e.what() << '\n';
                break;
            }
#if DEBUG_MODE == 1
            if (iterations % 1000000 == 0) {
                printf("[CONSUMER] Loop: [%-5d] --- Average duraton[%lld] ns timeout_count[%d] \n",
                    iterations,
                    //static_cast<long long>(duration.count()),
                    static_cast<long long>(total_duration.count() / iterations),
                    timeout_count);
            }
#endif
            
        }

#if DEBUG_MODE == 1
        long long avg_time = total_duration.count() / iterations;
        std::cout << "[CONSUMER] average duration= " << avg_time << " Iterations ="<< iterations << " timeout_count= " << timeout_count << std::endl;
        if (avg_time > inputs.nanoseconds) {
            printf("[CONSUMER] Time constraint failed: Average time=%lld Required time: %llu\n", avg_time, inputs.nanoseconds);
        }
#endif

    }catch (const std::exception& e) {
        std::cerr << "[CONSUMER] Error: " << e.what() << '\n';
        
    }

}


#ifndef GENERATE_CSV_MODE
// --- Main Function --- 
int main() {


    int test_mode;
    GlobalInputs inputs;
    std::string file_name;
    

    std::cout << "Enter a  mode:" << std::endl;
    std::cout << "For generate data and run     - 0" << std::endl;
    std::cout << "For unit-tests                - 1" << std::endl;
    std::cout << "For fixed iteration test      - 2" << std::endl;
    std::cout << "For read from file and run    - 3" << std::endl;

    std::cin >> test_mode;

    if (test_mode < 0 || test_mode > 4) {
        std::cout << "Invalid  mode: " << test_mode << std::endl;
        return -1;
    }

    if (test_mode == 1) {                               /* Run unit tests                   */ 
        bool result = unit_test();
        if (!result) {

            std::cout << "Unit tests failed..!\n";
            return -1;
        }else{
            std::cout << "Unit tests Success..!\n";
            return 0;
        }
        
    }
    if (test_mode == 2) {                               /* Run for a fixed no of iterations  */
        inputs.test_mode = 2;
        std::cout << "Running with default iterations : ["<< inputs.iterations << "]" << std::endl;

    }
    if (test_mode == 3) {
        inputs.test_mode = 3;

        std::cout << "Enter file name:" << std::endl;
        std::cin >> file_name ;

        std::ifstream file(file_name);
        if (!file.is_open()) {
            std::cout << "Invalid file name. Exiting..." << std::endl;
            return -1;
        }
        inputs.file_name = file_name;
        file.close();


    }
    inputs.test_mode = test_mode;


    // --- User Input Handling --- 
    std::cout << "Enter the number of columns "; 
    std::cin >> inputs.columns;

    if (inputs.columns % 2 != 0) {
        std::cout << "ERROR: number of columns must be even. Exiting...";
        return -1;
    }

    std::cout << "Enter the wait time (in nanoseconds) for producer : "; 
    std::cin >> inputs.nanoseconds;

    if (inputs.nanoseconds < 500) {
        std::cout << "ERROR: Wait time must be >=500 ns. Exiting...";
        return -1;
    }


    std::cout << "Enter the threshold value (0-255): ";
    std::cin >> inputs.threshold;

    if (inputs.threshold > 255 || inputs.threshold < 0) {
        std::cout << "ERROR: Threshold value must be between 0-255. Exiting...";
        return -1;

    }

    // --- Thread Setup --- 
    RingBuffer<DataPair, BUFFER_CAPACITY> shared_buffer;

    // Create the two threads 
    std::thread producer(producer_thread<DataPair, BUFFER_CAPACITY>, std::ref(shared_buffer),
        std::ref(inputs));
    std::thread consumer(consumer_thread<DataPair, BUFFER_CAPACITY>, std::ref(shared_buffer),
        std::ref(inputs));

    HANDLE handle_producer = (HANDLE)producer.native_handle();
    HANDLE handle_consumer = (HANDLE)consumer.native_handle();

    try {
        // Set thread priority to high
        if (!SetThreadPriority(handle_producer, THREAD_PRIORITY_HIGHEST) ||
            !SetThreadPriority(handle_consumer, THREAD_PRIORITY_HIGHEST)) {
            std::cerr << "Failed to set thread priority! Error: " << GetLastError() << "\n";
        }
        else {
            std::cout << "Priority set to HIGH.\n";
        }

        // Pin PRODUCER to CPU 0 (first core)
        DWORD_PTR mask = 1 << 0; // core 0
        DWORD_PTR result = SetThreadAffinityMask(handle_producer, mask);
        if (result == 0) {
            std::cerr << "[PRODUCER] Failed to set  affinity\n";
        }
        // Pin CONSUMER to CPU 1 (second core)
        mask = 1 << 1; // core 1
        result = SetThreadAffinityMask(handle_consumer, mask);
        if (result == 0) {
            std::cerr << "[CONSUMER] Failed to set  affinity\n";
        }
    }
    catch (const std::exception& e) {
        std::cout << "ERROR: setting cpu values failed:" << e.what() << std::endl;
        return -1;
    }
    // The main thread waits for the other threads to finish (will be never, due to the infinite loop)
    // We use a try-catch block to handle potential exceptions gracefully.
    try {
        producer.join();
        consumer.join();
    }
    catch (const std::exception& e) {
        std::cerr << "An exception occurred: " << e.what() << '\n';
    }

    return 0;
}
#else

int main() {

    GlobalInputs g_inputs;
    int rows = 0, cols = 0, threshold_value = 0;;
    std::cout << "Enter rows" << std::endl;
    std::cin >> rows;
    std::cout << "Enter cols" << std::endl;
    std::cin >> cols;
    std::cout << "Enter threshold" << std::endl;
    std::cin >> threshold_value;

    std::string file_name = "test_case.csv";
#if 1
    try {
        generate_csv(file_name, rows, cols);
    }
    catch (const std::exception& e) {
        std::cerr << "Error generating csv" << e.what();
    }
#endif

    std::ifstream file(file_name);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file for reading.\n";
        return -1;
    }

    std::vector<std::vector<uint8_t>>csv_data;
    try {
        csv_data = read_csv(file_name, rows);
    }
    catch (const std::exception& e) {
        std::cerr << "Error reading csv" << e.what();
    };

    std::ofstream file_filtered("filtered.csv");
    if (!file_filtered.is_open()) {
        std::cerr << "Error: Could not open file for writing filtered output.\n";
        return -1;
    }
    std::queue<uint8_t> queue;

    for (auto row : csv_data) {

        for (auto element : row) {
            queue.push(element);


            if (queue.size() >= 9) {
                while (queue.size() >= 9) {
                    double scalar_sum = 0.0;
                    for (int i = 0; i < 9; i++) {
                        if (i == 4) {
                            file_filtered << static_cast<int>(queue.front());
                        }
                        scalar_sum += queue.front() * g_inputs.filter_window[i];
                    }
                    file_filtered << ",";
                    file_filtered << scalar_sum;
                    file_filtered << ",";

                    if (scalar_sum > threshold_value) {
                        file_filtered << "1";
                    }
                    else {
                        file_filtered << "0";

                    }
                    file_filtered << "\n";
                    queue.pop();
                }
            }
        }
    }

}


#endif