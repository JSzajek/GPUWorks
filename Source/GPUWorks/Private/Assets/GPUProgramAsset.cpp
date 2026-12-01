#include "Assets/GPUProgramAsset.h"

#include "GPUWorksLog.h"

FString UGPUProgramAsset::GetSourceCodeForBackend(EGPUBackend backend) const
{
    switch (backend)
    {
        case EGPUBackend::OpenCL:
        {
            if (Language == EGPUProgramLanguage::OpenCL)
            {
                return OpenCLSource;
            }
            break;
        }
        case EGPUBackend::CUDA:
        {
            if (Language == EGPUProgramLanguage::CUDA)
            {
                return CUDASource;
            }
            break;
        }
        default:
            break;
    }

    UE_LOG(LogGPUWorks, Warning, TEXT("Requested backend does not match program asset language!"));
    return FString();
}

FString UGPUProgramAsset::GetSourceCodeForBackend(Gpu::Backend backend) const
{
    switch (backend)
    {
        case Gpu::Backend::OpenCL:
        {
            if (Language == EGPUProgramLanguage::OpenCL)
            {
                return OpenCLSource;
            }
            break;
        }
        case Gpu::Backend::CUDA:
        {
            if (Language == EGPUProgramLanguage::CUDA)
            {
                return CUDASource;
            }
            break;
        }
        default:
            break;
    }

    UE_LOG(LogGPUWorks, Warning, TEXT("Requested backend does not match program asset language!"));
    return FString();
}

FString UGPUProgramAsset::GetSourceCodeForLanguage(EGPUProgramLanguage language) const
{
    switch (language)
    {
        case EGPUProgramLanguage::OpenCL:
            return OpenCLSource;
        case EGPUProgramLanguage::CUDA:
            return CUDASource;
        case EGPUProgramLanguage::Shared:
            return SharedSource;
        default:
            break;
	}
    UE_LOG(LogGPUWorks, Warning, TEXT("Requested language does not match program asset language!"));
    return FString();
}

void UGPUProgramAsset::SetSourceCodeForBackend(EGPUBackend backend,
                                               const FString& source)

{
    switch (backend)
    {
        case EGPUBackend::OpenCL:
        {
            if (Language == EGPUProgramLanguage::OpenCL)
            {
                OpenCLSource = source;
            }
            else
            {
                UE_LOG(LogGPUWorks, Warning, TEXT("Requested backend does not match program asset language!"));
            }
            break;
        }
        case EGPUBackend::CUDA:
        {
            if (Language == EGPUProgramLanguage::CUDA)
            {
                CUDASource = source;
            }
            else
            {
                UE_LOG(LogGPUWorks, Warning, TEXT("Requested backend does not match program asset language!"));
            }
            break;
        }
        default:
        {
            UE_LOG(LogGPUWorks, Warning, TEXT("Requested backend does not match program asset language!"));
            break;
        }
    }
}

void UGPUProgramAsset::SetSourceCodeForBackend(Gpu::Backend backend,
                                               const FString& source)
{
    switch (backend)
    {
        case Gpu::Backend::OpenCL:
        {
            if (Language == EGPUProgramLanguage::OpenCL)
            {
                OpenCLSource = source;
            }
            else
            {
                UE_LOG(LogGPUWorks, Warning, TEXT("Requested backend does not match program asset language!"));
            }
            break;
        }
        case Gpu::Backend::CUDA:
        {
            if (Language == EGPUProgramLanguage::CUDA)
            {
                CUDASource = source;
            }
            else
            {
                UE_LOG(LogGPUWorks, Warning, TEXT("Requested backend does not match program asset language!"));
            }
            break;
        }
        default:
        {
            UE_LOG(LogGPUWorks, Warning, TEXT("Requested backend does not match program asset language!"));
            break;
        }
    }
}

void UGPUProgramAsset::SetSourceCodeForLanguage(EGPUProgramLanguage language,
                                                const FString& source)
{
    switch (language)
    {
        case EGPUProgramLanguage::OpenCL:
        {
            OpenCLSource = source;
            break;
        }
        case EGPUProgramLanguage::CUDA:
        {
            CUDASource = source;
            break;
        }
        case EGPUProgramLanguage::Shared:
        {
            SharedSource = source;
            break;
        }
        default:
        {
            UE_LOG(LogGPUWorks, Warning, TEXT("Requested language does not match program asset language!"));
            break;
        }
	}
}
