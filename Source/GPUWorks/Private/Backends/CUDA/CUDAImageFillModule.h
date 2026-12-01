#pragma once

#if GPUWORKS_WITH_CUDA

#include "GPU/GPUProgram.h"
#include "GPU/GPUKernel.h"
#include "GPU/GPUImage.h"

#include <memory>
#include <mutex>
#include <string>

namespace Gpu::CUDA
{
	class Context;

	class CUDAImageFillModule final
	{
	public:
		CUDAImageFillModule(const std::shared_ptr<Context>& Context);

		bool Initialize(std::string* OutError = nullptr);

		std::shared_ptr<IKernel> CreateFillKernel(PixelFormat Format);
	private:
		std::weak_ptr<Context> mContext;

		std::shared_ptr<IProgram> mProgram;

		// Protects lazy initialization, not individual dispatches.
		std::mutex mInitializeMutex;
	};
}

#endif // GPUWORKS_WITH_CUDA