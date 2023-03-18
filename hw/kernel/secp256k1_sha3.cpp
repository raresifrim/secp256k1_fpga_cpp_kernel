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

#include <ap_int.h>
#include <ap_axi_sdata.h>
#include <hls_stream.h>
#include "xf_security/sha3.hpp"

void readM2S(unsigned int n, unsigned int* msgLen, unsigned char* msg, hls::stream<ap_uint<128>>& msgLenStrm, hls::stream<ap_uint<64>>& msgStrm, hls::stream<bool>& endMsgLenStrm) {
	// n is the size of msgLen array (== num)
    unsigned int mgs_index = 0;
	for (unsigned int i = 0; i < n; i++) {
		msgLenStrm.write(ap_uint<128>(msgLen[i]));
		endMsgLenStrm.write(0);
		ap_uint<4> n = 0;
		ap_uint<64> word = 0; 
		for(unsigned int j=0; j< msgLen[i]; j++){
			word.range(7 + 8 * n, 8 * n) = msg[mgs_index + j];
			n++;
			if (n == 8)
			{
				msgStrm.write(word);
				n = 0;
				word = 0;
			}
		}
		if (n != 0)
		{
			msgStrm.write(word);
		}
		mgs_index += msgLen[i];
	}
    endMsgLenStrm.write(1);
}

void writeS2M(unsigned int n, hls::stream<ap_uint<256>>& digestStrm, hls::stream<bool>& endDigestStrm, hls::stream<ap_axiu<256, 0, 0, 0>>& digest) {
    //for some reason the library is returning the result in a different endianess
	//so we need to replace all th bytes in the correct order before sending the value to the next kernel
	for (unsigned int i = 0; i < n; i++) {
		endDigestStrm.read();
		ap_uint<256> data = digestStrm.read(); 
		ap_uint<256> final_data;
		for(int j=0;j<32;j++){
			final_data(7+ 8*j, 8*j) = data(255 - 8*j, 255 - 8*j - 7);
		}
		ap_axiu<256, 0, 0, 0> v_output;
		v_output.data = final_data;
    	digest.write(v_output);
    }
    endDigestStrm.read();
}

/*
 * num - input size (number of elements)
 * msg - input message
 * msgLen - input message lengths (elements)
 * digest - output (32 bytes = 256 bits per digest)
 */
extern "C" void secp256k1_sha3(unsigned int num, unsigned char* msg, unsigned int* msgLen, hls::stream<ap_axiu<256, 0, 0, 0>>& digest) {

#pragma HLS INTERFACE m_axi offset = slave latency = 64 \
	num_write_outstanding = 16 num_read_outstanding = 16 \
	max_write_burst_length = 64 max_read_burst_length = 256 \    
    bundle = gmem0 port = msg
#pragma HLS INTERFACE m_axi offset = slave latency = 64 \
	num_write_outstanding = 16 num_read_outstanding = 16 \
	max_write_burst_length = 64 max_read_burst_length = 64 \    
    bundle = gmem1 port = msgLen

#pragma HLS INTERFACE s_axilite port = num bundle = control
#pragma HLS INTERFACE s_axilite port = msg bundle = control
#pragma HLS INTERFACE s_axilite port = msgLen bundle = control
#pragma HLS INTERFACE s_axilite port = return bundle = control
#pragma HLS dataflow

	hls::stream<ap_uint<64> > msgStrm("s1");
	hls::stream<ap_uint<128> > msgLenStrm("s2");
	hls::stream<bool> endMsgLenStrm("s3");
	hls::stream<ap_uint<256> > digestStrm("s4");
	hls::stream<bool> endDigestStrm("s5");

#pragma HLS stream variable = msgStrm depth = 32
#pragma HLS stream variable = msgLenStrm depth = 16
#pragma HLS stream variable = endMsgLenStrm depth = 16
#pragma HLS stream variable = endDigestStrm depth = 16

    readM2S(num, msgLen, msg, msgLenStrm, msgStrm, endMsgLenStrm);
	xf::security::sha3_256(msgStrm, msgLenStrm, endMsgLenStrm, digestStrm, endDigestStrm);
	writeS2M(num, digestStrm, endDigestStrm, digest);
}
