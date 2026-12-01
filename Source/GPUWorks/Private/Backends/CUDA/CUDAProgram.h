#pragma once

#include "GPU/GPUProgram.h"

#if GPUWORKS_WITH_CUDA

#include "Backends/CUDA/CUDAPTXMetadata.h"

#include <cuda.h>

namespace Gpu::CUDA
{
	class Context;

	struct ModuleState
	{
		CUmodule Module = nullptr;
		CUcontext Context = nullptr;
		KernelMetadataMap KernelMetadata;

		~ModuleState();
	};

	class Program final : public IProgram
	{
	public:
		Program(std::shared_ptr<ModuleState> Module);

		virtual Backend GetBackend() const override
		{
			return Backend::CUDA;
		}

		virtual std::shared_ptr<IKernel> CreateKernel(const std::string& Name) override;
		static std::shared_ptr<Program> CompileCUDAProgram(std::shared_ptr<Context> Context,
														   const std::string& Source,
														   std::string* OutBuildLog);
	private:
		std::shared_ptr<ModuleState> mpModule;
	};
}

#endif