/**
 * @file test_case.hpp
 * @brief header includes for various test cases.
 * @author
 *   Anugrah
 * @date
 *   2025-10-21
 */
#pragma once
#include <iostream>
#include <fstream>
#include <vector>
#include <random>
#include <sstream>
#include <string>

#include "main.hpp"
#include "ring_buffer.hpp"


/*
* @breif  Generates a csv file with random numbers of rows, columns in range 0 - 255. 
* @param filename - name of the file to be generated
* @param rows     - number of rows to be generated
* @param cols     - number of columns to be generated (should be even)
*
*/
void generate_csv(const std::string& filename, int rows, int cols);

/*
* @breif  Reads the next row from the file and returns it
* @param  filename - name of the file to be generated
* @param  row_len  - length of each row to be read (no of columns)
* @return csv_data - vector of rows and columns of csv data
*/
std::vector<std::vector<uint8_t>> read_csv(std::string& file_name, int row_len);

/** Test case 1:
* @breif   Testing the ring buffer by storing values from random number generator
*    and storing the same values inside an array and comparing them
* @return 0 if success
*/
int test_case_1();

/** Test Case 2 
* @breif	Generate random values and store it to a csv fiile.
*			Then read it back and run the producer-consumer threads
* @return 0 if success
*/
int test_case_2();

/** Test Case 3
* @breif Tests the Consumer thread for fixed iterations and check average time per cycle
* @note Reads data from a file. No sleep is added between cycles
*/
int test_case_3();



/** 
* @breif    Tests all the test cases
* @return 0 if success
*/
int unit_test();
