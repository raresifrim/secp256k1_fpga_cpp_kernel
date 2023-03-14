#include <ap_int.h>
#include <ap_axi_sdata.h>
#include <hls_stream.h>

extern "C" {
void secp256k1_modinvp(hls::stream<ap_axiu<768, 0, 0, 0>>& rx,
                      hls::stream<ap_axiu<768, 0, 0, 0>>& tx) {

#pragma HLS interface ap_ctrl_none port=return //free running kernel

    ap_uint<256> p = ap_uint<256>("0xFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEFFFFFC2F");

    ap_axiu<768, 0, 0, 0> v_input = rx.read(); //blocking read so it will stall until there is something in the stream
    ap_uint<768> element = v_input.data;
    
    ap_uint<256> u = element(255,0);
    ap_uint<256> v = p;
    ap_uint<256> x1 = 1;
    ap_uint<256> x2 = 0;
    ap_uint<256> opX;

    INV_MOD:while (u != 1 && v != 1) {
        while(u[0] == 0){
            u = u >> 1;
            if(x1[0] == 0){
                x1 = x1 >> 1;
            }else{
                x1 = (ap_uint<257>(x1 + p)) >> 1;
            }
        }
        while(v[0] == 0){
            v = v >> 1;
            if(x2[0] == 0){
                x2 = x2 >> 1;
            }else{
                x2 = (ap_uint<257>(x2 + p)) >> 1;
            }
        }
        if(u >= v){
            u = u - v;
            if(x1 > x2){
                x1 = x1 - x2;
            }else{
                x1 = (x1 - x2) + p;
            }
        }else{
            v = v - u;
            if(x2 > x1){
                x2 = x2 - x1;
            }else{
                x2 = (x2 - x1) + p;
            }
        }
    }

    if(u == 1){
        if(x1 > p){
            opX = x1 - p;
        }else{
            opX =  x1;
        }
    }else{
        if(x2 > p){
            opX = x2 - p;
        }else{
            opX = x2;
        }
    }
    
    ap_axiu<768, 0, 0, 0> v_output;
    ap_uint<768> result;
    result(255,0) = opX; //Pz^-1
    result(511,256) = element(511,256); //Px
    result(767,512) = element(767,512); //r
    v_output.data = result;
    tx.write(v_output);

}}