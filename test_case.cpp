/**
 * @file test_case.cpp
 * @brief Definitions for various test cases.
 * @author
 *   Anugrah
 * @date
 *   2025-10-21
 */

#include "test_case.hpp"


template <typename T, std::size_t N>
extern void consumer_thread(RingBuffer<T, N>& shared_buffer, const GlobalInputs inputs);

void generate_csv(const std::string& filename, int rows, int cols) {
    std::ofstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file for writing.\n";
        return;
    }

    // Generate random values and store it in to file
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < cols; ++j) {
            uint8_t val = get_random_value();
            file << static_cast<int>(val);  // Convert to int before writing
            if (j < cols - 1) file << ",";
        }
        file << "\n";
    }

    file.close();
    std::cout << " Data written successfully to " << filename << "\n";
}

inline std::string trim(const std::string& s) {
    std::string result = s;
    result.erase(result.begin(), std::find_if(result.begin(), result.end(),
        [](unsigned char ch) { return !std::isspace(ch); }));
    result.erase(std::find_if(result.rbegin(), result.rend(),
        [](unsigned char ch) { return !std::isspace(ch); }).base(), result.end());
    return result;
}

std::vector<std::vector<uint8_t>> read_csv(std::string& file_name, int row_len) {


    std::vector<std::vector<uint8_t>> csv_data;
    std::string line;

    std::ifstream file(file_name);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file for reading.\n";
        return csv_data;
    }

    while (std::getline(file, line)) {
        std::stringstream ss(line);
        std::string value;
        std::vector<uint8_t> row_vector;
        row_vector.reserve(row_len);

        try {
            while (std::getline(ss, value, ',')) {
                value = trim(value);  // remove spaces/newlines

                if (!value.empty()) {
                    // Convert string to int
                    int tmp = std::stoi(value);
                    if (tmp < 0 || tmp > 255) {
                        std::cout << "line String: " << line << std::endl;
                        std::cout << "value String: " << value
                            << " tmp = " << tmp << std::endl;
                        throw std::out_of_range("Value out of uint8_t range");
                    }
                    row_vector.push_back(static_cast<uint8_t>(tmp));
                }
            }

            if (!row_vector.empty()) {
                csv_data.push_back(std::move(row_vector));
            }
        }
        catch (const std::exception& e) {
            std::cerr << "Error reading CSV line: " << e.what() << std::endl;
        }
    }
    file.close();
    return  csv_data;

}


/* Test case 1:
    Testing the ring buffer by storing values from random number generator
    and storing the same values inside an array and comparing the 
    filtered output from both calculated separately
    [Scalar array] <==> [RingBuffer]
*/
int test_case_1(){

    RingBuffer<uint8_t, BUFFER_CAPACITY>input_values;
    std::deque<int> dq;

    GlobalInputs inputs;
    long long iterations = 0;
    std::cout << "\n\n****************************** Starting Test Case 1 ***************************\n";

    for (int loop_num = 0; loop_num < inputs.iterations; loop_num++) {

        int val1 = get_random_value();
        int val2 = get_random_value();
        dq.push_back(val1);
        dq.push_back(val2);
        input_values.push_fast(val1);
        input_values.push_fast(val2);


        double ring_buffer_scalar_final = 0;
        double array_scalar_final = 0;
        try {
            while (input_values.size_fast() >= 9 && dq.size() >= 9) {
                double filter_output;
                uint8_t  filter_key = 0;
                bool result = input_values.apply_filter_window(filter_output, filter_key);               /* Oldest value will be popped here  */
                if (!result) {
                    std::cout << "ERROR!" << std::endl;
                    throw  std::runtime_error("Filter window apply failed!");
                }

                ring_buffer_scalar_final = filter_output;     /* Store filtered result */
                bool final_output = ring_buffer_scalar_final >= inputs.threshold ? true : false;
                iterations++;
                /***********************************************************************************************/
                double second_scalar_sum = 0;
                for (int i = 0; i < 9; i++) {
                    double dot_product = dq[i] * inputs.filter_window[i];
                    second_scalar_sum += dot_product;
                }
                dq.pop_front(); /* Deletes the oldest element */
                if (second_scalar_sum != ring_buffer_scalar_final) {
                    printf("Test case 1 failed[%d]: array_scalar = %f ring_buffer_scalar = %f\n", loop_num, second_scalar_sum, ring_buffer_scalar_final);
                    return -1;
                }
            }
        }
        catch (const std::exception& e) {
            std::cerr << "Consumer Error: " << e.what() << '\n';
            return -1;
        }



    }
    std::cout << "[TEST CASE 1] END ---- iterations = " << iterations << std::endl;

    return 0;

}




/** Test Case 2 
* @breif Tests the Data generation logic for fixed iterations and check average time per cycle with 500 ns iteration time
* 
*/
int test_case_2() {

    int rows = 10000000;
    int cols = 6;
    long long iterations = 1;
    long long timeout_count = 0;
    int nanoseconds = 500;          /* 500 nanoseconds */

    RingBuffer<DataPair, BUFFER_CAPACITY> shared_buffer;
    std::cout << "\n\n****************************** Starting Test Case 2 ***************************\n";

#if 1
    try {
        
        int timeout_count = 0;

        auto start_total = std::chrono::high_resolution_clock::now();

        for (int i = 0; i < rows; i++) {                                /* Iterate number of rows                      */    
            for (int j = 0; j + 1 < cols; j += 2) {                     /* Iterate 2 elements at a time per column     */
                auto start = std::chrono::high_resolution_clock::now();

                int val1 = get_random_value();
                int val2 = get_random_value();
                 
                {
                    // 2. Push these two values 
                    DataPair pair{ val1, val2 };
                    shared_buffer.push(pair);

                }
                iterations++;
                auto end = std::chrono::high_resolution_clock::now();
                auto duration= std::chrono::duration_cast<std::chrono::nanoseconds>(end- start);
                if (duration.count() > nanoseconds) {
                    timeout_count++;
                    if (timeout_count % 10000 == 0) {
                        std::cout << "[PRODUCER TEST] timeout: " << duration.count() << "count: " << timeout_count << std::endl;
                    }
                }
            }
        }
        auto end_total = std::chrono::high_resolution_clock::now();


        auto duration_total = std::chrono::duration_cast<std::chrono::nanoseconds>(end_total - start_total);

        long long avg_time = duration_total.count() / iterations;
        std::cout << "[PRODUCER TEST] END average duration= " << avg_time << "ns.. Iteration=" << iterations  <<  " timeout count= " << timeout_count << std::endl;
              

    }
    catch (const std::exception& e) {
        std::cerr << "[PRODUCER TEST] An exception occurred: " << e.what() << '\n';
        return -1;
    }

#endif

    return 0;
}


/** Test Case 3
* @breif Tests the Consumer thread for fixed iterations and check average time per cycle
* @note Reads data from a file. No sleep is added between cycles
*/
int test_case_3() {

    GlobalInputs inputs;

    RingBuffer<DataPair, BUFFER_CAPACITY>shared_buffer;          /* For simulating producer      */
    RingBuffer<uint8_t, BUFFER_CAPACITY>input_values;            /* For consumer                 */

    shared_buffer.set_global_input(inputs);

    // std::vector<long> filtered_outputs;
    // std::vector<bool> threshold_outputs;
    std::chrono::duration<double, std::nano> total_duration(0);    /*  To store total duration  */
    int retry_count = 0;
    int iterations = 0;
    int timeout_count = 0;

    std::thread consumer(consumer_thread<DataPair, BUFFER_CAPACITY>, std::ref(shared_buffer),
        std::ref(inputs));


    HANDLE handle_consumer  = (HANDLE)consumer.native_handle();

    std::cout << "\n\n****************************** Starting Test Case 3 ***************************\n";

    try {
        // Set thread priority to high
        if (!SetThreadPriority(handle_consumer, THREAD_PRIORITY_HIGHEST)) {
            std::cerr << "Failed to set thread priority! Error: " << GetLastError() << "\n";
        }
        else {
            std::cout << "Priority set to HIGH.\n";
        }

        // Pin CONSUMER to CPU 0 (first core)
        DWORD_PTR mask = 1 << 0; // core 0
        DWORD_PTR result = SetThreadAffinityMask(handle_consumer, mask);
        if (result == 0) {
            std::cerr << "[CONSUMER] Failed to set  affinity\n";
        }
       
    }
    catch (const std::exception& e) {
        std::cout << "ERROR: setting cpu values failed:" << e.what() << std::endl;
        return -1;
    }
    auto start = std::chrono::high_resolution_clock::now();

    
    try {                                                                                                   /* Simulate Producer Thread here               */
        for (int i = 0; i < inputs.iterations; i++) {                                                          
            int val1 = get_random_value();
            int val2 = get_random_value();

            {
                // 2. Push these two values 
                DataPair pair{ val1, val2 };
                shared_buffer.push(pair);

            }
            iterations++;
        }
    }
    catch(const std::exception& e){
        std::cout << "[CONSUMER TEST] ERROR: " << e.what() << std::endl;
    }

    {
        shared_buffer.set_exit_flag(true);                                                                  /* Signal consumer thread to stop       */
    }
    

    // The main thread waits for the other threads to finish (will be never, due to the infinite loop)
    // We use a try-catch block to handle potential exceptions gracefully.
    try {
        consumer.join();
    }
    catch (const std::exception& e) {
        std::cerr << "An exception occurred: " << e.what() << '\n';
    }

    auto end = std::chrono::high_resolution_clock::now();

    // Calculate duration
    auto duration = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start);
    std::cout << "[CONSUMER TEST] END: iterations= " << iterations << " Average duration= " << duration.count() / iterations << " ns..." << std::endl;


    return 0;
}




int unit_test() {

    bool pass = true;
    int result = test_case_1();
    if (result < 0) {
        printf("Test case 1 Failed!\n");
        pass = false;
    }
    else {
        printf("Test Case 1 Success!\n");
    }

    result = test_case_2();
    if (result < 0) {
        printf("Test case 2 Failed!\n");
        pass = false;
    }
    else {
        printf("Test Case 2 Success!\n");
    }

    result = test_case_3();
    if (result < 0) {
        printf("Test case 3 Failed!\n");
        pass = false;
    }
    else {
        printf("Test Case 3 Success!\n");
    }

   

    return pass;
}