#define  AP_INT_MAX_W 1280

#include <ap_int.h>
#include <ap_axi_sdata.h>
#include <hls_stream.h>

extern "C" {
void secp256k1_modinvn(hls::stream<ap_axiu<1280, 0, 0, 0>>& rx,
                      hls::stream<ap_axiu<768, 0, 0, 0>>& tx1,
                      hls::stream<ap_axiu<1024, 0, 0, 0>>& tx2) {

#pragma HLS interface ap_ctrl_none port=return //free running kernel

    ap_uint<256> n = ap_uint<256>("0xFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEBAAEDCE6AF48A03BBFD25E8CD0364141");

    ap_axiu<1280, 0, 0, 0> v_input = rx.read(); //blocking read so it will stall until there is something in the stream
    ap_uint<1280> element = v_input.data;

    ap_uint<256> u = element(1023,768);
    ap_uint<256> v = n;
    ap_uint<256> x1 = 1;
    ap_uint<256> x2 = 0;
    ap_uint<256> opX;

    INV_MOD:while (u != 1 && v != 1) {
        while(u[0] == 0){
            u = u >> 1;
            if(x1[0] == 0){
                x1 = x1 >> 1;
            }else{
                x1 = (ap_uint<257>(x1 + n)) >> 1;
            }
        }
        while(v[0] == 0){
            v = v >> 1;
            if(x2[0] == 0){
                x2 = x2 >> 1;
            }else{
                x2 = (ap_uint<257>(x2 + n)) >> 1;
            }
        }
        if(u >= v){
            u = u - v;
            if(x1 > x2){
                x1 = x1 - x2;
            }else{
                x1 = (x1 - x2) + n;
            }
        }else{
            v = v - u;
            if(x2 > x1){
                x2 = x2 - x1;
            }else{
                x2 = (x2 - x1) + n;
            }
        }
    }

    if(u == 1){
        if(x1 > n){
            opX = x1 - n;
        }else{
            opX =  x1;
        }
    }else{
        if(x2 > n){
            opX = x2 - n;
        }else{
            opX = x2;
        }
    }

    ap_axiu<768, 0, 0, 0> v_output1;
    ap_uint<768> result1;
    result1(255,0) = element(767,512); //hash
    result1(511,256) = opX; //s_inv
    result1(767,512) = element(1279,1024); //r
    v_output1.data = result1;
    
    ap_axiu<1024, 0, 0, 0> v_output2;
    ap_uint<1024> result2;
    result2(255,0) = element(255,0); //Py
    result2(511,256) = element(511,256); //Px
    result2(767,512) = opX; //s_inv
    result2(1023,768) = element(1279,1024); //r
    v_output2.data = result2;
    
    tx1.write(v_output1);
    tx2.write(v_output2);

}}