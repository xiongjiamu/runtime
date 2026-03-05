#include <cuda_runtime.h>

#include <cstdint>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

static std::string cudaErrorToString(cudaError_t err) {
    return std::string(cudaGetErrorName(err)) + ": " + cudaGetErrorString(err);
}

static int getP2PAttr(int attr, int src, int dst, bool &ok) {
    int value = -1;
    cudaError_t err = cudaDeviceGetP2PAttribute(&value, static_cast<cudaDeviceP2PAttr>(attr), src, dst);
    ok = (err == cudaSuccess);
    return value;
}

static std::string decodeAtomicCaps(unsigned int caps) {
    if (caps == 0) {
        return "none";
    }
    std::string out;
    auto add = [&](const char *s) {
        if (!out.empty()) out += ",";
        out += s;
    };
    if (caps & cudaAtomicCapabilitySigned) add("signed");
    if (caps & cudaAtomicCapabilityUnsigned) add("unsigned");
    if (caps & cudaAtomicCapabilityReduction) add("reduction");
    if (caps & cudaAtomicCapabilityScalar32) add("scalar32");
    if (caps & cudaAtomicCapabilityScalar64) add("scalar64");
    if (caps & cudaAtomicCapabilityScalar128) add("scalar128");
    if (caps & cudaAtomicCapabilityVector32x4) add("vector32x4");
    return out;
}

int main() {
    int runtimeVersion = 0;
    int driverVersion = 0;
    cudaRuntimeGetVersion(&runtimeVersion);
    cudaDriverGetVersion(&driverVersion);
    std::cout << "CUDA runtime version: " << runtimeVersion
              << " | driver version: " << driverVersion << "\n";

    int deviceCount = 0;
    cudaError_t err = cudaGetDeviceCount(&deviceCount);
    if (err != cudaSuccess) {
        std::cerr << "cudaGetDeviceCount failed: " << cudaErrorToString(err) << "\n";
        return 1;
    }

    std::cout << "Detected CUDA devices: " << deviceCount << "\n";
    if (deviceCount < 2) {
        std::cerr << "Need at least 2 CUDA devices for P2P testing.\n";
        return 2;
    }

    for (int i = 0; i < deviceCount; ++i) {
        cudaDeviceProp prop{};
        cudaError_t propErr = cudaGetDeviceProperties(&prop, i);
        if (propErr != cudaSuccess) {
            std::cerr << "cudaGetDeviceProperties(" << i << ") failed: "
                      << cudaErrorToString(propErr) << "\n";
            return 3;
        }
        std::cout << "GPU " << i << ": " << prop.name
                  << " | CC " << prop.major << "." << prop.minor << "\n";
    }

    std::cout << "\nP2P capability matrix (src -> dst):\n";
    std::cout << "Columns: AccessSupported, NativeAtomicSupported, "
                 "OnlyPartialNativeAtomicSupported, PerformanceRank\n\n";

    const std::vector<cudaAtomicOperation> operations = {
        cudaAtomicOperationIntegerAdd,
        cudaAtomicOperationIntegerMin,
        cudaAtomicOperationIntegerMax,
        cudaAtomicOperationIntegerIncrement,
        cudaAtomicOperationIntegerDecrement,
        cudaAtomicOperationAnd,
        cudaAtomicOperationOr,
        cudaAtomicOperationXOR,
        cudaAtomicOperationExchange,
        cudaAtomicOperationCAS,
        cudaAtomicOperationFloatAdd,
        cudaAtomicOperationFloatMin,
        cudaAtomicOperationFloatMax,
    };
    const std::vector<const char *> opNames = {
        "IntAdd", "IntMin", "IntMax", "IntInc", "IntDec", "And", "Or",
        "Xor", "Exch", "CAS", "FAdd", "FMin", "FMax",
    };

    for (int src = 0; src < deviceCount; ++src) {
        for (int dst = 0; dst < deviceCount; ++dst) {
            if (src == dst) {
                continue;
            }

            int canAccess = 0;
            cudaError_t accessErr = cudaDeviceCanAccessPeer(&canAccess, src, dst);
            if (accessErr != cudaSuccess) {
                std::cout << "GPU " << src << " -> GPU " << dst
                          << " | cudaDeviceCanAccessPeer error: "
                          << cudaErrorToString(accessErr) << "\n";
                continue;
            }

            // Try to enable peer access to avoid querying a disabled link.
            cudaError_t enableErr = cudaSuccess;
            if (canAccess) {
                cudaError_t setErr = cudaSetDevice(src);
                if (setErr == cudaSuccess) {
                    enableErr = cudaDeviceEnablePeerAccess(dst, 0);
                    if (enableErr == cudaErrorPeerAccessAlreadyEnabled) {
                        enableErr = cudaSuccess;
                    }
                } else {
                    enableErr = setErr;
                }
            }

            bool okAccessAttr = false;
            bool okAtomicAttr = false;
            bool okPartialAtomicAttr = false;
            bool okRankAttr = false;

            int accessAttr = getP2PAttr(cudaDevP2PAttrAccessSupported, src, dst, okAccessAttr);
            int atomicAttr = getP2PAttr(cudaDevP2PAttrNativeAtomicSupported, src, dst, okAtomicAttr);
            int partialAtomicAttr = getP2PAttr(cudaDevP2PAttrOnlyPartialNativeAtomicSupported, src, dst, okPartialAtomicAttr);
            int rankAttr = getP2PAttr(cudaDevP2PAttrPerformanceRank, src, dst, okRankAttr);

            std::cout << "GPU " << src << " -> GPU " << dst
                      << " | canAccessPeer=" << canAccess
                      << " | enablePeerAccess="
                      << (enableErr == cudaSuccess ? "ok" : cudaErrorToString(enableErr))
                      << " | AccessSupported=";

            if (okAccessAttr) {
                std::cout << accessAttr;
            } else {
                std::cout << "N/A";
            }

            std::cout << " | NativeAtomicSupported=";
            if (okAtomicAttr) {
                std::cout << atomicAttr;
            } else {
                std::cout << "N/A";
            }

            std::cout << " | OnlyPartialNativeAtomicSupported=";
            if (okPartialAtomicAttr) {
                std::cout << partialAtomicAttr;
            } else {
                std::cout << "N/A";
            }

            std::cout << " | PerformanceRank=";
            if (okRankAttr) {
                std::cout << rankAttr;
            } else {
                std::cout << "N/A";
            }

            std::cout << "\n";

            std::vector<unsigned int> caps(operations.size(), 0);
            cudaGetLastError(); // clear sticky async error state before query
            cudaError_t capErr = cudaDeviceGetP2PAtomicCapabilities(
                caps.data(), operations.data(), static_cast<unsigned int>(operations.size()), src, dst);
            if (capErr != cudaSuccess) {
                std::cout << "  atomic-capabilities: error: " << cudaErrorToString(capErr) << "\n";
            } else {
                std::cout << "  atomic-capabilities:";
                for (size_t i = 0; i < operations.size(); ++i) {
                    std::cout << " " << opNames[i]
                              << "=0x" << std::hex << caps[i] << std::dec
                              << "(" << decodeAtomicCaps(caps[i]) << ")";
                }
                std::cout << "\n";
            }
        }
    }

    std::cout << "\nInterpretation: NativeAtomicSupported=1 means remote atomics over P2P are supported for that direction.\n";
    return 0;
}
