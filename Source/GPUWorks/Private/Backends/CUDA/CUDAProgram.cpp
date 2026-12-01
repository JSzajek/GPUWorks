#include "Backends/CUDA/CUDAProgram.h"

#if GPUWORKS_WITH_CUDA

#include "Backends/CUDA/CUDACommon.h"
#include "Backends/CUDA/CUDAContext.h"
#include "Backends/CUDA/CUDADevice.h"
#include "Backends/CUDA/CUDAKernel.h"

namespace Gpu::CUDA
{
	ModuleState::~ModuleState()
	{
		if (Module)
		{
			ContextGuard Guard(Context);

			cuModuleUnload(Module);
			Module = nullptr;
		}
	}

	Program::Program(std::shared_ptr<ModuleState> Module)
		: mpModule(std::move(Module))
	{
	}

	std::shared_ptr<IKernel> Program::CreateKernel(const std::string& Name)
	{
		if (!mpModule)
		{
			return nullptr;
		}

		ContextGuard Guard(mpModule->Context);

		CUfunction Function = nullptr;

		if (cuModuleGetFunction(&Function,
								mpModule->Module,
								Name.c_str()) != CUDA_SUCCESS)
		{
			return nullptr;
		}

		const CUDAKernelInfo* Info = nullptr;

		auto iter = mpModule->KernelMetadata.find(Name);
		if (iter == mpModule->KernelMetadata.end())
		{
			return nullptr;
		}

		return std::make_shared<Kernel>(mpModule,
										Function,
										Name,
										iter->second);
	}

	std::shared_ptr<Program> Program::CompileCUDAProgram(std::shared_ptr<Context> Context,
														 const std::string& Source,
														 std::string* OutBuildLog)
	{
	#if GPUWORKS_WITH_NVRTC
		nvrtcProgram RTCProgram = nullptr;

		nvrtcResult Result = nvrtcCreateProgram(&RTCProgram,
												Source.c_str(),
												"GPUWorksProgram.cu",
												0,
												nullptr,
												nullptr);

		if (Result != NVRTC_SUCCESS)
		{
			return nullptr;
		}

		auto* device = reinterpret_cast<CUDA::Device*>(Context->GetDevice().get());
		if (!device)
		{
			return nullptr;
		}

		const std::string Architecture = "--gpu-architecture=compute_" +
										 std::to_string(device->GetComputeMajor()) +
										 std::to_string(device->GetComputeMinor());

		std::vector<std::string> Options =
		{
			Architecture,
			"--std=c++17",
			"--use_fast_math"
		};

#ifdef _WIN32
		char* cudaPath = nullptr;
		size_t len = 0;
		if (_dupenv_s(&cudaPath, &len, "CUDA_PATH") == 0 && cudaPath != nullptr)
		{
			const auto includePath = std::filesystem::path(cudaPath) / "include";
			if (std::filesystem::exists(includePath / "cuda_runtime.h"))
			{
				Options.emplace_back("--include-path=" + includePath.string());
			}
		}
#endif

		std::vector<const char*> OptionPointers;
		OptionPointers.reserve(Options.size());

		for (const auto& Option : Options)
		{
			OptionPointers.push_back(Option.c_str());
		}

		Result = nvrtcCompileProgram(RTCProgram,
									 static_cast<int>(OptionPointers.size()),
									 OptionPointers.data());

		size_t LogSize = 0;
		nvrtcGetProgramLogSize(RTCProgram,
							   &LogSize);

		if (OutBuildLog)
		{
			OutBuildLog->resize(LogSize);

			if (LogSize > 0)
			{
				nvrtcGetProgramLog(RTCProgram,
								   OutBuildLog->data());
			}
		}

		if (Result != NVRTC_SUCCESS)
		{
			nvrtcDestroyProgram(&RTCProgram);
			return nullptr;
		}

		size_t PTXSize = 0;

		nvrtcGetPTXSize(RTCProgram,
						&PTXSize);

		std::vector<char> PTX(PTXSize);

		if (nvrtcGetPTX(RTCProgram, PTX.data()) != NVRTC_SUCCESS)
		{
			nvrtcDestroyProgram(&RTCProgram);
			return nullptr;
		}

		KernelMetadataMap Metadata;
		std::string ParseError;
		if (!ParsePTXKernelMetadata(std::string(PTX.data()), Metadata, &ParseError))
		{
			if (OutBuildLog)
			{
				*OutBuildLog += "\nPTX reflection: " + ParseError;
			}

			nvrtcDestroyProgram(&RTCProgram);
			return nullptr;
		}

		nvrtcDestroyProgram(&RTCProgram);

		ContextGuard Guard(Context->GetCUDAContext());

		CUmodule Module = nullptr;

		if (cuModuleLoadDataEx(&Module,
							   PTX.data(),
							   0,
							   nullptr,
							   nullptr) != CUDA_SUCCESS)
		{
			return nullptr;
		}

		auto State = std::make_shared<ModuleState>();

		State->Module = Module;
		State->Context = Context->GetCUDAContext();
		State->KernelMetadata = std::move(Metadata);

		return std::make_shared<Program>(State);
	#else
		return nullptr;
	#endif
	}
}

#endif