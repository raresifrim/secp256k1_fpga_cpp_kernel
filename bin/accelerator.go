/*
 * Copyright 2023 Rares Ifrim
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

 package main

// #cgo CFLAGS: -I../sw
// #cgo LDFLAGS: -L../sw -lsecp256k1
// #include "secp256k1.h"
 import "C"
 
 import (
     "unsafe"
    "bufio"
    "fmt"
    "log"
    "os"
    "strings"
    "encoding/hex"
 )
 

func InitAccelerator(xclbinpath string) {
	xclpath := []byte(xclbinpath)
	cstr := (*C.char)(unsafe.Pointer(&xclpath[0]))
	C.init_kernel(cstr)
}

func SendAcceleratorData(msg []byte, signature []byte, pubkey []byte, sizes []C.int, num int) {
    
    fpga_num := C.int(num)
	fpga_msg := (*C.uchar)(unsafe.Pointer(&msg[0]))
	fpga_signature := (*C.uchar)(unsafe.Pointer(&signature[0]))
	fpga_pubkey := (*C.uchar)(unsafe.Pointer(&pubkey[0]))
	fpga_sizes := (*C.int)(unsafe.Pointer(&sizes[0]))
	C.send_data(fpga_msg, fpga_signature, fpga_pubkey, fpga_sizes, fpga_num) 
}

func RunAccelerator(){
        C.run_kernel()
}

func ReadAcceleratorData(num int) ([]byte){
       rptr := C.get_results(C.int(num))
	return C.GoBytes(unsafe.Pointer(rptr), C.int(num))
}

func test_data(){

	pubkey, _ := hex.DecodeString("c7b15d2bdf22b4351ecd30e7eedf120124496a68b2280018ca817d1786f191b4b5b5025f28b9dc46339f0c342dceec5f7f36e3ef77e0336657d5c215975368fe")
	
	var msg = []byte{}
	sizes := make([]C.int, num_test)
	var keys = []byte{}
	var signatures = []byte{}

	file, err := os.Open("../hw/output-cpu.txt")
    if err != nil {
        log.Fatal(err)
    }
    defer file.Close()

    scanner := bufio.NewScanner(file)
    
	for i := 0; i < num_test; i++ {
		scanner.Scan()
		txt := []byte(scanner.Text())
		msg = append(msg, txt...)
		sizes[i] = C.int(len(txt))
		keys = append(keys, pubkey...)

		scanner.Scan()
		txt2 := strings.Fields(scanner.Text())[1]
		txt2hex, _ := hex.DecodeString(txt2)
		signatures = append(signatures, txt2hex...)


		if err := scanner.Err(); err != nil {
			log.Fatal(err)
		}
	}
	SendAcceleratorData(msg, signatures, keys, sizes, num_test)
	RunAccelerator()
	results := ReadAcceleratorData(num_test)
	fmt.Println("FPGA results:", results)	
}


const num_test = 10000

func main() {

	InitAccelerator("krnl_hdb_u55n.xclbin")

	//simulate 3 consecutive batches sent to the FPGA
	test_data()
	test_data()
	test_data()
}
 
 
