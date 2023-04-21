#define  AP_INT_MAX_W 1962

#include <ap_int.h>
#include <ap_axi_sdata.h>
#include <hls_stream.h>

ap_uint<256> p12 = ap_uint<256>("0xFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEFFFFFC2F");

void subMod12(ap_uint<256> opA, ap_uint<256> opB, ap_uint<256>& result) {

    ap_uint<257> sum;
    if (opA >= opB) {
        sum = opA - opB;
    } else {
        sum = opA + p12;
        sum -= opB;
    }
    result = sum;
}


void addMod12(ap_uint<256> opA, ap_uint<256> opB, ap_uint<256>& result) {

    ap_uint<257> sum = opA + opB;
    if (sum >= p12) {
        sum -= p12;
    }
    result = sum;
}

void productMod_p12(ap_uint<256> a, ap_uint<256> b, ap_uint<256>& result) {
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

        addMod12(k, c0, result);
        addMod12(result, w1, result);
        addMod12(result, w2, result); 
        addMod12(result, w3, result);
        addMod12(result, w4, result); 
        addMod12(result, w5, result); 
        addMod12(result, w6, result);
        addMod12(result, c1, result);

        if (result >= p12) {
            result -= p12;
        }
}

void addJacobian12(ap_uint<256> X1,
                  ap_uint<256> Y1,
                  ap_uint<256> Z1,
                  ap_uint<256> X2,
                  ap_uint<256> Y2,
                  ap_uint<256> Z2,
                  ap_uint<256>& X3,
                  ap_uint<256>& Y3,
                  ap_uint<256>& Z3) {

#pragma HLS inline
#pragma HLS allocation function instances=productMod_p12 limit=1
#pragma HLS allocation function instances=addMod12 limit=1
#pragma HLS allocation function instances=subMod12 limit=1

    ap_uint<256> I1, I2, J1, J2, U1, U2, H, F, K1, K2, V, G, R;
    ap_uint<256> tmpX, tmp2V, tmp2, tmp4, tmp5, tmp6, tmp7;
    
    productMod_p12(Z1, Z1, I1);
    productMod_p12(Z2, Z2, I2);
    productMod_p12(X1, I2, U1);
    productMod_p12(X2, I1, U2);
    productMod_p12(I1, Z1, J1);
    productMod_p12(I2, Z2, J2);
    subMod12(U1, U2, H);
    addMod12(H, H, F);
    productMod_p12(Y1, J2, K1);
    productMod_p12(Y2, J1, K2);
    productMod_p12(F, F, F);
    subMod12(K1, K2, R);
    addMod12(K1, K2, tmpX);
    productMod_p12(U1, F, V);
    productMod_p12(F, H, G);
    addMod12(R, R, R);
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
        productMod_p12(R, R, tmpX);
        addMod12(V, V, tmp2V);
        addMod12(tmpX, G, tmpX);
        subMod12(tmpX, tmp2V, X3);
        subMod12(V, X3, tmp2);
        productMod_p12(tmp2, R, tmp2);
        productMod_p12(K1, G, tmp4);
        addMod12(tmp4, tmp4, tmp4);
        subMod12(tmp2, tmp4, Y3);
        addMod12(Z1, Z2, tmp5);
        productMod_p12(tmp5, tmp5, tmp5);
        addMod12(I1, I2, tmp6);
        subMod12(tmp5, tmp6, tmp7);
        productMod_p12(tmp7, H, Z3);
    }
}

void doubleJacobian12(ap_uint<256> X1, ap_uint<256> Y1, ap_uint<256> Z1, ap_uint<256>& X2, ap_uint<256>& Y2, ap_uint<256>& Z2) {

#pragma HLS inline
#pragma HLS allocation function instances=productMod_p12 limit=1
#pragma HLS allocation function instances=addMod12 limit=1
#pragma HLS allocation function instances=subMod12 limit=1
    
    ap_uint<256> N,E,B,L,S,M;
    ap_uint<256> tmp1,tmp2,tmp3,tmp4,tmp5,tmp6,tmp7,tmp8,tmp9,tmp10,tmp11;
    
    productMod_p12(Z1, Z1, N); productMod_p12(Y1, Y1, E);
    productMod_p12(X1, X1, B); productMod_p12(E, E, L); addMod12(X1, E, tmp1);
    productMod_p12(tmp1, tmp1, tmp1); addMod12(B, L, tmp2);
    subMod12(tmp1, tmp2, tmp3); addMod12(B, B, tmp5);
    addMod12(tmp3, tmp3, S); addMod12(tmp5, B, M);
    addMod12(S, S, tmp6); productMod_p12(M, M, tmp7);
    subMod12(tmp7, tmp6, X2); //x2
    subMod12(S, X2, tmp8); addMod12(L, L, tmp9);
    productMod_p12(tmp8, M, tmp8); addMod12(tmp9, tmp9, tmp9);
    addMod12(tmp9, tmp9, tmp9); addMod12(Y1, Z1, tmp10);
    subMod12(tmp8, tmp9, Y2); productMod_p12(tmp10, tmp10, tmp10); addMod12(E, N, tmp11);
    subMod12(tmp10, tmp11, Z2);
}

void dotProduct12(ap_uint<85> s, ap_uint<256>& X, ap_uint<256>& Y, ap_uint<256>& Z, ap_uint<256>& x, ap_uint<256>& y, ap_uint<256>& z){

#pragma HLS inline

    ap_uint<256> RX = x;
    ap_uint<256> RY = y;
    ap_uint<256> RZ = z;

    ap_uint<256> tmpX, tmpY, tmpZ, tmpRX, tmpRY, tmpRZ;
    
    for (int i = 0; i < 85; i++) {
    //#pragma HLS pipeline off
        addJacobian12(RX, RY, RZ, X, Y, Z, tmpRX, tmpRY, tmpRZ);
        doubleJacobian12(X, Y, Z, tmpX, tmpY, tmpZ);
        
        RX = s[i] == 1 ? tmpRX : RX;
        RY = s[i] == 1 ? tmpRY : RY;
        RZ = s[i] == 1 ? tmpRZ : RZ;

        X = tmpX;
        Y = tmpY;
        Z = tmpZ;
    }
    
    x = RX;
    y = RY;
    z = RZ;
}


extern "C" {
void secp256k1_dotproduct12(hls::stream<ap_axiu<1962, 0, 0, 0>>& rx,
                           hls::stream<ap_axiu<1877, 0, 0, 0>>& tx) {

#pragma HLS interface ap_ctrl_none port=return //free running kernel

    ap_axiu<1962, 0, 0, 0> v_input = rx.read(); //blocking read so it will stall until there is something in the stream
    ap_uint<1962> element = v_input.data;
    
    ap_uint<85> s = element(1108,1024); //u1 / 2
    
    ap_uint<256> X = element(1961,1706); //GX
    ap_uint<256> Y = element(1705,1450); //GY
    ap_uint<256> Z = element(1449,1194); //GZ
    
    ap_uint<256> x = element(767,512);
    ap_uint<256> y = element(511,256);
    ap_uint<256> z = element(255,0);

    dotProduct12(s, X, Y, Z, x, y, z);

    ap_axiu<1877, 0, 0, 0> v_output;
    ap_uint<1877> result;
    result(255,0) = z;
    result(511,256) = y;
    result(767,512) = x;
    result(1023,768) = element(1023,768); //r
    result(1108,1024) = element(1193,1109); //other half of u1
    result(1364,1109) = Z; //tempZ
    result(1620,1365) = Y; //tempY
    result(1876,1621) = X; //tempX
    v_output.data = result;
    tx.write(v_output);

}}