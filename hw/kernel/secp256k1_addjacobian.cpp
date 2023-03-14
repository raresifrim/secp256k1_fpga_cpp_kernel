#include <ap_int.h>
#include <ap_axi_sdata.h>
#include <hls_stream.h>

ap_uint<256> p = ap_uint<256>("0xFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEFFFFFC2F");

void sub(ap_uint<256> opA, ap_uint<256> opB, ap_uint<256>& result) {

    ap_uint<257> sum;
    if (opA >= opB) {
        sum = opA - opB;
    } else {
        sum = opA + p;
        sum -= opB;
    }
    result = sum;
}


void add(ap_uint<256> opA, ap_uint<256> opB, ap_uint<256>& result) {
   
    ap_uint<257> sum = opA + opB;
    if (sum >= p) {
        sum -= p;
    }
    result = sum;
}

void prod(ap_uint<256> a, ap_uint<256> b, ap_uint<256>& result) {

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

        add(k, c0, result); 
        add(result, w1, result);
        add(result, w2, result);
        add(result, w3, result);
        add(result, w4, result);
        add(result, w5, result);
        add(result, w6, result);
        add(result, c1, result);
        
        if (result >= p) {
            result -= p;
        }
}

void addJacobian(ap_uint<256> X1,
                     ap_uint<256> Y1,
                     ap_uint<256> Z1,
                     ap_uint<256> X2,
                     ap_uint<256> Y2,
                     ap_uint<256> Z2,
                     ap_uint<256>& X3,
                     ap_uint<256>& Y3,
                     ap_uint<256>& Z3) {

    #pragma HLS allocation function instances=prod limit=1
    #pragma HLS allocation function instances=add limit=1
    #pragma HLS allocation function instances=sub limit=1
    #pragma HLS inline

    ap_uint<256> I1, I2, J1, J2, U1, U2, H, F, K1, K2, V, G, R;
    ap_uint<256> tmpX, tmp2V, tmp2, tmp4, tmp5, tmp6, tmp7;
    
    prod(Z1, Z1, I1);
    prod(Z2, Z2, I2);
    prod(X1, I2, U1);
    prod(X2, I1, U2);
    prod(I1, Z1, J1);
    prod(I2, Z2, J2);
    sub(U1, U2, H);
    add(H, H, F);
    prod(Y1, J2, K1);
    prod(Y2, J1, K2);
    prod(F, F, F);
    sub(K1, K2, R);
    add(K1, K2, tmpX);
    prod(U1, F, V);
    prod(F, H, G);
    add(R, R, R);
    if (Z2 == 0) {
        X3 = X1;
        Y3 = Y1;
        Z3 = Z1;        	
    } else if (Z1 == 0) {
        X3 = X2;
        Y3 = Y2;
        Z3 = Z2;        	   
    } else if (tmpX == 0) {
        X3 = 1;
        Y3 = 1;
        Z3 = 0;
    } else{
        prod(R, R, tmpX);
        add(V, V, tmp2V);
        add(tmpX, G, tmpX);
        sub(tmpX, tmp2V, X3);
        sub(V, X3, tmp2);
        prod(tmp2, R, tmp2);
        prod(K1, G, tmp4);
        add(tmp4, tmp4, tmp4);
        sub(tmp2, tmp4, Y3);
        add(Z1, Z2, tmp5);
        prod(tmp5, tmp5, tmp5);
        add(I1, I2, tmp6);
        sub(tmp5, tmp6, tmp7);
        prod(tmp7, H, Z3);
    }
}

extern "C" {
void secp256k1_addjacobian(hls::stream<ap_axiu<1024, 0, 0, 0>>& rx1,
                           hls::stream<ap_axiu<768, 0, 0, 0>>& rx2,
                           hls::stream<ap_axiu<768, 0, 0, 0>>& tx) {

#pragma HLS interface ap_ctrl_none port=return //free running kernel

    ap_axiu<1024, 0, 0, 0> v_input1 = rx1.read(); //blocking read so it will stall until there is something in the stream
    ap_uint<1024> element1 = v_input1.data;

    ap_axiu<768, 0, 0, 0> v_input2 = rx2.read(); //blocking read so it will stall until there is something in the stream
    ap_uint<768> element2 = v_input2.data;

    ap_uint<256> X1 = element1(767, 512);
    ap_uint<256> Y1 = element1(511, 256);
    ap_uint<256> Z1 = element1(255, 0);

    ap_uint<256> X2 = element2(767, 512);
    ap_uint<256> Y2 = element2(511, 256);
    ap_uint<256> Z2 = element2(255, 0);

    ap_uint<256> X3, Y3, Z3;

    addJacobian(X1,Y1,Z1,
                X2,Y2,Z2,
                X3,Y3,Z3);

    ap_axiu<768, 0, 0, 0> v_output;
    ap_uint<768> result;
    result(255,0) = Z3;
    result(511,256) = X3;
    result(767,512) = element1(1023,768); //r
    v_output.data = result;
    tx.write(v_output);

}}