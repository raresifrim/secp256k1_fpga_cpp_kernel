/*
 * Copyright 2022 Dumitrel Loghin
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

#include "secp256k1.hpp"
#include "secp256k1.h"

inline int tvdiff(struct timeval *tv0, struct timeval *tv1)
{
    return (tv1->tv_sec - tv0->tv_sec) * 1000000 + (tv1->tv_usec - tv0->tv_usec);
}

unsigned char *returnResults;

KernelQueue kq;

cl_int err = CL_SUCCESS;

void init(const char* xclbin_path)
{
    
    // prepare kernel - platform related operations
    std::vector<cl::Device> devices = xcl::get_xil_devices();
	cl::Device device = devices[0];
	kq.context = cl::Context(device, NULL, NULL, NULL, &err); 
    kq.queue = cl::CommandQueue(kq.context, device, CL_QUEUE_OUT_OF_ORDER_EXEC_MODE_ENABLE | CL_QUEUE_PROFILING_ENABLE, &err);
    std::string devName = device.getInfo<CL_DEVICE_NAME>();
	printf("Found Device=%s\n", devName.c_str());
	cl::Program::Binaries xclBins = xcl::import_binary_file(xclbin_path);
	devices.resize(1);
	cl::Program program(kq.context, devices, xclBins, NULL, &err);
	kq.readsignature_kernel = cl::Kernel(program, "secp256k1_read:{secp256k1_readsignature}", &err);
    kq.readpubkey_kernel = cl::Kernel(program, "secp256k1_read:{secp256k1_readpubkey}", &err);
	kq.write_kernel = cl::Kernel(program, "secp256k1_write", &err);
	kq.hash_kernel = cl::Kernel(program, "secp256k1_sha3", &err);
    std::cout << "kernel has been created" << std::endl;
}

void buffalloc(unsigned char* msg, unsigned char* signature, unsigned char* pub_key, int* sizes, int num){
    
    //calculate total number of msg bytes
    unsigned int msgsize = 0;
    for(unsigned int i = 0; i < num; i++){
        msgsize += sizes[i];
    }

    //alloc memory for result array 
    returnResults = (unsigned char *)malloc(num);

    //create device buffers
    kq.buffer_result = cl::Buffer(kq.context,
							CL_MEM_USE_HOST_PTR, // CL_MEM_WRITE_ONLY,
							sizeof(unsigned char) * num, returnResults);

	kq.buffer_signature = cl::Buffer(kq.context,
							CL_MEM_USE_HOST_PTR, // CL_MEM_READ_ONLY,
							sizeof(unsigned char) * num * 64 ,signature);

    kq.buffer_pubkey = cl::Buffer(kq.context,
							CL_MEM_USE_HOST_PTR, // CL_MEM_READ_ONLY,
							sizeof(unsigned char) * num * 64 ,pub_key);

	kq.buffer_msg = cl::Buffer(kq.context,
						  CL_MEM_USE_HOST_PTR, // CL_MEM_READ_ONLY,
						  sizeof(unsigned char) * msgsize, msg);

	kq.buffer_msglen = cl::Buffer(kq.context,
							CL_MEM_USE_HOST_PTR, // CL_MEM_READ_ONLY,
							sizeof(unsigned int) * num, sizes);

    //map buffers to kernel arguments
    kq.readsignature_kernel.setArg(0, kq.buffer_signature);
    kq.readsignature_kernel.setArg(2, num * 64);
    kq.readpubkey_kernel.setArg(0, kq.buffer_pubkey);
    kq.readpubkey_kernel.setArg(2, num * 64);
	kq.write_kernel.setArg(1, kq.buffer_result);
	kq.write_kernel.setArg(2, num);
	kq.hash_kernel.setArg(0, num);
	kq.hash_kernel.setArg(1, kq.buffer_msg);
	kq.hash_kernel.setArg(2, kq.buffer_msglen);

    //map device buffers to host pointers
    kq.queue.enqueueMapBuffer(kq.buffer_signature, CL_TRUE, CL_MAP_WRITE, 0, sizeof(unsigned char) * num * 64, NULL, NULL, &err);
    kq.queue.enqueueMapBuffer(kq.buffer_pubkey, CL_TRUE, CL_MAP_WRITE, 0, sizeof(unsigned char) * num * 64, NULL, NULL, &err);
    kq.queue.enqueueMapBuffer(kq.buffer_msglen, CL_TRUE, CL_MAP_WRITE, 0, sizeof(unsigned int) * num, NULL, NULL, &err);
    kq.queue.enqueueMapBuffer(kq.buffer_msg, CL_TRUE, CL_MAP_WRITE, 0, sizeof(unsigned char) * msgsize, NULL, NULL, &err);
    kq.queue.enqueueMapBuffer(kq.buffer_result, CL_TRUE, CL_MAP_READ, 0, sizeof(unsigned char) * num, NULL, NULL);
}


void run() {

    struct timeval start_time, end_time;
    std::cout << "kernel start------" << std::endl;
	std::cout << "Copying data..." << std::endl;
	gettimeofday(&start_time, 0);
	kq.queue.enqueueMigrateMemObjects({kq.buffer_signature, kq.buffer_pubkey, kq.buffer_msg, kq.buffer_msglen}, 0 /* 0 means from host*/);
	kq.queue.finish();

	std::cout << "Launching Kernel..." << std::endl;
	kq.queue.enqueueTask(kq.readsignature_kernel);
    kq.queue.enqueueTask(kq.readpubkey_kernel);
	kq.queue.enqueueTask(kq.hash_kernel);
	kq.queue.enqueueTask(kq.write_kernel);
	kq.queue.finish();

	std::cout << "Getting Results..." << std::endl;
	kq.queue.enqueueMigrateMemObjects({kq.buffer_result}, CL_MIGRATE_MEM_OBJECT_HOST);
	kq.queue.finish();

	gettimeofday(&end_time, 0);
	std::cout << "kernel end------" << std::endl;
	std::cout << "Execution time " << tvdiff(&start_time, &end_time) / 1000.0 << "ms" << std::endl;
}


unsigned char* buffread(int num){    
    return returnResults;
}

/*
 * *** C functions to be called from Go *** 
 */

// Init FPGA kernel from .xclbin file (path)
// xcl - xclbin path
// num - number of elements in the buffers
void init_kernel(const char* xcl)
{
    init(xcl);
}

// Run kernel on FPGA
// num - number of elements in the buffers
// size - size of message buffer (in chunks of 8 bytes)
void run_kernel()
{
    run();
}

// Send data to FPGA
// msg - message buffer (bytes)
// signature - signature buffer (bytes)
// pub_key - public key buffer (bytes)
// sizes - size of each message in bytes
// num - number of elements to process
void send_data(unsigned char* msg, unsigned char* signature, unsigned char* pub_key, int* sizes, int num)
{
    buffalloc(msg, signature, pub_key, sizes, num);
}

// Get data from FPGA
// num - number of elements (each results has 32 bytes)
unsigned char *get_results(int num)
{
    return buffread(num);
}
