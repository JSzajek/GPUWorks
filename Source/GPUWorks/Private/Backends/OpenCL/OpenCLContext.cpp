#include "Backends/OpenCL/OpenCLContext.h"

#include "Backends/OpenCL/OpenCLImage.h"
#include "Backends/OpenCL/OpenCLDevice.h"
#include "Backends/OpenCL/OpenCLProgram.h"
#include "Backends/OpenCL/OpenCLBuffer.h"
#include "Backends/OpenCL/OpenCLQueue.h"

#include "GPU/GPUProgramSource.h"

namespace Gpu::OpenCL
{
	Context::Context(cl_context inContext,
					 const std::shared_ptr<IDevice>& inDevice)
		: mpContextHandle(inContext), 
		mpDevice(inDevice)
	{
	}

	Context::~Context()
	{
		if (mpContextHandle)
		{
			clReleaseContext(mpContextHandle);
			mpContextHandle = nullptr;
		}
	}

	std::shared_ptr<IDevice> Context::GetDevice() const
	{
		return mpDevice;
	}

	std::shared_ptr<IImage> Context::CreateImage(const ImageDescription& desc)
	{
		cl_int err = CL_SUCCESS;
		cl_image_format fmt = Image::ToCLImageFormat(desc.Format);
		cl_image_desc clDesc = Image::ToCLImageDesc(desc);

		cl_mem image = clCreateImage(mpContextHandle,
									 ToCLMemFlags(desc.AccessMode),
									 &fmt,
									 &clDesc,
									 nullptr,
									 &err);

		if (err != CL_SUCCESS || !image)
		{
			return nullptr;
		}

		return std::make_shared<Image>(shared_from_this(), desc, image);
	}

	std::shared_ptr<Gpu::IQueue> Context::CreateQueue()
	{
		OpenCL::Device* device = reinterpret_cast<OpenCL::Device*>(mpDevice.get());
		cl_device_id deviceId = device->GetCLDevice();

	#if GPUWORKS_PROFILING
		const cl_command_queue_properties props[] =
		{
			CL_QUEUE_PROPERTIES,
			CL_QUEUE_PROFILING_ENABLE,
			0
		};
	#endif

		cl_int err = CL_SUCCESS;
	#if CL_TARGET_OPENCL_VERSION >= 200
		cl_command_queue queue = clCreateCommandQueueWithProperties(mpContextHandle,
																	deviceId,
																#if GPUWORKS_PROFILING
																	props,
																#else
																	nullptr,
																#endif
																	&err);
	#else
		cl_command_queue queue = clCreateCommandQueue(mpContextHandle,
													  deviceId,
													  0,
													  &err);
	#endif
		if (err != CL_SUCCESS || !queue)
		{
			return nullptr;
		}

		return std::make_shared<Queue>(shared_from_this(), queue);
	}

	std::shared_ptr<Gpu::IBuffer> Context::CreateBuffer(const BufferDescription& desc)
	{
		cl_int err = CL_SUCCESS;
		cl_mem_flags flags = ToCLMemFlags(desc.mAccessMode);

		cl_mem mem = clCreateBuffer(mpContextHandle,
									flags,
									desc.mSizeBytes,
									nullptr,
									&err);

		if (err != CL_SUCCESS || !mem)
		{
			return nullptr;
		}
		return std::make_shared<Buffer>(shared_from_this(), desc, mem);;
	}

	std::shared_ptr<Gpu::IProgram> Context::CreateProgramFromSource(const std::string& source,
																	ProgramLanguage language,
																	std::string* outBuildLog)
	{
		std::shared_ptr<Gpu::IDevice> device = GetDevice();
		if (!device)
		{
			return nullptr;
		}

		const bool hasImageSupport = device->GetCapabilities().bSupportsImages;
		const bool hasImageSampling = hasImageSupport; // OpenCL supports image sampling if images are supported.
		const bool hasHalfFloat = device->GetCapabilities().bSupportHalfFloat;

		const std::string finalSource = ProgramSource::Build(Backend::OpenCL,
															 language,
															 source,
															 hasImageSupport,
															 hasImageSampling,
															 hasHalfFloat);

		const char* src = finalSource.c_str();
		const size_t len = finalSource.size();

		cl_int err = CL_SUCCESS;
		cl_program program = clCreateProgramWithSource(mpContextHandle, 1, &src, &len, &err);
		if (err != CL_SUCCESS || !program)
		{
			return nullptr;
		}

		OpenCL::Device* clDevice = reinterpret_cast<OpenCL::Device*>(mpDevice.get());
		cl_device_id deviceId = clDevice->GetCLDevice();
		
		err = clBuildProgram(program, 1, &deviceId, nullptr, nullptr, nullptr);
		if (outBuildLog)
		{
			size_t logSize = 0;
			clGetProgramBuildInfo(program,
								  deviceId,
								  CL_PROGRAM_BUILD_LOG,
								  0,
								  nullptr,
								  &logSize);

			outBuildLog->resize(logSize);

			clGetProgramBuildInfo(program,
								  deviceId,
								  CL_PROGRAM_BUILD_LOG,
								  logSize,
								  outBuildLog->data(),
								  nullptr);
		}

		if (err != CL_SUCCESS)
		{
			clReleaseProgram(program);
			return nullptr;
		}

		return std::make_shared<OpenCL::Program>(shared_from_this(), program);
	}

	std::shared_ptr<Gpu::IProgram> Context::CreateProgramFromFile(const std::filesystem::path& filepath,
																  ProgramLanguage language,
																  std::string* outBuildLog)
	{
		std::string programString;
		if (!ProgramSource::LoadFile(filepath, programString, outBuildLog))
		{
			return nullptr;
		}
		return CreateProgramFromSource(programString,
									   language,
									   outBuildLog);
	}
}