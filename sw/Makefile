#
# Copyright 2022 Dumitrel Loghin
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#

CXX = g++
CXXFLAGS += -I$(XILINX_XRT)/include -I/tools/Xilinx/Vitis_HLS/2022.2/include -Wall -O0 -g -std=c++11
LDFLAGS += -L$(XILINX_XRT)/lib -pthread -lOpenCL -lrt -Wno-unused-label -Wno-narrowing -DVERBOSE
CXXFLAGS += -I../ext

lib: libsecp256k1.so

clean: 
	rm libsecp256k1.so
libsecp256k1.so: secp256k1.cpp secp256k1.hpp secp256k1.h ../ext/xcl2.cpp
	$(CXX) $(CXXFLAGS) -fPIC -shared $^ -o $@ $(LDFLAGS)
	cp libsecp256k1.so ../bin

