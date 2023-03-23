#define AP_INT_MAX_W 1280

#include <ap_int.h>
#include <ap_axi_sdata.h>
#include <hls_stream.h>

extern "C" {
void secp256k1_prodmod2(hls::stream<ap_axiu<1024, 0, 0, 0>>& rx,
                      hls::stream<ap_axiu<768, 0, 0, 0>>& tx) {

#pragma HLS interface ap_ctrl_none port=return //free running kernel

    ap_uint<256> n = ap_uint<256>("0xFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEBAAEDCE6AF48A03BBFD25E8CD0364141");

    ap_axiu<1024, 0, 0, 0> v_input = rx.read(); //blocking read so it will stall until there is something in the stream
    ap_uint<1024> element = v_input.data;

    ap_uint<257> tmp = 0;
    ap_uint<256> opA = element(767,512); //s^-1
    ap_uint<256> opB = element(1023,768); //r

    PRODUCT_MOD: for (int i = 255; i >= 0; i--) {
        tmp <<= 1;
        if (tmp >= n) {
            tmp -= n;
        }
        if (opB[i] == 1) {
            tmp += opA;
            if (tmp >= n) {
                tmp -= n;
            }
        }
    }

    ap_axiu<768, 0, 0, 0> v_output;
    ap_uint<768> result;
    result(255,0) = element(255,0); //Py
    result(511,256) = element(511,256); //Px
    result(767,512) = tmp; //u2
    v_output.data = result;
    tx.write(v_output);

}}