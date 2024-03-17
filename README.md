# secp256k1 CPP FPGA Kernel

## About

This is a C++ Hardware Kernel developed for FPGA using the Vitis toolchain which implements an optimized version of the secp256k1 signature verification function which can be found in the [Vitis_Libraries](https://github.com/Xilinx/Vitis_Libraries).

As stated by Xilinx, their version is able to verify one signature in about 0.9 ms which is constant regardeless of the number of signatures sent. This means that the maximum theoretical number of signatures that can be verified per second is about 1000/0.9 = 1111 verfications/second.

This is less than the OpenSSL implementation on CPU which reaches about 2300 verifications/s and way slower than the [libsecp256k1 library](https://github.com/bitcoin-core/secp256k1) which can reach 21000 verifications/s as stated [here](https://coinexsmartchain.medium.com/acceleration-of-ecdsa-verification-with-endomorphism-mapping-of-secp256k1-126e77a51dba)

The goal was to increase the throughput of the FPGA C++ Kernel as part of the research for an accelerated hybrid blockchain database. The main project can be found [here](https://github.com/dloghin/accelerated-hybrid-blockchain-database) 

The C++ Kernel was optimezed and configured to work for two FPGA platforms at the moment: The Varium C1100 (U55N) and the Alveo U250. There are two versions of the design, one with two pipeline stages for the point multiplication step for Varium C1100 and one with three stages pipeline stages for Alveo U250. Other than that the rest of the C++ kernels are the same for the two boards.

The current implementation also includes the sha3 hash function from the Vitis library as we assume that the messages that will be verified are not hashed.

We reached a maximum of 12150 verifications/second the Varium FPGA and 18060 verifications/second on the Alveo U250 FPGA, both running at 125MHz.

This work was supported in part by AMD under the Heterogeneous Accelerated Compute Clusters (HACC) program (formerly known as the XACC program - Xilinx Adaptive Compute Cluster program). We would like to thank them for providing us access to the Alveo U250 platform.

## Publications

For more detailed information and paper reference, please refer to the following paper:
`Rares Ifrim, Dumitrel Loghin and Decebal Popescu, "Baldur: A Hybrid Blockchain Database with FPGA or GPU Acceleration", Proceedings of the 1st Workshop on Verifiable Database Systems, 2023.`
```
@inproceedings{ifrim2023baldur,
  title={Baldur: A Hybrid Blockchain Database with FPGA or GPU Acceleration},
  author={Ifrim, Rares and Loghin, Dumitrel and Popescu, Decebal},
  booktitle={Proceedings of the 1st Workshop on Verifiable Database Systems},
  pages={19--27},
  year={2023},
  isbn = {9798400707759},
  publisher = {Association for Computing Machinery},
  url = {https://doi.org/10.1145/3595647.3595650},
  doi = {10.1145/3595647.3595650}
}
```
