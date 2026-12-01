#pragma once

#include "GPU/GPUKernel.h"

#if GPUWORKS_WITH_CUDA

#include "Backends/CUDA/CUDAPTXMetadata.h"

#include <cuda.h>

#include <unordered_map>

namespace Gpu::CUDA
{
	struct ModuleState;

	class Kernel final : public IKernel
	{
	public:
		Kernel(std::shared_ptr<ModuleState> Module,
			   CUfunction Function,
			   const std::string& Name,
			   CUDAKernelInfo Info);

		inline virtual Backend GetBackend() const override
		{
			return Backend::CUDA;
		}

		inline virtual const std::string& GetName() const override
		{
			return mName;
		}

		inline virtual bool IsValid() const override
		{
			return mFunction != nullptr && mIsValid;
		}

		virtual bool SetValueArg(uint32_t Index,
								 const void* Data,
								 size_t Size) override;

		virtual bool SetBufferArg(uint32_t Index,
								  IBuffer& Buffer) override;

		virtual bool SetImageArg(uint32_t Index,
								 IImage& Image) override;

		inline CUfunction GetCUDAFunction() const
		{
			return mFunction;
		}

		std::vector<void*> BuildArgumentPointers();
	private:
		void EnsureArgument(uint32_t Index);
		bool AreArgumentsComplete() const;
	private:
		std::shared_ptr<ModuleState> mModule;
		CUfunction mFunction = nullptr;
		std::string mName;
		CUDAKernelInfo mKernelInfo;
		bool mIsValid = true;

		struct Argument
		{
			std::vector<uint8_t> Data;
			bool bSet = false;
		};

		std::vector<Argument> mArguments;
	};
}

#endif