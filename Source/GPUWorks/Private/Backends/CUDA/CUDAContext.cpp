#include "Backends/CUDA/CUDAContext.h"

#if GPUWORKS_WITH_CUDA

#include "Backends/CUDA/CUDACommon.h"
#include "Backends/CUDA/CUDADevice.h"
#include "Backends/CUDA/CUDAQueue.h"
#include "Backends/CUDA/CUDAProgram.h"
#include "Backends/CUDA/CUDABuffer.h"
#include "Backends/CUDA/CUDAImage.h"
#include "Backends/CUDA/CUDAImageFillModule.h"

#include "GPU/GPUProgramSource.h"

#include <iostream>
#include <fstream>
#include <string>

namespace Gpu::CUDA
{
	Context::Context(CUcontext context,
					 const std::shared_ptr<IDevice>& device)
		: mpContext(context),
		mpDevice(device)		
	{
	}

	Context::~Context()
	{
		{
			const std::scoped_lock lock(mImageFillMutex);
			if (mpImageFillModule)
			{
				ContextGuard Guard(mpContext);

				// Destruction must wait for any outstanding uses
				// of the module to complete.
				cuCtxSynchronize();

				mpImageFillModule.reset();
			}
		}

		if (mpDevice)
		{
			CUDA::Device* device = reinterpret_cast<CUDA::Device*>(mpDevice.get());
			if (device)
			{
				cuDevicePrimaryCtxRelease(device->GetCUDADevice());
				mpDevice.reset();
			}
		}
	}

	std::shared_ptr<IDevice> Context::GetDevice() const
	{
		return mpDevice;
	}

	std::shared_ptr<IQueue> Context::CreateQueue()
	{
		ContextGuard Guard(mpContext);
		
		CUstream stream = nullptr;
		if (cuStreamCreate(&stream, CU_STREAM_NON_BLOCKING) != CUDA_SUCCESS)
		{
			return nullptr;
		}
		
		return std::make_shared<CUDA::Queue>(shared_from_this(),
											 stream);
	}

	std::shared_ptr<IBuffer>
	Context::CreateBuffer(const BufferDescription& Desc)
	{
		std::shared_ptr<CUDA::Buffer> Result = std::make_shared<Buffer>(shared_from_this(),
																		Desc);
		
		return Result->Initialize() ? Result : nullptr;
	}

	std::shared_ptr<IImage>
	Context::CreateImage(const ImageDescription& Desc)
	{
		std::shared_ptr<CUDA::Image> Result = std::make_shared<Image>(shared_from_this(),
																	  Desc);
		
		return Result->Initialize() ? Result : nullptr;
	}

	std::shared_ptr<IProgram> Context::CreateProgramFromSource(const std::string& source,
															   ProgramLanguage language,
															   std::string* outBuildLog)
	{
		std::shared_ptr<Gpu::IDevice> device = GetDevice();
		if (!device)
		{
			return nullptr;
		}

		const bool hasImageSupport = device->GetCapabilities().bSupportsImages;
		const bool hasImageSampling = hasImageSupport; // CUDA supports image sampling if images are supported.
		const bool hasHalfFloat = device->GetCapabilities().bSupportHalfFloat;

		const std::string finalSource = ProgramSource::Build(Backend::CUDA,
															 language,
															 source,
															 hasImageSupport,
															 hasImageSampling,
															 hasHalfFloat);

		return CUDA::Program::CompileCUDAProgram(shared_from_this(),
												 finalSource,
												 outBuildLog);
	}

	std::shared_ptr<IProgram> Context::CreateProgramFromFile(const std::filesystem::path& filepath,
															 ProgramLanguage language,
															 std::string* outBuildLog)
	{
		std::string programString;
		if (!ProgramSource::LoadFile(filepath, programString, outBuildLog))
		{
			return nullptr;
		}
		return CreateProgramFromSource(programString,
									   language,
									   outBuildLog);
	}

	std::shared_ptr<CUDAImageFillModule> Context::GetImageFillModule()
	{
		const std::scoped_lock lock(mImageFillMutex);

		if (mpImageFillModule)
		{
			return mpImageFillModule;
		}

		std::shared_ptr<CUDAImageFillModule> module = std::make_shared<CUDAImageFillModule>(shared_from_this());

		std::string error;
		if (!module->Initialize(&error))
		{
			LogCUDAError("Failed to initialize CUDAImageFillModule: " + error);
			return nullptr;
		}

		mpImageFillModule = module;
		return mpImageFillModule;
	}
}

#endif