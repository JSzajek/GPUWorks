#include "Backends/CUDA/CUDACore.h"

#if GPUWORKS_WITH_CUDA

#include "Backends/CUDA/CUDAContext.h"
#include "Backends/CUDA/CUDADevice.h"

namespace Gpu::CUDA
{
	std::shared_ptr<Core> Core::TryCreate()
	{
		if (cuInit(0) != CUDA_SUCCESS)
		{
			return nullptr;
		}

		int DeviceCount = 0;

		if (cuDeviceGetCount(&DeviceCount) != CUDA_SUCCESS ||
			DeviceCount <= 0)
		{
			return nullptr;
		}

		auto Result = std::make_shared<Core>();

		for (int i = 0; i < DeviceCount; ++i)
		{
			CUdevice NativeDevice = 0;

			if (cuDeviceGet(&NativeDevice, i) == CUDA_SUCCESS)
			{
				Result->mDevices.emplace_back(std::make_shared<Device>(NativeDevice));
			}
		}

		return Result->mDevices.empty() ? nullptr : Result;
	}

	uint32_t Core::GetDeviceCount() const
	{
		return static_cast<uint32_t>(mDevices.size());
	}

	std::shared_ptr<IDevice> Core::GetDevice(uint32_t Index)
	{
		if (Index >= mDevices.size())
		{
			return nullptr;
		}

		return mDevices[Index];
	}

	std::shared_ptr<IContext> Core::CreateContext(std::shared_ptr<IDevice> device)
	{
		CUDA::Device* CUDADevice = reinterpret_cast<CUDA::Device*>(device.get());
		if (!CUDADevice)
		{
			return nullptr;
		}

		CUcontext nativeContext = nullptr;
		const CUresult Result = cuDevicePrimaryCtxRetain(&nativeContext,
														 CUDADevice->GetCUDADevice());

		if (Result != CUDA_SUCCESS)
		{
			return nullptr;
		}

		return std::make_shared<CUDA::Context>(nativeContext,
											   device);
	}
}

#endif