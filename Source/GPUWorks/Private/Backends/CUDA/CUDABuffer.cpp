#include "Backends/CUDA/CUDABuffer.h"

#if GPUWORKS_WITH_CUDA

#include "Backends/CUDA/CUDACommon.h"
#include "Backends/CUDA/CUDADevice.h"
#include "Backends/CUDA/CUDAContext.h"
#include "Backends/CUDA/CUDAQueue.h"
#include "Backends/CUDA/CUDAEvent.h"

namespace Gpu::CUDA
{
    Buffer::Buffer(const std::shared_ptr<Context>& Context,
                   const BufferDescription& Description)
        : mpContext(Context),
		mDescription(Description)
    {

    }

    Buffer::~Buffer()
    {
        if (mDevicePointer)
        {
            auto Context = mpContext.lock();
            if (Context)
            {
                ContextGuard Guard(Context->GetCUDAContext());
                if (mMemoryModel == BufferMemoryModel::Managed)
                {
                    cuMemFree(mDevicePointer);
                }
                else
                {
                    cuMemFree(mDevicePointer);
                }
            }
			mDevicePointer = 0;
        }
    }

    bool Buffer::Initialize()
    {
        auto Context = mpContext.lock();

        if (!Context ||
            mDescription.mSizeBytes == 0)
        {
            return false;
        }

        ContextGuard Guard(Context->GetCUDAContext());

        mResolvedSyncMode = ResolveSyncMode();

        CUresult Result;
        if (mResolvedSyncMode == BufferSyncMode::ZeroCopy)
        {
            Result = cuMemAllocManaged(&mDevicePointer,
                                       mDescription.mSizeBytes,
                                       CU_MEM_ATTACH_GLOBAL);

            mMemoryModel = BufferMemoryModel::Managed;
        }
        else
        {
            Result = cuMemAlloc(&mDevicePointer,
                                mDescription.mSizeBytes);

            mMemoryModel = BufferMemoryModel::Device;
        }

        if (Result != CUDA_SUCCESS)
        {
            return false;
        }

        if (mDescription.mpInitialData)
        {
            if (mMemoryModel ==
                BufferMemoryModel::Managed)
            {
                std::memcpy(reinterpret_cast<void*>(mDevicePointer),
                            mDescription.mpInitialData,
                            mDescription.mSizeBytes);
            }
            else
            {
                if (cuMemcpyHtoD(mDevicePointer,
                                 mDescription.mpInitialData,
                                 mDescription.mSizeBytes) != CUDA_SUCCESS)
                {
                    return false;
                }
            }
        }

        return true;
    }

    bool Buffer::AttachToKernel(IKernel& Kernel, uint32_t ArgIndex)
    {
        return Kernel.SetBufferArg(ArgIndex,
                                   *this);
    }

    bool Buffer::Upload(IQueue& Queue, const void* Src, size_t Bytes, size_t Offset)
    {
        auto Event = UploadAsync(Queue, Src, Bytes, Offset);

        if (!Event)
            return false;

        Event->Wait();
        return true;
    }

    bool Buffer::Download(IQueue& Queue, void* Dst, size_t Bytes, size_t Offset)
    {
		auto Event = DownloadAsync(Queue, Dst, Bytes, Offset);

        if (!Event)
            return false;

        Event->Wait();
        return true;
    }

    std::shared_ptr<IEvent> Buffer::UploadAsync(IQueue& queue,
                                                const void* Src,
                                                size_t Bytes,
                                                size_t Offset)
    {
        CUDA::Queue* _queue = reinterpret_cast<CUDA::Queue*>(&queue);
        auto Context = mpContext.lock();

        if (!_queue ||
            !Context ||
            !Src ||
            Offset + Bytes >
            mDescription.mSizeBytes ||
            !CanUploadAfterCreate())
        {
            return nullptr;
        }

        ContextGuard Guard(
            Context->GetCUDAContext());

        if (cuMemcpyHtoDAsync(
            mDevicePointer + Offset,
            Src,
            Bytes,
            _queue->GetCUDAStream())
            != CUDA_SUCCESS)
        {
            return nullptr;
        }

        CUevent NativeEvent = nullptr;

        if (cuEventCreate(
            &NativeEvent,
            CU_EVENT_DISABLE_TIMING)
            != CUDA_SUCCESS)
        {
            return nullptr;
        }

        cuEventRecord(
            NativeEvent,
            _queue->GetCUDAStream());

        return std::make_shared<Event>(
            NativeEvent,
            Context->GetCUDAContext());
    }

    std::shared_ptr<IEvent>
        Buffer::DownloadAsync(
            IQueue& queue,
            void* Dst,
            size_t Bytes,
            size_t Offset)
    {
        CUDA::Queue* _queue = reinterpret_cast<CUDA::Queue*>(&queue);

        auto Context = mpContext.lock();

        if (!_queue ||
            !Context ||
            !Dst ||
            Offset + Bytes >
            mDescription.mSizeBytes)
        {
            return nullptr;
        }

        ContextGuard Guard(
            Context->GetCUDAContext());

        if (cuMemcpyDtoHAsync(
            Dst,
            mDevicePointer + Offset,
            Bytes,
            _queue->GetCUDAStream())
            != CUDA_SUCCESS)
        {
            return nullptr;
        }

        CUevent NativeEvent = nullptr;

        cuEventCreate(
            &NativeEvent,
            CU_EVENT_DISABLE_TIMING);

        cuEventRecord(
            NativeEvent,
            _queue->GetCUDAStream());

        return std::make_shared<Event>(
            NativeEvent,
            Context->GetCUDAContext());
    }

    bool Buffer::Copy(
        IQueue& queue,
        IBuffer& src)
    {
        CUDA::Queue* _queue = reinterpret_cast<CUDA::Queue*>(&queue);
        CUDA::Buffer* _source = reinterpret_cast<CUDA::Buffer*>(&src);

        auto Context = mpContext.lock();
        if (!_queue || !_source || !Context)
        {
            return false;
        }

        const size_t Bytes = std::min(GetSize(),
                                      _source->GetSize());

        ContextGuard Guard(Context->GetCUDAContext());

        return cuMemcpyDtoDAsync(mDevicePointer,
                                 _source->mDevicePointer,
                                 Bytes,
                                 _queue->GetCUDAStream()) == CUDA_SUCCESS;
    }

    BufferSyncMode Buffer::ResolveSyncMode() const
    {
        BufferSyncMode Requested = mDescription.mSyncMode;

        if (Requested == BufferSyncMode::Auto)
        {
            switch (mDescription.mUsage)
            {
            case MemoryUsage::Shared:
                Requested = BufferSyncMode::ZeroCopy;
                break;

            case MemoryUsage::Upload:
            case MemoryUsage::Readback:
                Requested = BufferSyncMode::Stream;
                break;

            case MemoryUsage::Default:
            default:
                Requested = mDescription.mpInitialData ? BufferSyncMode::CopyOnce : 
                                                         BufferSyncMode::Stream;
                break;
            }
        }

        auto Context = mpContext.lock();
        if (Requested == BufferSyncMode::ZeroCopy &&
            Context &&
            !Context->GetDevice()->GetCapabilities().bSupportsUnifiedMemory)
        {
            if (mDescription.mAllowBackendFallback)
            {
                Requested = BufferSyncMode::Stream;
            }
        }

        return Requested;
    }
}

#endif