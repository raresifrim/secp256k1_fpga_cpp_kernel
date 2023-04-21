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
#include <boost/algorithm/hex.hpp>

// This extension file is required for stream APIs
#include "CL/cl_ext_xilinx.h"

#include <sys/time.h>

inline int tvdiff(struct timeval *tv0, struct timeval *tv1)
{
	return (tv1->tv_sec - tv0->tv_sec) * 1000000 + (tv1->tv_usec - tv0->tv_usec);
}

#define TEST_RUNS 18060
// pub key is the same for all tests
std::string pub_key = "c7b15d2bdf22b4351ecd30e7eedf120124496a68b2280018ca817d1786f191b4b5b5025f28b9dc46339f0c342dceec5f7f36e3ef77e0336657d5c215975368fe";

void init_data(std::vector<unsigned char> &signature,
			   std::vector<unsigned char> &pubkey,
			   std::vector<unsigned int> &msgLen,
			   std::vector<unsigned char> &msg,
			   std::vector<unsigned char> &output)
{

	std::ifstream myfile("output-cpu.txt");
	if (myfile.is_open())
	{ // always check whether the file is open
		for (int k = 0; k < TEST_RUNS; k++)
		{
			std::string mystring;
			// read msg to verify
			myfile >> mystring;
			msgLen.push_back((unsigned int)mystring.length());
			std::vector<unsigned char> myvector(mystring.begin(), mystring.end());
			if(msg.size())
				msg.insert(msg.end(),myvector.begin(),myvector.end());
			else
				msg = myvector;
			
			// read signature to verify
			// first will be the digest so we can skip it
			myfile >> mystring;
			myfile >> mystring;
			// signature
			std::vector<unsigned char> bytes;
			boost::algorithm::unhex(mystring.begin(), mystring.end(), std::back_inserter(bytes));
			if(signature.size())
				signature.insert(signature.end(),bytes.begin(),bytes.end());
			else
				signature = bytes;
			// public key
			// same for all tests
			bytes.clear();
			boost::algorithm::unhex(pub_key.begin(), pub_key.end(), std::back_inserter(bytes));
			if(pubkey.size())
				pubkey.insert(pubkey.end(),bytes.begin(),bytes.end());
			else
				pubkey = bytes;

			// lastly read the expected output
			myfile >> mystring;
			output.push_back(mystring[0] - 48); // result can be either 0 or 1 so we substract 30 from the char
		}
	}
}

bool verify(unsigned char *results, std::vector<unsigned char> expected_results)
{
	bool match = true;
	for (int i = 0; i < TEST_RUNS; i++)
	{
		//std::cout << (unsigned int)results[i];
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

	std::vector<unsigned char> signature;
	std::vector<unsigned char> pubkey;
	std::vector<unsigned char> msg;
	std::vector<unsigned int> msglen;
	std::vector<unsigned char> output;

	init_data(signature, pubkey, msglen, msg, output);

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

	cl::Kernel readsignature_kernel(program, "secp256k1_read:{secp256k1_readsignature}", &err);
	cl::Kernel readpubkey_kernel(program, "secp256k1_read:{secp256k1_readpubkey}", &err);
	cl::Kernel write_kernel(program, "secp256k1_write", &err);
	cl::Kernel hash_kernel(program, "secp256k1_sha3", &err);

	std::cout << "kernel has been created" << std::endl;

	std::cout << "Running secp256k1 Verify with " << TEST_RUNS << " elements" << std::endl;

	// Allocate Buffer in Global Memory
	// Buffers are allocated using CL_MEM_USE_HOST_PTR for efficient memory and
	// Device-to-host communication

	cl::Buffer buffer_output(context,
							 CL_MEM_ALLOC_HOST_PTR, // CL_MEM_WRITE_ONLY,
							 sizeof(unsigned char) * TEST_RUNS, NULL);

	cl::Buffer buffer_signature(context,
							CL_MEM_ALLOC_HOST_PTR, // CL_MEM_READ_ONLY,
							sizeof(unsigned char) * TEST_RUNS * 64, NULL);

	cl::Buffer buffer_pubkey(context,
							CL_MEM_ALLOC_HOST_PTR, // CL_MEM_READ_ONLY,
							sizeof(unsigned char) * TEST_RUNS * 64, NULL);

	cl::Buffer buffer_msg(context,
						  CL_MEM_ALLOC_HOST_PTR, // CL_MEM_READ_ONLY,
						  sizeof(unsigned char) * msg.size(), NULL);

	cl::Buffer buffer_msglen(context,
							 CL_MEM_ALLOC_HOST_PTR, // CL_MEM_READ_ONLY,
							 sizeof(ap_uint<128>) * TEST_RUNS, NULL);

	readsignature_kernel.setArg(0, buffer_signature);
	readsignature_kernel.setArg(2, TEST_RUNS * 64);
	readpubkey_kernel.setArg(0, buffer_pubkey);
	readpubkey_kernel.setArg(2, TEST_RUNS * 64);
	write_kernel.setArg(1, buffer_output);
	write_kernel.setArg(2, (unsigned int)TEST_RUNS);
	hash_kernel.setArg(0, (unsigned int)TEST_RUNS);
	hash_kernel.setArg(1, buffer_msg);
	hash_kernel.setArg(2, buffer_msglen);

	unsigned char *ptr_pubkey = (unsigned char *)q.enqueueMapBuffer(buffer_pubkey, CL_TRUE, CL_MAP_WRITE, 0, sizeof(unsigned char) * TEST_RUNS * 64, NULL, NULL, &err);
	unsigned char *ptr_signature = (unsigned char *)q.enqueueMapBuffer(buffer_signature, CL_TRUE, CL_MAP_WRITE, 0, sizeof(unsigned char) * TEST_RUNS * 64, NULL, NULL, &err);
	unsigned int *ptr_msglen = (unsigned int *)q.enqueueMapBuffer(buffer_msglen, CL_TRUE, CL_MAP_WRITE, 0, sizeof(unsigned int) * TEST_RUNS, NULL, NULL, &err);
	unsigned char *ptr_msg = (unsigned char *)q.enqueueMapBuffer(buffer_msg, CL_TRUE, CL_MAP_WRITE, 0, sizeof(unsigned char) * msg.size(), NULL, NULL, &err);
	unsigned char *ptr_result = (unsigned char *)q.enqueueMapBuffer(buffer_output, CL_TRUE, CL_MAP_READ, 0, sizeof(unsigned char) * TEST_RUNS, NULL, NULL);

	std::copy(signature.begin(), signature.end(), ptr_signature);
	std::copy(pubkey.begin(), pubkey.end(), ptr_pubkey);
	std::copy(msglen.begin(), msglen.end(), ptr_msglen);
	std::copy(msg.begin(), msg.end(), ptr_msg);

	std::cout << "kernel start------" << std::endl;
	std::cout << "Copying data..." << std::endl;
	gettimeofday(&start_time, 0);
	q.enqueueMigrateMemObjects({buffer_signature, buffer_pubkey, buffer_msg, buffer_msglen}, 0 /* 0 means from host*/);
	q.finish();

	std::cout << "Launching Kernel..." << std::endl;
	q.enqueueTask(readsignature_kernel);
	q.enqueueTask(readpubkey_kernel);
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
