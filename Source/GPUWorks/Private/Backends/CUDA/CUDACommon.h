#pragma once

#if GPUWORKS_WITH_CUDA

#include <cuda.h>

#if GPUWORKS_WITH_NVRTC
#include <nvrtc.h>
#endif

#include <string>

#include "Private/GPUWorksLog.h"

namespace Gpu::CUDA
{
    inline std::string GetCudaErrorString(CUresult Result)
    {
        const char* String = nullptr;
        cuGetErrorString(Result, &String);

        return String ? String : "Unknown CUDA error";
    }

    inline std::string GetNvrtcErrorString(nvrtcResult Result)
    {
    #if GPUWORKS_WITH_NVRTC
        const char* String = nvrtcGetErrorString(Result);
        return String ? String : "Unknown NVRTC error";
    #else
		return "NVRTC Not Supported";
    #endif
    }

    class ContextGuard
    {
    public:
        explicit ContextGuard(CUcontext Context)
        {
            cuCtxGetCurrent(&PreviousContext);

            if (PreviousContext != Context)
            {
                cuCtxSetCurrent(Context);
                bChanged = true;
            }
        }

        ~ContextGuard()
        {
            if (bChanged)
            {
                cuCtxSetCurrent(PreviousContext);
            }
        }

        ContextGuard(const ContextGuard&) = delete;
        ContextGuard& operator=(const ContextGuard&) = delete;

    private:
        CUcontext PreviousContext = nullptr;
        bool bChanged = false;
    };

    inline void LogCUDAError(const std::string& message)
    {
        UE_LOG(LogGPUWorks, Warning, TEXT("%s"), *FString(message.c_str()));
    }
}

#endif