#define  AP_INT_MAX_W 1920

#include <ap_int.h>
#include <ap_axi_sdata.h>
#include <hls_stream.h>

ap_uint<256> p1 = ap_uint<256>("0xFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEFFFFFC2F");

void subMod1(ap_uint<256> opA, ap_uint<256> opB, ap_uint<256>& result) {

    ap_uint<257> sum;
    if (opA >= opB) {
        sum = opA - opB;
    } else {
        sum = opA + p1;
        sum -= opB;
    }
    result = sum;
}


void addMod1(ap_uint<256> opA, ap_uint<256> opB, ap_uint<256>& result) {

    ap_uint<257> sum = opA + opB;
    if (sum >= p1) {
        sum -= p1;
    }
    result = sum;
}

void productMod_p1(ap_uint<256> a, ap_uint<256> b, ap_uint<256>& result) {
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

        addMod1(k, c0, result);
        addMod1(result, w1, result);
        addMod1(result, w2, result); 
        addMod1(result, w3, result);
        addMod1(result, w4, result); 
        addMod1(result, w5, result); 
        addMod1(result, w6, result);
        addMod1(result, c1, result);

        if (result >= p1) {
            result -= p1;
        }
}

void addJacobian1(ap_uint<256> X1,
                  ap_uint<256> Y1,
                  ap_uint<256> Z1,
                  ap_uint<256> X2,
                  ap_uint<256> Y2,
                  ap_uint<256> Z2,
                  ap_uint<256>& X3,
                  ap_uint<256>& Y3,
                  ap_uint<256>& Z3) {

#pragma HLS inline
#pragma HLS allocation function instances=productMod_p1 limit=1
#pragma HLS allocation function instances=addMod1 limit=1
#pragma HLS allocation function instances=subMod1 limit=1

    ap_uint<256> I1, I2, J1, J2, U1, U2, H, F, K1, K2, V, G, R;
    ap_uint<256> tmpX, tmp2V, tmp2, tmp4, tmp5, tmp6, tmp7;
    
    productMod_p1(Z1, Z1, I1);
    productMod_p1(Z2, Z2, I2);
    productMod_p1(X1, I2, U1);
    productMod_p1(X2, I1, U2);
    productMod_p1(I1, Z1, J1);
    productMod_p1(I2, Z2, J2);
    subMod1(U1, U2, H);
    addMod1(H, H, F);
    productMod_p1(Y1, J2, K1);
    productMod_p1(Y2, J1, K2);
    productMod_p1(F, F, F);
    subMod1(K1, K2, R);
    addMod1(K1, K2, tmpX);
    productMod_p1(U1, F, V);
    productMod_p1(F, H, G);
    addMod1(R, R, R);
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
        productMod_p1(R, R, tmpX);
        addMod1(V, V, tmp2V);
        addMod1(tmpX, G, tmpX);
        subMod1(tmpX, tmp2V, X3);
        subMod1(V, X3, tmp2);
        productMod_p1(tmp2, R, tmp2);
        productMod_p1(K1, G, tmp4);
        addMod1(tmp4, tmp4, tmp4);
        subMod1(tmp2, tmp4, Y3);
        addMod1(Z1, Z2, tmp5);
        productMod_p1(tmp5, tmp5, tmp5);
        addMod1(I1, I2, tmp6);
        subMod1(tmp5, tmp6, tmp7);
        productMod_p1(tmp7, H, Z3);
    }
}

void doubleJacobian1(ap_uint<256> X1, ap_uint<256> Y1, ap_uint<256> Z1, ap_uint<256>& X2, ap_uint<256>& Y2, ap_uint<256>& Z2) {

#pragma HLS inline
#pragma HLS allocation function instances=productMod_p1 limit=1
#pragma HLS allocation function instances=addMod1 limit=1
#pragma HLS allocation function instances=subMod1 limit=1
    
    ap_uint<256> N,E,B,L,S,M;
    ap_uint<256> tmp1,tmp2,tmp3,tmp4,tmp5,tmp6,tmp7,tmp8,tmp9,tmp10,tmp11;
    
    productMod_p1(Z1, Z1, N); productMod_p1(Y1, Y1, E);
    productMod_p1(X1, X1, B); productMod_p1(E, E, L); addMod1(X1, E, tmp1);
    productMod_p1(tmp1, tmp1, tmp1); addMod1(B, L, tmp2);
    subMod1(tmp1, tmp2, tmp3); addMod1(B, B, tmp5);
    addMod1(tmp3, tmp3, S); addMod1(tmp5, B, M);
    addMod1(S, S, tmp6); productMod_p1(M, M, tmp7);
    subMod1(tmp7, tmp6, X2); //x2
    subMod1(S, X2, tmp8); addMod1(L, L, tmp9);
    productMod_p1(tmp8, M, tmp8); addMod1(tmp9, tmp9, tmp9);
    addMod1(tmp9, tmp9, tmp9); addMod1(Y1, Z1, tmp10);
    subMod1(tmp8, tmp9, Y2); productMod_p1(tmp10, tmp10, tmp10); addMod1(E, N, tmp11);
    subMod1(tmp10, tmp11, Z2);
}

void dotProduct1(ap_uint<128> s, ap_uint<256>& X, ap_uint<256>& Y, ap_uint<256>& Z, ap_uint<256>& x, ap_uint<256>& y, ap_uint<256>& z){

#pragma HLS inline

    ap_uint<256> RX = 1;
    ap_uint<256> RY = 1;
    ap_uint<256> RZ = 0;

    ap_uint<256> tmpX, tmpY, tmpZ, tmpRX, tmpRY, tmpRZ;
    
    for (int i = 0; i < 128; i++) {
    //#pragma HLS pipeline off
        addJacobian1(RX, RY, RZ, X, Y, Z, tmpRX, tmpRY, tmpRZ);
        doubleJacobian1(X, Y, Z, tmpX, tmpY, tmpZ);
        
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
void secp256k1_dotproduct1(hls::stream<ap_axiu<512, 0, 0, 0>>& rx,
                           hls::stream<ap_axiu<1920, 0, 0, 0>>& tx) {

#pragma HLS interface ap_ctrl_none port=return //free running kernel

    ap_axiu<512, 0, 0, 0> v_input = rx.read(); //blocking read so it will stall until there is something in the stream
    ap_uint<512> element = v_input.data;
    
    ap_uint<128> s = element(127,0); //u1 / 2
    
    ap_uint<256> X = ap_uint<256>("0x79BE667EF9DCBBAC55A06295CE870B07029BFCDB2DCE28D959F2815B16F81798"); //GX
    ap_uint<256> Y = ap_uint<256>("0x483ADA7726A3C4655DA4FBFC0E1108A8FD17B448A68554199C47D08FFB10D4B8"); //GY
    ap_uint<256> Z = ap_uint<256>(1);
    ap_uint<256> x;
    ap_uint<256> y;
    ap_uint<256> z;

    dotProduct1(s, X, Y, Z, x, y, z);

    ap_axiu<1920, 0, 0, 0> v_output;
    ap_uint<1920> result;
    result(255,0) = z;
    result(511,256) = y;
    result(767,512) = x;
    result(1023,768) = element(511,256); //r
    result(1151,1024) = element(255,128); //other half of u1
    result(1407,1152) = Z; //tempZ
    result(1663,1408) = Y; //tempY
    result(1919,1664) = X; //tempX
    v_output.data = result;
    tx.write(v_output);

}}