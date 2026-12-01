#pragma once

#include "GPU/GPUDevice.h"

#include <string>

#if GPUWORKS_WITH_CUDA

#include <cuda.h>

namespace Gpu::CUDA
{
	class Device final : public IDevice
	{
	public:
		explicit Device(CUdevice Device);

		virtual Backend GetBackend() const override
		{
			return Backend::CUDA;
		}

		virtual std::string GetName() const override
		{
			return mName;
		}

		virtual Capabilities GetCapabilities() const override
		{
			return mCapabilities;
		}

		CUdevice GetCUDADevice() const
		{
			return mDevice;
		}

		int GetComputeMajor() const { return mComputeMajor; }
		int GetComputeMinor() const { return mComputeMinor; }

	private:
		CUdevice mDevice = 0;

		std::string mName;
		Capabilities mCapabilities;

		int mComputeMajor = 0;
		int mComputeMinor = 0;
	};
}

#endif