#pragma once

#if GPUWORKS_WITH_CUDA

#include <cstdint>
#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

namespace Gpu::CUDA
{
	struct CUDAKernelParameterInfo
	{ 
		uint32_t Index = 0;
		size_t SizeBytes = 0;
		size_t AlignmentBytes = 1;
	};

	struct CUDAKernelInfo
	{
		std::string Name;
		std::vector<CUDAKernelParameterInfo> Parameters;
	};

	using KernelMetadataMap = std::unordered_map<std::string, CUDAKernelInfo>;

	// Returns false on malformed or unsupported kernel parameter declarations.
	bool ParsePTXKernelMetadata(const std::string& PTX,
								KernelMetadataMap& Out,
								std::string* Error = nullptr);
}

#endif // GPUWORKS_WITH_CUDA