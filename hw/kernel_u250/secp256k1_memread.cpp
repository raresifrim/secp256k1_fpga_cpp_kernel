#include <ap_axi_sdata.h>
#include <ap_int.h>
#include <hls_stream.h>

extern "C" {
void secp256k1_read(unsigned char* mem, hls::stream<ap_axiu<8, 0, 0, 0> >& stream, unsigned int size) {

#pragma HLS INTERFACE m_axi offset = slave latency = 64 \
    	num_write_outstanding = 16 num_read_outstanding = 16 \
    	max_write_burst_length = 2 max_read_burst_length = 256 \
	 	bundle = gmem port = mem

#pragma HLS INTERFACE s_axilite port = mem bundle = control
#pragma HLS INTERFACE s_axilite port = size bundle = control
#pragma HLS INTERFACE s_axilite port = return bundle = control

mem_read:
    for (unsigned long i = 0; i < size; i++) {
        ap_uint<8> a = (unsigned)mem[i];
        ap_axiu<8, 0, 0, 0> v;
        v.data = a;
        stream.write(v);
    }
}
}