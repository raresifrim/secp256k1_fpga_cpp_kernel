#define  AP_INT_MAX_W 1706

#include <ap_int.h>
#include <ap_axi_sdata.h>
#include <hls_stream.h>

ap_uint<256> p22 = ap_uint<256>("0xFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEFFFFFC2F");

void subMod22(ap_uint<256> opA, ap_uint<256> opB, ap_uint<256>& result) {
    ap_uint<257> sum;
    if (opA >= opB) {
        sum = opA - opB;
    } else {
        sum = opA + p22;
        sum -= opB;
    }
    result = sum;
}


void addMod22(ap_uint<256> opA, ap_uint<256> opB, ap_uint<256>& result) {
    ap_uint<257> sum = opA + opB;
    if (sum >= p22) {
        sum -= p22;
    }
    result = sum;
}

void productMod_p22(ap_uint<256> a, ap_uint<256> b, ap_uint<256>& result) {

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

        addMod22(k, c0, result);
        addMod22(result, w1, result);
        addMod22(result, w2, result);
        addMod22(result, w3, result);
        addMod22(result, w4, result);
        addMod22(result, w5, result);
        addMod22(result, w6, result);
        addMod22(result, c1, result);
        
        if (result >= p22) {
            result -= p22;
        }
}

void addJacobian22(ap_uint<256> X1,
                     ap_uint<256> Y1,
                     ap_uint<256> Z1,
                     ap_uint<256> X2,
                     ap_uint<256> Y2,
                     ap_uint<256> Z2,
                     ap_uint<256>& X3,
                     ap_uint<256>& Y3,
                     ap_uint<256>& Z3) {

#pragma HLS inline
#pragma HLS allocation function instances=productMod_p22 limit=1
#pragma HLS allocation function instances=addMod22 limit=1
#pragma HLS allocation function instances=subMod22 limit=1


    ap_uint<256> I1, I2, J1, J2, U1, U2, H, F, K1, K2, V, G, R;
    ap_uint<256> tmpX, tmp2V, tmp2, tmp4, tmp5, tmp6, tmp7;
    
    productMod_p22(Z1, Z1, I1);
    productMod_p22(Z2, Z2, I2);
    productMod_p22(X1, I2, U1);
    productMod_p22(X2, I1, U2);
    productMod_p22(I1, Z1, J1);
    productMod_p22(I2, Z2, J2);
    subMod22(U1, U2, H);
    addMod22(H, H, F);
    productMod_p22(Y1, J2, K1);
    productMod_p22(Y2, J1, K2);
    productMod_p22(F, F, F);
    subMod22(K1, K2, R);
    addMod22(K1, K2, tmpX);
    productMod_p22(U1, F, V);
    productMod_p22(F, H, G);
    addMod22(R, R, R);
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
        productMod_p22(R, R, tmpX);
        addMod22(V, V, tmp2V);
        addMod22(tmpX, G, tmpX);
        subMod22(tmpX, tmp2V, X3);
        subMod22(V, X3, tmp2);
        productMod_p22(tmp2, R, tmp2);
        productMod_p22(K1, G, tmp4);
        addMod22(tmp4, tmp4, tmp4);
        subMod22(tmp2, tmp4, Y3);
        addMod22(Z1, Z2, tmp5);
        productMod_p22(tmp5, tmp5, tmp5);
        addMod22(I1, I2, tmp6);
        subMod22(tmp5, tmp6, tmp7);
        productMod_p22(tmp7, H, Z3);
    }
}

void doubleJacobian22(ap_uint<256> X1, ap_uint<256> Y1, ap_uint<256> Z1, ap_uint<256>& X2, ap_uint<256>& Y2, ap_uint<256>& Z2) {

#pragma HLS inline
#pragma HLS allocation function instances=productMod_p22 limit=1
#pragma HLS allocation function instances=addMod22 limit=1
#pragma HLS allocation function instances=subMod22 limit=1


    ap_uint<256> N,E,B,L,S,M;
    ap_uint<256> tmp1,tmp2,tmp3,tmp4,tmp5,tmp6,tmp7,tmp8,tmp9,tmp10,tmp11;
    ap_uint<4> state = 0;
    
    productMod_p22(Z1, Z1, N); productMod_p22(Y1, Y1, E);
    productMod_p22(X1, X1, B); productMod_p22(E, E, L); addMod22(X1, E, tmp1);
    productMod_p22(tmp1, tmp1, tmp1); addMod22(B, L, tmp2);
    subMod22(tmp1, tmp2, tmp3); addMod22(B, B, tmp5);
    addMod22(tmp3, tmp3, S); addMod22(tmp5, B, M);
    addMod22(S, S, tmp6); productMod_p22(M, M, tmp7);
    subMod22(tmp7, tmp6, X2); //x2
    subMod22(S, X2, tmp8); addMod22(L, L, tmp9);
    productMod_p22(tmp8, M, tmp8); addMod22(tmp9, tmp9, tmp9);
    addMod22(tmp9, tmp9, tmp9); addMod22(Y1, Z1, tmp10);
    subMod22(tmp8, tmp9, Y2); productMod_p22(tmp10, tmp10, tmp10); addMod22(E, N, tmp11);
    subMod22(tmp10, tmp11, Z2);
    
}

void dotProduct22(ap_uint<85> s, ap_uint<256> X, ap_uint<256> Y, ap_uint<256> Z, ap_uint<256>& x, ap_uint<256>& y, ap_uint<256>& z){

#pragma HLS inline

    ap_uint<256> RX = x;
    ap_uint<256> RY = y;
    ap_uint<256> RZ = z;

    ap_uint<256> tmpX, tmpY, tmpZ, tmpRX, tmpRY, tmpRZ;

   for (int i = 0; i < 85; i++) {
        addJacobian22(RX, RY, RZ, X, Y, Z, tmpRX, tmpRY, tmpRZ);
        doubleJacobian22(X, Y, Z, tmpX, tmpY, tmpZ);
        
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
void secp256k1_dotproduct22(hls::stream<ap_axiu<1706, 0, 0, 0>>& rx,
                      hls::stream<ap_axiu<1621, 0, 0, 0>>& tx) {

#pragma HLS interface ap_ctrl_none port=return //free running kernel

    ap_axiu<1706, 0, 0, 0> v_input = rx.read(); //blocking read so it will stall until there is something in the stream
    ap_uint<1706> element = v_input.data;
    
    ap_uint<85> s = element(1620,1536); 

    ap_uint<256> X = element(1535,1280); //PX
    ap_uint<256> Y = element(1279,1024); //PY
    ap_uint<256> Z = element(1023,768);  //PZ

    ap_uint<256> RX = element(767,512);
    ap_uint<256> RY = element(511,256);
    ap_uint<256> RZ = element(255,0);

    dotProduct22(s, X, Y, Z, RX, RY, RZ);

    ap_axiu<1621, 0, 0, 0> v_output;
    ap_uint<1621> result;
    result(255,0) = RZ;
    result(511,256) = RY;
    result(767,512) = RX;
    result(1023,768) = Z;
    result(1279,1024) = Y;
    result(1535,1280) = X;
    result(1620,1536) = element(1705,1621); //other half of u2
    v_output.data = result;
    tx.write(v_output);

}}