#include <ap_int.h>
#include <ap_axi_sdata.h>
#include <hls_stream.h>


void addMod(ap_uint<256> opA, ap_uint<256> opB, ap_uint<256> opM, ap_uint<256>& result) {
#pragma HLS pipeline off
    ap_uint<257> sum = opA + opB;
    if (sum >= opM) {
        sum -= opM;
    }
    result = sum;
}

void productMod_p4(ap_uint<256> a, ap_uint<256> b, ap_uint<256>& result) {
#pragma HLS allocation function instances=addMod limit=1
#pragma HLS pipeline off

        ap_uint<128> aH = a.range(255, 128);
        ap_uint<128> aL = a.range(127, 0);
        ap_uint<128> bH = b.range(255, 128);
        ap_uint<128> bL = b.range(127, 0);

        ap_uint<256> aLbH = aL * bH;
        ap_uint<256> aHbL = aH * bL;
        ap_uint<512> aHbH = aH * bH;
        ap_uint<256> aLbL = aL * bL;
        ap_uint<512> mid = aLbH + aHbL;

        ap_uint<512> mul = (aHbH << 256) + (mid << 128) + aLbL;
        ap_uint<256> P = ap_uint<256>("0xFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEFFFFFC2F");
        ap_uint<256> c0 = mul.range(255, 0);
        ap_uint<256> c1 = mul.range(511, 256);
        ap_uint<256> w1 = 0;
        ap_uint<256> w2 = 0;
        ap_uint<256> w3 = 0;
        ap_uint<256> w4 = 0;
        ap_uint<256> w5 = 0;
        ap_uint<256> w6 = 0;

        w1.range(255, 32) = c1.range(223, 0);
        w2.range(255, 9) = c1.range(246, 0);
        w3.range(255, 8) = c1.range(247, 0);
        w4.range(255, 7) = c1.range(248, 0);
        w5.range(255, 6) = c1.range(249, 0);
        w6.range(255, 4) = c1.range(251, 0);

        ap_uint<256> s1 = c1.range(255, 252) + c1.range(255, 250) + c1.range(255, 249) + c1.range(255, 248) +
                          c1.range(255, 247) + c1.range(255, 224);
        ap_uint<256> k11 = (s1 << 2) + (s1 << 1) + s1;
        ap_uint<256> k = (s1 << 32) + (k11 << 7) + (s1 << 6) + (s1 << 4) + s1;

        addMod(k, c0, P, result);
        addMod(result, w1, P, result);
        addMod(result, w2, P, result);
        addMod(result, w3, P, result);
        addMod(result, w4, P, result);
        addMod(result, w5, P, result);
        addMod(result, w6, P, result);
        addMod(result, c1, P, result);
        
        if (result >= P) {
            result -= P;
        }
}

void fromJacobian(ap_uint<256> sInv, ap_uint<256>X, ap_uint<256>& x){
#pragma HLS allocation function instances=productMod_p4 limit=1
#pragma HLS pipeline off
    ap_uint<256> sInv_2;
    productMod_p4(sInv, sInv, sInv_2);
    productMod_p4(X, sInv_2, x);
}

extern "C" {
void secp256k1_prodmodp4(hls::stream<ap_axiu<768, 0, 0, 0>>& rx,
                        hls::stream<ap_axiu<512, 0, 0, 0>>& tx) {

#pragma HLS interface ap_ctrl_none port=return //free running kernel

    ap_uint<256> p = ap_uint<256>("0xFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEFFFFFC2F");

    ap_axiu<768, 0, 0, 0> v_input = rx.read(); //blocking read so it will stall until there is something in the stream
    ap_uint<768> element = v_input.data;
    
    ap_uint<256> sInv = element(255,0);
    ap_uint<256> X = element(511,256); 
    ap_uint<256> x;

    fromJacobian(sInv, X, x);

    ap_axiu<512, 0, 0, 0> v_output;
    ap_uint<512> result;
    result(255,0) = x; 
    result(511,256) = element(767,512); //r
    v_output.data = result;
    tx.write(v_output);


}}