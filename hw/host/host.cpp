/*
 * Copyright 2019 Xilinx, Inc.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
/*
 * Modified by Rares Ifrim (2023)
 */

#include "xcl2.hpp"
#include <ap_int.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <new>
#include <algorithm>
#include <cstdlib>
#include <iterator>
#include <string>
#include <thread>
#include <unistd.h>
#include <iomanip>

// This extension file is required for stream APIs
#include "CL/cl_ext_xilinx.h"

#include <sys/time.h>

inline int tvdiff(struct timeval *tv0, struct timeval *tv1)
{
	return (tv1->tv_sec - tv0->tv_sec) * 1000000 + (tv1->tv_usec - tv0->tv_usec);
}

#define TEST_RUNS 10
// pub key is the same for all tests
const ap_uint<512> pub_key = ap_uint<512>("0xc7b15d2bdf22b4351ecd30e7eedf120124496a68b2280018ca817d1786f191b4b5b5025f28b9dc46339f0c342dceec5f7f36e3ef77e0336657d5c215975368fe");

void init_data(std::vector<ap_uint<512>> &inputs,
			   std::vector<ap_uint<128>> &msgLen,
			   std::vector<ap_uint<64>> &msg,
			   std::vector<ap_uint<8>> &output)
{

	std::ifstream myfile("output-cpu.txt");
	if (myfile.is_open())
	{ // always check whether the file is open
		for (int k = 0; k < TEST_RUNS; k++)
		{
			std::string mystring;
			// read msg to verify
			myfile >> mystring;
			unsigned int n = 0;
			ap_uint<64> txt = 0;
			for (int j = 0; j < mystring.length(); j++)
			{
				if (n == 0)
					txt = 0;
				txt.range(7 + 8 * n, 8 * n) = (unsigned)mystring[j];
				n++;
				if (n == 8)
				{
					msg.push_back(txt);
					n = 0;
				}
			}
			if (n != 0)
			{
				msg.push_back(txt);
			}
			msgLen.push_back(ap_uint<128>(mystring.length()));

			// read signature to verify
			// first will be the digest so we can skip it
			myfile >> mystring;
			myfile >> mystring;
			// signature
			inputs.push_back(ap_uint<512>(("0x" + mystring).data(), 16));
			// public key
			// same for all tests
			inputs.push_back(pub_key);

			// lastly read the expected output
			myfile >> mystring;
			output.push_back(mystring[0] - 48); // result can be either 0 or 1 so we substract 30 from the char
		}
	}
}

bool verify(ap_uint<8> *results, std::vector<ap_uint<8>> expected_results)
{
	bool match = true;
	for (int i = 0; i < TEST_RUNS; i++)
	{
		std::cout << results[i];
		if (results[i] != expected_results[i])
		{
			match = false;
		}
	}
	std::cout << std::endl
			  << "TEST " << (match ? "PASSED" : "FAILED") << std::endl;
	return match;
}

int test(const char *argv)
{

	// Read FPGA binary file
	auto binaryFile = argv;

	std::vector<ap_uint<512>> input;
	std::vector<ap_uint<64>> msg;
	std::vector<ap_uint<128>> msglen;
	std::vector<ap_uint<8>> output;

	init_data(input, msglen, msg, output);

	struct timeval start_time, end_time;

	cl_int err;

	std::vector<cl::Device> devices = xcl::get_xil_devices();
	cl::Device device = devices[0];

	// Creating Context and Command Queue for selected Device
	cl::Context context(device, NULL, NULL, NULL, &err);

	cl::CommandQueue q(context, device, CL_QUEUE_OUT_OF_ORDER_EXEC_MODE_ENABLE | CL_QUEUE_PROFILING_ENABLE, &err);

	std::string devName = device.getInfo<CL_DEVICE_NAME>();
	printf("Found Device=%s\n", devName.c_str());

	cl::Program::Binaries xclBins = xcl::import_binary_file(binaryFile);
	devices.resize(1);

	cl::Program program(context, devices, xclBins, NULL, &err);

	cl::Kernel read_kernel(program, "secp256k1_read", &err);
	cl::Kernel write_kernel(program, "secp256k1_write", &err);
	cl::Kernel hash_kernel(program, "secp256k1_sha3", &err);

	std::cout << "kernel has been created" << std::endl;

	std::cout << "Running secp256k1 Verify with " << TEST_RUNS << " elements" << std::endl;

	// Allocate Buffer in Global Memory
	// Buffers are allocated using CL_MEM_USE_HOST_PTR for efficient memory and
	// Device-to-host communication

	cl::Buffer buffer_output(context,
							 CL_MEM_ALLOC_HOST_PTR, // CL_MEM_WRITE_ONLY,
							 sizeof(ap_uint<8>) * TEST_RUNS, NULL);

	cl::Buffer buffer_input(context,
							CL_MEM_ALLOC_HOST_PTR, // CL_MEM_READ_ONLY,
							sizeof(ap_uint<512>) * TEST_RUNS * 2, NULL);

	cl::Buffer buffer_msg(context,
						  CL_MEM_ALLOC_HOST_PTR, // CL_MEM_READ_ONLY,
						  sizeof(ap_uint<64>) * msg.size(), NULL);

	cl::Buffer buffer_msglen(context,
							 CL_MEM_ALLOC_HOST_PTR, // CL_MEM_READ_ONLY,
							 sizeof(ap_uint<128>) * TEST_RUNS, NULL);

	read_kernel.setArg(0, buffer_input);
	read_kernel.setArg(2, TEST_RUNS * 2);
	write_kernel.setArg(1, buffer_output);
	write_kernel.setArg(2, TEST_RUNS);
	hash_kernel.setArg(0, (unsigned int)TEST_RUNS);
	hash_kernel.setArg(1, (unsigned long)msg.size());
	hash_kernel.setArg(2, buffer_msg);
	hash_kernel.setArg(3, buffer_msglen);

	ap_uint<512> *ptr_input = (ap_uint<512> *)q.enqueueMapBuffer(buffer_input, CL_TRUE, CL_MAP_WRITE, 0, sizeof(ap_uint<512>) * TEST_RUNS * 2, NULL, NULL, &err);
	ap_uint<128> *ptr_msglen = (ap_uint<128> *)q.enqueueMapBuffer(buffer_msglen, CL_TRUE, CL_MAP_WRITE, 0, sizeof(ap_uint<128>) * TEST_RUNS, NULL, NULL, &err);
	ap_uint<64> *ptr_msg = (ap_uint<64> *)q.enqueueMapBuffer(buffer_msg, CL_TRUE, CL_MAP_WRITE, 0, sizeof(ap_uint<64>) * msg.size(), NULL, NULL, &err);
	ap_uint<8> *ptr_result = (ap_uint<8> *)q.enqueueMapBuffer(buffer_output, CL_TRUE, CL_MAP_READ, 0, sizeof(ap_uint<8>) * TEST_RUNS, NULL, NULL);

	std::copy(input.begin(), input.end(), ptr_input);
	std::copy(msglen.begin(), msglen.end(), ptr_msglen);
	std::copy(msg.begin(), msg.end(), ptr_msg);

	std::cout << "kernel start------" << std::endl;
	std::cout << "Copying data..." << std::endl;
	gettimeofday(&start_time, 0);
	q.enqueueMigrateMemObjects({buffer_input, buffer_msg, buffer_msglen}, 0 /* 0 means from host*/);
	q.finish();

	std::cout << "Launching Kernel..." << std::endl;
	q.enqueueTask(read_kernel);
	q.enqueueTask(hash_kernel);
	q.enqueueTask(write_kernel);
	q.finish();

	std::cout << "Getting Results..." << std::endl;
	q.enqueueMigrateMemObjects({buffer_output}, CL_MIGRATE_MEM_OBJECT_HOST);
	q.finish();

	gettimeofday(&end_time, 0);
	std::cout << "kernel end------" << std::endl;

	std::cout << "Execution time " << tvdiff(&start_time, &end_time) / 1000.0 << "ms" << std::endl;

	// Compare the device results with software results
	bool match = verify(ptr_result, output);

	return (match ? EXIT_SUCCESS : EXIT_FAILURE);
}

int main(int argc, const char *argv[])
{
	if (argc != 2)
	{
		std::cout << "Usage: " << argv[0] << " <XCLBIN File>" << std::endl;
		return EXIT_FAILURE;
	}
	test(argv[1]);
	return 0;
}
