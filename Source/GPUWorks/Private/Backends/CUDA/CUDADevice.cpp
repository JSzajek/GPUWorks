#include "Backends/CUDA/CUDADevice.h"

#if GPUWORKS_WITH_CUDA

namespace Gpu::CUDA
{
	Device::Device(CUdevice Device)
		: mDevice(Device)
	{
		char Name[256] = {};
		cuDeviceGetName(Name, sizeof(Name), mDevice);
		mName = Name;

		int Value = 0;

		cuDeviceGetAttribute(&Value,
							 CU_DEVICE_ATTRIBUTE_MULTIPROCESSOR_COUNT,
							 mDevice);

		mCapabilities.ComputeUnitCount = static_cast<uint32_t>(Value);

		cuDeviceGetAttribute(&Value,
							 CU_DEVICE_ATTRIBUTE_MAX_THREADS_PER_BLOCK,
							 mDevice);

		mCapabilities.MaxWorkGroupSize = static_cast<uint32_t>(Value);

		size_t Memory = 0;
		cuDeviceTotalMem(&Memory, mDevice);
		mCapabilities.GlobalMemoryBytes = Memory;

		cuDeviceGetAttribute(&mComputeMajor,
							 CU_DEVICE_ATTRIBUTE_COMPUTE_CAPABILITY_MAJOR,
							 mDevice);

		cuDeviceGetAttribute(&mComputeMinor,
							 CU_DEVICE_ATTRIBUTE_COMPUTE_CAPABILITY_MINOR,
							 mDevice);

		cuDeviceGetAttribute(&Value,
							 CU_DEVICE_ATTRIBUTE_MANAGED_MEMORY,
							 mDevice);

		mCapabilities.bSupportsUnifiedMemory = Value != 0;
		mCapabilities.mSVMSupport = mCapabilities.bSupportsUnifiedMemory ? SVMSupport::Fine : SVMSupport::None;
		mCapabilities.bSupportsImages = true;
		mCapabilities.bSupportHalfFloat = true;
		mCapabilities.bSupportsRuntimeCompilation = true;
		mCapabilities.bSupportsEvents = true;

#ifdef _WIN32
		mCapabilities.bSupportsInteropWithD3D = true;
#endif
	}
}

#endif