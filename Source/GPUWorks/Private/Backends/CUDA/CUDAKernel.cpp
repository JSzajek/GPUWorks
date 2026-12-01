#include "Backends/CUDA/CUDAKernel.h"

#if GPUWORKS_WITH_CUDA

#include "Backends/CUDA/CUDABuffer.h"
#include "Backends/CUDA/CUDAImage.h"

namespace Gpu::CUDA
{
	Kernel::Kernel(std::shared_ptr<ModuleState> Module,
				   CUfunction Function,
				   const std::string& Name,
				   CUDAKernelInfo Info)
	: mModule(std::move(Module)), 
	mFunction(Function),
	mName(Name),
	mKernelInfo(Info)
	{
		mArguments.resize(mKernelInfo.Parameters.size());
	}

	void Kernel::EnsureArgument(uint32_t Index)
	{
		if (mArguments.size() <= Index)
		{
			mArguments.resize(Index + 1);
		}
	}

	bool Kernel::SetValueArg(uint32_t index,
							 const void* data,
							 size_t size)
	{
		if (!data || size == 0)
		{
			mIsValid = false;
			return false;
		}

		if (index >= mKernelInfo.Parameters.size())
		{
			mIsValid = false;
			return false;
		}

		const auto& Parameter = mKernelInfo.Parameters[index];
		if (size != Parameter.SizeBytes)
		{
			
			mIsValid = false;
			return false;
		}

		check(index < mArguments.size());

		Argument& Arg = mArguments[index];

		Arg.Data.resize(size);

		std::memcpy(Arg.Data.data(),
					data,
					size);

		Arg.bSet = true;

		return true;
	}

	bool Kernel::SetBufferArg(uint32_t Index,
							  IBuffer& BufferBase)
	{
		CUDA::Buffer* Buffer = reinterpret_cast<CUDA::Buffer*>(&BufferBase);

		if (!Buffer)
		{
			return false;
		}

		const CUdeviceptr Pointer = Buffer->GetDevicePointer();

		return SetValueArg(Index,
						   &Pointer,
						   sizeof(Pointer));
	}

	bool Kernel::SetImageArg(uint32_t Index,
							 IImage& ImageBase)
	{
		auto* Image = reinterpret_cast<CUDA::Image*>(&ImageBase);

		if (!Image)
		{
			return false;
		}

		if (Image->GetDesc().AccessMode == Access::ReadOnly)
		{
			const CUtexObject Texture = Image->GetTextureObject();

			return SetValueArg(Index,
							   &Texture,
							   sizeof(Texture));
		}

		const CUsurfObject Surface = Image->GetSurfaceObject();

		return SetValueArg(Index,
						   &Surface,
						   sizeof(Surface));
	}

	std::vector<void*> Kernel::BuildArgumentPointers()
	{
		if (!AreArgumentsComplete())
		{
			return {};
		}

		std::vector<void*> Result;
		Result.reserve(mArguments.size());

		for (auto& Argument : mArguments)
		{
			Result.push_back(Argument.Data.empty() ? nullptr : Argument.Data.data());
		}

		return Result;
	}

	bool Kernel::AreArgumentsComplete() const
	{
		if (mArguments.size() != mKernelInfo.Parameters.size())
		{
			return false;
		}

		for (const Argument& Arg : mArguments)
		{
			if (!Arg.bSet)
			{
				return false;
			}
		}

		return true;
	}
}

#endif