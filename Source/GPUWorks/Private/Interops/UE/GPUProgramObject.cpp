#include "Interops/UE/GPUProgramObject.h"
#include "Interops/UE/GPUContextObject.h"
#include "Interops/UE/GPUBufferObject.h"
#include "Interops/UE/GPUImageObject.h"

#include "Assets/GPUProgramAsset.h"

bool UGPUProgramObject::BuildFromSource(UGPUContextObject* contextObject,
                                        EGPUProgramLanguage language,
                                        const FString& source)
{
    if (!contextObject || !contextObject->GetContext())
    {
        mLastBuildLog = TEXT("Invalid GPU context.");
        return false;
    }

    std::string buildLog;
    mpProgram = contextObject->GetContext()->CreateProgramFromSource(TCHAR_TO_UTF8(*source),
                                                                     ConvertToGpuProgramLanguage(language),
                                                                     &buildLog);

    mLastBuildLog = UTF8_TO_TCHAR(buildLog.c_str());
    return mpProgram != nullptr;
}

bool UGPUProgramObject::BuildFromAsset(UGPUContextObject* contextObject,
                                       UGPUProgramAsset* asset)
{
    if (!contextObject || !contextObject->GetContext())
    {
        mLastBuildLog = TEXT("Invalid GPU context.");
        return false;
    }

	FString programSource = asset->GetSourceCodeForBackend(contextObject->GetGPUBackend());

    std::string buildLog;
    mpProgram = contextObject->GetContext()->CreateProgramFromSource(TCHAR_TO_UTF8(*programSource),
                                                                     ConvertToGpuProgramLanguage(asset->Language),
                                                                     &buildLog);

    mLastBuildLog = UTF8_TO_TCHAR(buildLog.c_str());
    return mpProgram != nullptr;
}

void UGPUProgramObject::SetKernel(const FString& kernelName)
{
    if (!mpProgram)
    {
        return;
    }

    if (HasKernel(kernelName))
    {
        mpKernel = mpProgram->CreateKernel(TCHAR_TO_UTF8(*kernelName));
    }
}

bool UGPUProgramObject::IsValidProgram() const
{
    return mpProgram != nullptr;
}

FString UGPUProgramObject::GetLastBuildLog() const
{
    return mLastBuildLog;
}

bool UGPUProgramObject::HasKernel(const FString& kernelName) const
{
    if (!mpProgram)
    {
        return false;
    }

    std::shared_ptr<Gpu::IKernel> kernel = mpProgram->CreateKernel(TCHAR_TO_UTF8(*kernelName));
    return kernel != nullptr;
}

bool UGPUProgramObject::SetIntArg(int32 index, int32 integer)
{
    if (mpKernel)
    {
		return mpKernel->SetValueArg(index, integer);
    }
    return false;
}

bool UGPUProgramObject::SetFloatArg(int32 index, float scalar)
{
    if (mpKernel)
    {
		return mpKernel->SetValueArg(index, scalar);
    }
    return false;
}

bool UGPUProgramObject::SetIntVector2Arg(int32 index, const FIntPoint& vec)
{
    if (mpKernel)
    {
        return mpKernel->SetValueArg(index, vec);
    }
    return false;
}

bool UGPUProgramObject::SetIntVector4Arg(int32 index, const FIntVector4& vec)
{
    if (mpKernel)
    {
        return mpKernel->SetValueArg(index, vec);
    }
    return false;
}

bool UGPUProgramObject::SetVector2fArg(int32 index, const FVector2f& vec)
{
    if (mpKernel)
    {
        return mpKernel->SetValueArg(index, vec);
    }
    return false;
}

bool UGPUProgramObject::SetVector4fArg(int32 index, const FVector4f& vec)
{
    if (mpKernel)
    {
        return mpKernel->SetValueArg(index, vec);
    }
    return false;
}

bool UGPUProgramObject::SetBufferArg(int32 index, UGPUBufferObject* buffer)
{
	const std::shared_ptr<Gpu::IBuffer> gpuBuffer = buffer ? buffer->GetBuffer() : nullptr;
    if (mpKernel && gpuBuffer)
    {
        
        return mpKernel->SetBufferArg(index, *gpuBuffer);
    }
    return false;
}

bool UGPUProgramObject::SetImageArg(int32 index, UGPUImageObject* image)
{
    const std::shared_ptr<Gpu::IImage> gpuImage = image ? image->GetImage() : nullptr;
    if (mpKernel && gpuImage)
    {

        return mpKernel->SetImageArg(index, *gpuImage);
    }
    return false;
}