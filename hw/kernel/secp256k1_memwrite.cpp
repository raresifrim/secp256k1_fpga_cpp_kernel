#include <ap_axi_sdata.h>
#include <ap_int.h>
#include <hls_stream.h>

extern "C" {
void secp256k1_write(hls::stream<ap_axiu<512, 0, 0, 0> >& stream, ap_uint<8>* mem, unsigned int size) {

#pragma HLS INTERFACE m_axi offset = slave latency = 64 \
    	num_write_outstanding = 16 num_read_outstanding = 16 \
    	max_write_burst_length = 128 max_read_burst_length = 2\
		bundle = gmem port = mem

#pragma HLS INTERFACE s_axilite port = mem bundle = control
#pragma HLS INTERFACE s_axilite port = size bundle = control
#pragma HLS INTERFACE s_axilite port = return bundle = control

mem_write:
    for (unsigned int i = 0; i < size; i++) {
        ap_axiu<512, 0, 0, 0> v = stream.read();
        ap_uint<256> r = v.data(511,256);
        ap_uint<256> x = v.data(255,0);

        if (x == 0) {
            mem[i] = ap_uint<8>(0);
        } else {
            if (r == x) {
                mem[i] = ap_uint<8>(1);
            } else {
                mem[i] = ap_uint<8>(0);
            }
        }
    }
}
}