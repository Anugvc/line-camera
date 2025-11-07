### Data Generation / Filter & Threshold Block Usage

** In project properties, under C++
	-- Enable C++ 17
	-- In optimizations, enable O2
	-- In Code generation, set Basic Runtime Checks to Default

** For reference, Here is the full compilation command:
-- /JMC /permissive- /ifcOutput "x64\Debug\" /GS /W3 /Zc:wchar_t /ZI /Gm- /O2 /sdl /Fd"x64\Debug\vc143.pdb" /Zc:inline /fp:precise /D "_DEBUG" /D "_CONSOLE" /D "_UNICODE" /D "UNICODE" /errorReport:prompt /WX- /Zc:forScope /Gd /MDd /std:c++17 /FC /Fa"x64\Debug\" /EHsc /nologo /Fo"x64\Debug\" /Fp"x64\Debug\CynLr-eval_1.pch" /diagnostics:column

** There are 4 modes to run:
	-- 0: Generate data and run filter block
	-- 1: Run Unit tests
	-- 2: Run for a fixed iterations (Value taken from GlobalInputs structure)
	-- 3: Read data from file and run Filter & Threshold Block

** Expected output for mode 0 can be found in mode_0.log

** Unit tests:
	-- Test case 1: Testing the ring buffer by storing values from random number generator and
	   storing the same values inside an array and comparing the filtered output from both calculated separately

	-- Test case 2: Tests the data generation blocks by running for fixed iterations with minimum cycle time (500 ns)
	   And compares the actual average time taken.

	-- Test case 3: Tests the consumer thread for a fixed iterations and check the average cycle time is meeting the target

** GENERATE_CSV_MODE macro can be enabled in globals.hpp to generate csv files for testing (Commented by default).
    It will also generate precomputed filter & threshold output in another file for the same input.

** Sample input file is added as test_case.csv
   Filtered ouput for test_case.csv is stored as filtered.csv - Format: <<<filter_input,filter_output,threshold_output\n>>>>