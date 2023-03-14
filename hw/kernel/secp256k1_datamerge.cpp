#define AP_INT_MAX_W 1280

#include <ap_int.h>
#include <ap_axi_sdata.h>
#include <hls_stream.h>

extern "C" {
void secp256k1_datamerge(hls::stream<ap_axiu<512, 0, 0, 0>>& rx,
                        hls::stream<ap_axiu<256, 0, 0, 0>>& digest,
                        hls::stream<ap_axiu<1280, 0, 0, 0>>& tx) {

#pragma HLS interface ap_ctrl_none port=return //free running kernel

#pragma HLS stream variable=rx type=fifo depth=32
#pragma HLS stream variable=digest type=fifo depth=16
#pragma HLS stream variable=tx type=fifo depth=16

    ap_axiu<512, 0, 0, 0> v_input1 = rx.read(); //blocking read so it will stall until there is something in the stream
    ap_uint<512> element1 = v_input1.data;

    ap_axiu<512, 0, 0, 0> v_input2 = rx.read();
    ap_uint<512> element2 = v_input2.data;

    ap_axiu<256, 0, 0, 0> v_input3 = digest.read(); //the hashed message will be the last one as it has a delay until it is hashed
    ap_uint<256> element3 = v_input3.data;

    ap_axiu<1280, 0, 0, 0> v_output;
    ap_uint<1280> result;
    result(255,0) = element2(255,0); //Py
    result(511,256) = element2(511,256); //Px
    result(767,512) = element3; //hash
    result(1023,768) = element1(255,0); //s
    result(1279,1024) = element1(511, 256); //r
    v_output.data = result;
    tx.write(v_output);

}}
