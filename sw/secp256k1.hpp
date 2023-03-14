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

#include <sys/time.h>


typedef struct {
    cl::Kernel read_kernel;
    cl::Kernel write_kernel;
    cl::Kernel hash_kernel;
    cl::CommandQueue queue;
    cl::Context context;
    cl::Buffer buffer_msg;
    cl::Buffer buffer_msglen;
    cl::Buffer buffer_input;
    cl::Buffer buffer_result;
} KernelQueue;

extern ap_uint<512>* ptr_input;
extern ap_uint<64>* ptr_msg;
extern ap_uint<128>* ptr_msglen;
extern ap_uint<8>* ptr_result;

extern KernelQueue kq;

void init(const char* xclbin_path);
void buffalloc(unsigned char* msg, unsigned char* signature, unsigned char* pub_key, int* sizes, int num);
void run();
unsigned char* buffread(int num);