
#
# Copyright 2019-2021 Xilinx, Inc.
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
# makefile-generator v1.0.3
#

############################## Help Section ##############################
ifneq ($(findstring Makefile, $(MAKEFILE_LIST)), Makefile)
help:
	$(ECHO) "Makefile Usage:"
	$(ECHO) "  make all TARGET=<sw_emu/hw_emu/hw> PLATFORM=<FPGA platform>"
	$(ECHO) "      Command to generate the design for specified Target and Shell."
	$(ECHO) ""
	$(ECHO) "  make run TARGET=<sw_emu/hw_emu/hw> PLATFORM=<FPGA platform>"
	$(ECHO) "      Command to run application in emulation."
	$(ECHO) ""
	$(ECHO) "  make build TARGET=<sw_emu/hw_emu/hw> PLATFORM=<FPGA platform>"
	$(ECHO) "      Command to build xclbin application."
	$(ECHO) ""
	$(ECHO) "  make host"
	$(ECHO) "      Command to build host application."
	$(ECHO) ""
	$(ECHO) "  make clean "
	$(ECHO) "      Command to remove the generated non-hardware files."
	$(ECHO) ""
	$(ECHO) "  make cleanall"
	$(ECHO) "      Command to remove all the generated files."
	$(ECHO) ""

endif

############################## Setting up Project Variables ##############################
TARGET := hw
VPP_LDFLAGS :=
include ./utils.mk

TEMP_DIR := ./_x.$(TARGET).$(XSA)
BUILD_DIR := ./build_dir.$(TARGET).$(XSA)

LINK_OUTPUT := $(BUILD_DIR)/krnl_hdb.link.xclbin
PACKAGE_OUT = ./package.$(TARGET)

VPP_PFLAGS := 
CMD_ARGS = $(BUILD_DIR)/krnl_hdb.xclbin
CXXFLAGS += -I$(XILINX_XRT)/include -I/opt/Xilinx/Vitis_HLS/2021.2/include -Wall -O0 -g -std=c++11
LDFLAGS += -L$(XILINX_XRT)/lib -pthread -lOpenCL -lrt -Wno-unused-label -Wno-narrowing -DVERBOSE

########################## Checking if PLATFORM in allowlist #######################
PLATFORM_BLOCKLIST += samsung vck zc u2_ nodma v70 
############################## Setting up Host Variables ##############################
#Include Required Host Source Files

HOST_SRCS += host/host.cpp
HOST_SRCS += ../ext/xcl2.cpp
CXXFLAGS += -I$(XFLIB_DIR)/L1/include
CXXFLAGS += -Ihost
CXXFLAGS += -Ikernel_u250
CXXFLAGS += -I../ext
CXXFLAGS += -I$(XFLIB_DIR)/../utils/L1/include

# Host compiler global settings
CXXFLAGS += -fmessage-length=0
############################## Setting up Kernel Variables ##############################
# Kernel compiler global settings
VPP_FLAGS += --save-temps
VPP_FLAGS += --hls.jobs 24
VPP_LDFLAGS += --optimize 2 --vivado.impl.job 24 --vivado.synth.jobs 24

VPP_FLAGS += -I$(XFLIB_DIR)/L1/include

EXECUTABLE = ./host_hdb
EMCONFIG_DIR = $(TEMP_DIR)

############################## Setting Targets ##############################
.PHONY: all clean cleanall docs emconfig
all: check-platform check-device check-vitis $(EXECUTABLE) $(BUILD_DIR)/krnl_hdb.xclbin emconfig

.PHONY: host
host: $(EXECUTABLE)

.PHONY: build
build: check-vitis check-device $(BUILD_DIR)/krnl_hdb.xclbin

.PHONY: xclbin
xclbin: build

############################## Setting Rules for Binary Containers (Building Kernels) ##############################
$(TEMP_DIR)/secp256k1_sha3.xo: kernel_u250/secp256k1_sha3.cpp
	mkdir -p $(TEMP_DIR)
	v++ -c $(VPP_FLAGS) -t $(TARGET) --platform $(PLATFORM) -k secp256k1_sha3 --hls.clock 125000000:secp256k1_sha3 --temp_dir $(TEMP_DIR)  -I'$(<D)' -o'$@' '$<'
$(TEMP_DIR)/secp256k1_read.xo: kernel_u250/secp256k1_memread.cpp
	mkdir -p $(TEMP_DIR)
	v++ -c $(VPP_FLAGS) -t $(TARGET) --platform $(PLATFORM) -k secp256k1_read --hls.clock 125000000:secp256k1_read --temp_dir $(TEMP_DIR)  -I'$(<D)' -o'$@' '$<'
$(TEMP_DIR)/secp256k1_write.xo: kernel_u250/secp256k1_memwrite.cpp
	mkdir -p $(TEMP_DIR)
	v++ -c $(VPP_FLAGS) -t $(TARGET) --platform $(PLATFORM) -k secp256k1_write --hls.clock 125000000:secp256k1_write --temp_dir $(TEMP_DIR)  -I'$(<D)' -o'$@' '$<'
$(TEMP_DIR)/secp256k1_addjacobian.xo: kernel_u250/secp256k1_addjacobian.cpp
	mkdir -p $(TEMP_DIR)
	v++ -c $(VPP_FLAGS) -t $(TARGET) --platform $(PLATFORM) -k secp256k1_addjacobian --hls.clock 125000000:secp256k1_addjacobian --temp_dir $(TEMP_DIR)  -I'$(<D)' -o'$@' '$<'
$(TEMP_DIR)/secp256k1_datamerge.xo: kernel_u250/secp256k1_datamerge.cpp
	mkdir -p $(TEMP_DIR)
	v++ -c $(VPP_FLAGS) -t $(TARGET) --platform $(PLATFORM) -k secp256k1_datamerge --hls.clock 125000000:secp256k1_datamerge --temp_dir $(TEMP_DIR)  -I'$(<D)' -o'$@' '$<'
$(TEMP_DIR)/secp256k1_dotproduct1.xo: kernel_u250/secp256k1_dotproduct1.cpp
	mkdir -p $(TEMP_DIR)
	v++ -c $(VPP_FLAGS) -t $(TARGET) --platform $(PLATFORM) -k secp256k1_dotproduct1 --hls.clock 125000000:secp256k1_dotproduct1 --temp_dir $(TEMP_DIR)  -I'$(<D)' -o'$@' '$<'
$(TEMP_DIR)/secp256k1_dotproduct2.xo: kernel_u250/secp256k1_dotproduct2.cpp
	mkdir -p $(TEMP_DIR)
	v++ -c $(VPP_FLAGS) -t $(TARGET) --platform $(PLATFORM) -k secp256k1_dotproduct2 --hls.clock 125000000:secp256k1_dotproduct2 --temp_dir $(TEMP_DIR)  -I'$(<D)' -o'$@' '$<'
$(TEMP_DIR)/secp256k1_dotproduct12.xo: kernel_u250/secp256k1_dotproduct12.cpp
	mkdir -p $(TEMP_DIR)
	v++ -c $(VPP_FLAGS) -t $(TARGET) --platform $(PLATFORM) -k secp256k1_dotproduct12 --hls.clock 125000000:secp256k1_dotproduct12 --temp_dir $(TEMP_DIR)  -I'$(<D)' -o'$@' '$<'
$(TEMP_DIR)/secp256k1_dotproduct22.xo: kernel_u250/secp256k1_dotproduct22.cpp
	mkdir -p $(TEMP_DIR)
	v++ -c $(VPP_FLAGS) -t $(TARGET) --platform $(PLATFORM) -k secp256k1_dotproduct22 --hls.clock 125000000:secp256k1_dotproduct22 --temp_dir $(TEMP_DIR)  -I'$(<D)' -o'$@' '$<'
$(TEMP_DIR)/secp256k1_dotproduct13.xo: kernel_u250/secp256k1_dotproduct13.cpp
	mkdir -p $(TEMP_DIR)
	v++ -c $(VPP_FLAGS) -t $(TARGET) --platform $(PLATFORM) -k secp256k1_dotproduct13 --hls.clock 125000000:secp256k1_dotproduct13 --temp_dir $(TEMP_DIR)  -I'$(<D)' -o'$@' '$<'
$(TEMP_DIR)/secp256k1_dotproduct23.xo: kernel_u250/secp256k1_dotproduct23.cpp
	mkdir -p $(TEMP_DIR)
	v++ -c $(VPP_FLAGS) -t $(TARGET) --platform $(PLATFORM) -k secp256k1_dotproduct23 --hls.clock 125000000:secp256k1_dotproduct23 --temp_dir $(TEMP_DIR)  -I'$(<D)' -o'$@' '$<'
$(TEMP_DIR)/secp256k1_modinvn.xo: kernel_u250/secp256k1_modinvn.cpp
	mkdir -p $(TEMP_DIR)
	v++ -c $(VPP_FLAGS) -t $(TARGET) --platform $(PLATFORM) -k secp256k1_modinvn --hls.clock 125000000:secp256k1_modinvn --temp_dir $(TEMP_DIR)  -I'$(<D)' -o'$@' '$<'
$(TEMP_DIR)/secp256k1_modinvp.xo: kernel_u250/secp256k1_modinvp.cpp
	mkdir -p $(TEMP_DIR)
	v++ -c $(VPP_FLAGS) -t $(TARGET) --platform $(PLATFORM) -k secp256k1_modinvp --hls.clock 125000000:secp256k1_modinvp --temp_dir $(TEMP_DIR)  -I'$(<D)' -o'$@' '$<'
$(TEMP_DIR)/secp256k1_prodmod1.xo: kernel_u250/secp256k1_prodmod1.cpp
	mkdir -p $(TEMP_DIR)
	v++ -c $(VPP_FLAGS) -t $(TARGET) --platform $(PLATFORM) -k secp256k1_prodmod1 --hls.clock 125000000:secp256k1_prodmod1 --temp_dir $(TEMP_DIR)  -I'$(<D)' -o'$@' '$<'
$(TEMP_DIR)/secp256k1_prodmod2.xo: kernel_u250/secp256k1_prodmod2.cpp
	mkdir -p $(TEMP_DIR)
	v++ -c $(VPP_FLAGS) -t $(TARGET) --platform $(PLATFORM) -k secp256k1_prodmod2 --hls.clock 125000000:secp256k1_prodmod2 --temp_dir $(TEMP_DIR)  -I'$(<D)' -o'$@' '$<'
$(TEMP_DIR)/secp256k1_prodmodp4.xo: kernel_u250/secp256k1_prodmodp4.cpp
	mkdir -p $(TEMP_DIR)
	v++ -c $(VPP_FLAGS) -t $(TARGET) --platform $(PLATFORM) -k secp256k1_prodmodp4 --hls.clock 125000000:secp256k1_prodmodp4 --temp_dir $(TEMP_DIR)  -I'$(<D)' -o'$@' '$<'


$(BUILD_DIR)/krnl_hdb.xclbin:$(TEMP_DIR)/secp256k1_sha3.xo $(TEMP_DIR)/secp256k1_read.xo $(TEMP_DIR)/secp256k1_write.xo $(TEMP_DIR)/secp256k1_addjacobian.xo $(TEMP_DIR)/secp256k1_datamerge.xo $(TEMP_DIR)/secp256k1_dotproduct1.xo $(TEMP_DIR)/secp256k1_dotproduct2.xo $(TEMP_DIR)/secp256k1_dotproduct12.xo $(TEMP_DIR)/secp256k1_dotproduct22.xo $(TEMP_DIR)/secp256k1_dotproduct13.xo $(TEMP_DIR)/secp256k1_dotproduct23.xo $(TEMP_DIR)/secp256k1_modinvn.xo $(TEMP_DIR)/secp256k1_modinvp.xo $(TEMP_DIR)/secp256k1_prodmod1.xo $(TEMP_DIR)/secp256k1_prodmod2.xo $(TEMP_DIR)/secp256k1_prodmodp4.xo
	mkdir -p $(BUILD_DIR)
	v++ -l $(VPP_FLAGS) $(VPP_LDFLAGS) -t $(TARGET) --platform $(PLATFORM) --temp_dir $(TEMP_DIR) -o'$(LINK_OUTPUT)' --kernel_frequency 125 --config conn_u250.cfg  $(+)
	v++ -p $(LINK_OUTPUT) $(VPP_FLAGS) -t $(TARGET) --platform $(PLATFORM) --package.out_dir $(PACKAGE_OUT) -o $(BUILD_DIR)/krnl_hdb.xclbin

############################## Setting Rules for Host (Building Host Executable) ####################################
$(EXECUTABLE): $(HOST_SRCS) | check-xrt
		g++ -o $@ $^ $(CXXFLAGS) $(LDFLAGS)

emconfig:$(EMCONFIG_DIR)/emconfig.json
$(EMCONFIG_DIR)/emconfig.json:
	emconfigutil --platform $(PLATFORM) --od $(EMCONFIG_DIR)

############################## Setting Essential Checks and Running Rules ##############################
run: all
ifeq ($(TARGET),$(filter $(TARGET),sw_emu hw_emu))
	cp -rf $(EMCONFIG_DIR)/emconfig.json .
	XCL_EMULATION_MODE=$(TARGET) $(EXECUTABLE) $(CMD_ARGS)
else
	cp $(EXECUTABLE) /data/rares_ifrim/test_u250
	cp ../bin/krnl_hdb_u250.xclbin /data/rares_ifrim/test_u250
	sbatch -p u250_4 run_kernel.sh
#       $(EXECUTABLE) $(CMD_ARGS)
endif

.PHONY: test
test: $(EXECUTABLE)
ifeq ($(TARGET),$(filter $(TARGET),sw_emu hw_emu))
	XCL_EMULATION_MODE=$(TARGET) $(EXECUTABLE) $(CMD_ARGS)
else
	cp $(EXECUTABLE) /data/rares_ifrim/test_u250
	cp $(CMD_ARGS) /data/rares_ifrim/test_u250
	sbatch -p u250_4 run_kernel.sh
#	$(EXECUTABLE) $(CMD_ARGS)
endif


############################## Cleaning Rules ##############################
# Cleaning stuff
clean:
	-$(RMDIR) profile_* TempConfig system_estimate.xtxt *.rpt *.csv 
	-$(RMDIR) src/*.ll *v++* .Xil dltmp* xmltmp* *.log *.jou *.wcfg *.wdb

cleanall: clean
	-$(RMDIR) build_dir*
	-$(RMDIR) package.*
	-$(RMDIR) _x* *xclbin.run_summary qemu-memory-_* emulation _vimage pl* start_simulation.sh *.xclbin emconfig*
