#pragma once

#include "GPU/GPUContext.h"

#include <memory>
#include <mutex>

#if GPUWORKS_WITH_CUDA

#include <cuda.h>

namespace Gpu
{
	class IDevice;
	class IQueue;
	class IBuffer;
	class IImage;
	class IProgram;

	namespace CUDA
	{
		class CUDAImageFillModule;

		class GPUWORKS_API Context final : public IContext,
										   public std::enable_shared_from_this<Context>
		{
		public:
			Context(CUcontext context,
					const std::shared_ptr<Gpu::IDevice>& device);

			virtual ~Context() override;

			virtual Backend GetBackend() const override
			{
				return Backend::CUDA;
			}

			virtual std::shared_ptr<IDevice> GetDevice() const override;

			virtual std::shared_ptr<IQueue> CreateQueue() override;

			virtual std::shared_ptr<IBuffer> CreateBuffer(const BufferDescription& Desc) override;

			virtual std::shared_ptr<IImage> CreateImage(const ImageDescription& Desc) override;

			virtual std::shared_ptr<IProgram> CreateProgramFromSource(const std::string& Source,
																	  ProgramLanguage language,
																	  std::string* OutBuildLog) override;

			virtual std::shared_ptr<IProgram> CreateProgramFromFile(const std::filesystem::path& Filepath,
																	ProgramLanguage language,
																	std::string* OutBuildLog) override;

			std::shared_ptr<CUDAImageFillModule> GetImageFillModule();

			CUcontext GetCUDAContext() const
			{
				return mpContext;
			}
		private:
			CUcontext mpContext = nullptr;
			std::shared_ptr<IDevice> mpDevice;

			std::mutex mImageFillMutex;
			std::shared_ptr<CUDAImageFillModule> mpImageFillModule;
		};
	}
}

#endif