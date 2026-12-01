#include "Public/GPU/GpuFactory.h"

#include "Backends/OpenCL/OpenCLCore.h"

#if GPUWORKS_WITH_CUDA
#include "Backends/CUDA/CUDACore.h"
#endif

namespace Gpu
{
    std::shared_ptr<ICore> Factory::Create(Backend backend)
    {
        switch (backend)
        {
            case Backend::OpenCL:
                return CreateOpenCL();

            case Backend::CUDA:
                return CreateCUDA();
            default:
                return nullptr;
        }
    }

    std::shared_ptr<ICore> Factory::Create(const FactoryDesc& desc)
    {
        if (std::shared_ptr<ICore> core = Create(desc.mPreferredBackend))
        {
            return core;
        }

        if (!desc.mAllowFallback)
        {
            return nullptr;
        }

        for (Backend backend : GetAvailableBackends())
        {
            if (backend == desc.mPreferredBackend)
            {
                continue;
            }

            if (std::shared_ptr<ICore> core = Create(backend))
            {
                return core;
            }
        }

        return nullptr;
    }

    bool Factory::IsBackendAvailable(Backend backend)
    {
        return Create(backend) != nullptr;
    }

    std::vector<Backend> Factory::GetAvailableBackends()
    {
        std::vector<Backend> out;

        if (CreateOpenCL())
        {
            out.push_back(Backend::OpenCL);
        }

        if (CreateCUDA())
        {
            out.push_back(Backend::CUDA);
        }

        return out;
    }

    std::shared_ptr<ICore> Factory::CreateOpenCL()
    {
        return OpenCL::Core::TryCreate();
    }

    std::shared_ptr<ICore> Factory::CreateCUDA()
    {
    #if GPUWORKS_WITH_CUDA
        return CUDA::Core::TryCreate();
    #else
        return nullptr;
    #endif
    }
}