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

ap_uint<512>* ptr_input;
ap_uint<64>* ptr_msg;
ap_uint<128>* ptr_msglen;
ap_uint<8>* ptr_result;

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
	kq.read_kernel = cl::Kernel(program, "secp256k1_read", &err);
	kq.write_kernel = cl::Kernel(program, "secp256k1_write", &err);
	kq.hash_kernel = cl::Kernel(program, "secp256k1_sha3", &err);
    std::cout << "kernel has been created" << std::endl;
}

void buffalloc(unsigned char* msg, unsigned char* signature, unsigned char* pub_key, int* sizes, int num){
    
    //parse data from byte arrays to ap_uint vectors

    unsigned long msg_index = 0;
    std::vector<ap_uint<512>> vector_input;
	std::vector<ap_uint<64>> vector_msg;
	std::vector<ap_uint<128>> vector_msglen;

    for(int i=0; i< num; i++){
        //read signature
        ap_uint<512> sign;
        for(int j=63; j>=0; j--){
            sign(j*8 + 7, j*8) = signature[i * 64 + (63 - j)];
        }
        vector_input.push_back(sign);

        //read pub_key
        ap_uint<512> key;
        for(int j=63; j>=0; j--){
            key(j*8 + 7, j*8) = pub_key[i * 64 + (63 - j)];
        }
        vector_input.push_back(key);

        //read number of messages
        vector_msglen.push_back(ap_uint<128>(sizes[i]));

        //read message
        unsigned int n = 0;
		ap_uint<64> txt = 0;
		for (int j = 0; j < sizes[i]; j++)
		{	
			txt.range(7 + 8 * n, 8 * n) = msg[msg_index + j];
			n++;
			if (n == 8)
			{
				vector_msg.push_back(txt);
				n = 0;
                txt = 0;
			}
		}
		if (n != 0)
		{
			vector_msg.push_back(txt);
		}
        msg_index += sizes[i];
    }

    //alloc memory for result array 
    returnResults = (unsigned char *)malloc(num);

    //create device buffers
    kq.buffer_result = cl::Buffer(kq.context,
							CL_MEM_ALLOC_HOST_PTR, // CL_MEM_WRITE_ONLY,
							sizeof(ap_uint<8>) * vector_msglen.size(), NULL);

	kq.buffer_input = cl::Buffer(kq.context,
							CL_MEM_ALLOC_HOST_PTR, // CL_MEM_READ_ONLY,
							sizeof(ap_uint<512>) * vector_input.size(), NULL);

	kq.buffer_msg = cl::Buffer(kq.context,
						  CL_MEM_ALLOC_HOST_PTR, // CL_MEM_READ_ONLY,
						  sizeof(ap_uint<64>) * vector_msg.size(), NULL);

	kq.buffer_msglen = cl::Buffer(kq.context,
							CL_MEM_ALLOC_HOST_PTR, // CL_MEM_READ_ONLY,
							sizeof(ap_uint<128>) * vector_msglen.size(), NULL);

    //map buffers to kernel arguments
    kq.read_kernel.setArg(0, kq.buffer_input);
    kq.read_kernel.setArg(2, num * 2);
	kq.write_kernel.setArg(1, kq.buffer_result);
	kq.write_kernel.setArg(2, num);
	kq.hash_kernel.setArg(0, num);
	kq.hash_kernel.setArg(1, (unsigned long)vector_msg.size());
	kq.hash_kernel.setArg(2, kq.buffer_msg);
	kq.hash_kernel.setArg(3, kq.buffer_msglen);

    //map device buffers to host pointers
    ptr_input = (ap_uint<512>*)kq.queue.enqueueMapBuffer(kq.buffer_input, CL_TRUE, CL_MAP_WRITE, 0, sizeof(ap_uint<512>) * vector_input.size(), NULL, NULL, &err);
    ptr_msglen = (ap_uint<128>*)kq.queue.enqueueMapBuffer(kq.buffer_msglen, CL_TRUE, CL_MAP_WRITE, 0, sizeof(ap_uint<128>) * vector_msglen.size(), NULL, NULL, &err);
    ptr_msg = (ap_uint<64>*)kq.queue.enqueueMapBuffer(kq.buffer_msg, CL_TRUE, CL_MAP_WRITE, 0, sizeof(ap_uint<64>) * vector_msg.size(), NULL, NULL, &err);
    ptr_result= (ap_uint<8>*)kq.queue.enqueueMapBuffer(kq.buffer_result, CL_TRUE, CL_MAP_READ, 0, sizeof(ap_uint<8>) * vector_msglen.size(), NULL, NULL);

    //copy data from ap_uint vectors to host pointers
    std::copy(vector_input.begin(), vector_input.end(), ptr_input);
	std::copy(vector_msglen.begin(), vector_msglen.end(), ptr_msglen);
	std::copy(vector_msg.begin(), vector_msg.end(), ptr_msg); 
}


void run() {

    struct timeval start_time, end_time;
    std::cout << "kernel start------" << std::endl;
	std::cout << "Copying data..." << std::endl;
	gettimeofday(&start_time, 0);
	kq.queue.enqueueMigrateMemObjects({kq.buffer_input, kq.buffer_msg, kq.buffer_msglen}, 0 /* 0 means from host*/);
	kq.queue.finish();

	std::cout << "Launching Kernel..." << std::endl;
	kq.queue.enqueueTask(kq.read_kernel);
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
    //first save the results in a temporary vector
    //as UnmapMemObject will free the memory of the pointers used
    for(int i=0; i<num;i++){
        returnResults[i] = (unsigned)ptr_result[i];
    }
    
    //release memory for next run
    kq.queue.enqueueUnmapMemObject(kq.buffer_input, ptr_input);
    kq.queue.enqueueUnmapMemObject(kq.buffer_msg, ptr_msg);
    kq.queue.enqueueUnmapMemObject(kq.buffer_msglen, ptr_msglen);
    kq.queue.enqueueUnmapMemObject(kq.buffer_result, ptr_result);
    kq.queue.finish();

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
