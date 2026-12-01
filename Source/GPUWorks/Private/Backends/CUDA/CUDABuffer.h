#pragma once

#include "GPU/GPUBuffer.h"
#include "GPU/GPUNativeHandles.h"

#if GPUWORKS_WITH_CUDA

#include <cuda.h>

namespace Gpu::CUDA
{
	class Context;

	enum class BufferMemoryModel : uint8_t
	{
		Device,
		Managed
	};

	class Buffer final : public IBuffer,
						 public INativeHandleProvider
	{
	public:
		Buffer(const std::shared_ptr<Context>& Context,
			   const BufferDescription& Description);

		virtual ~Buffer() override;

		bool Initialize();

		virtual Backend GetBackend() const override
		{
			return Backend::CUDA;
		}

		virtual size_t GetSize() const override
		{
			return mDescription.mSizeBytes;
		}

		virtual const BufferDescription& GetDescription() const override
		{
			return mDescription;
		}

		virtual bool CanUploadAfterCreate() const override
		{
			return mResolvedSyncMode != BufferSyncMode::CopyOnce;
		}

		virtual BufferSyncMode GetResolvedSyncMode() const override
		{
			return mResolvedSyncMode;
		}

		virtual bool AttachToKernel(IKernel& Kernel,
									uint32_t ArgIndex) override;

		virtual bool Upload(IQueue& Queue,
							const void* Src,
							size_t Bytes,
							size_t Offset) override;

		virtual bool Download(IQueue& Queue,
							  void* Dst,
							  size_t Bytes,
							  size_t Offset) override;

		virtual std::shared_ptr<IEvent> UploadAsync(IQueue& Queue,
													const void* Src,
													size_t Bytes,
													size_t Offset) override;

		virtual std::shared_ptr<IEvent> DownloadAsync(IQueue& Queue,
													  void* Dst,
													  size_t Bytes,
													  size_t Offset) override;

		virtual bool Copy(IQueue& Queue,
						  IBuffer& Buffer) override;

		virtual NativeHandle GetNativeHandle() const override
		{
			return { Backend::CUDA, reinterpret_cast<void*>(mDevicePointer) };
		}

		CUdeviceptr GetDevicePointer() const
		{
			return mDevicePointer;
		}
	private:
		BufferSyncMode ResolveSyncMode() const;
	private:
		std::weak_ptr<Context> mpContext;

		BufferDescription mDescription;

		BufferSyncMode mResolvedSyncMode = BufferSyncMode::Auto;

		BufferMemoryModel mMemoryModel = BufferMemoryModel::Device;

		CUdeviceptr mDevicePointer = 0;
	};
}

#endif