#include "Backends/CUDA/CUDAQueue.h"

#if GPUWORKS_WITH_CUDA

#include "Backends/CUDA/CUDACommon.h"
#include "Backends/CUDA/CUDAKernel.h"
#include "Backends/CUDA/CUDAContext.h"
#include "Backends/CUDA/CUDAEvent.h"

namespace Gpu::CUDA
{
	Queue::Queue(const std::shared_ptr<Context>& Context,
				 CUstream Stream)
		: mpContext(Context),
		mpStream(Stream)
	{
	}

	Queue::~Queue()
	{
		auto context = mpContext.lock();
		if (!context)
		{
			return; // Context must outlive its resources.
		}

		ContextGuard guard(context->GetCUDAContext());

		if (mpStream)
		{
			const CUresult result = cuStreamDestroy(mpStream);
			mpStream = nullptr;

			if (result != CUDA_SUCCESS)
			{
				// Log error
			}
		}
	}

	void Queue::Flush()
	{
		// No CUDA equivalent. Launches are already submitted asynchronously to the stream, so flushing is not necessary.
	}

	void Queue::Finish()
	{
		if (auto Context = mpContext.lock())
		{
			ContextGuard Guard(Context->GetCUDAContext());
			cuStreamSynchronize(mpStream);
		}
	}

	std::shared_ptr<IEvent> Queue::Dispatch(IKernel& KernelBase,
											const DispatchDescription& Desc)
	{
		auto* kernel = reinterpret_cast<CUDA::Kernel*>(&KernelBase);
		auto context = mpContext.lock();
		if (!kernel || !context)
		{
			return nullptr;
		}

		ContextGuard Guard(context->GetCUDAContext());

		size_t Local[3] =
		{
			Desc.mLocal[0],
			Desc.mLocal[1],
			Desc.mLocal[2]
		};

		if (Local[0] == 0)
		{
			if (Desc.mDim == 1)
			{
				Local[0] = 256;
				Local[1] = 1;
				Local[2] = 1;
			}
			else if (Desc.mDim == 2)
			{
				Local[0] = 16;
				Local[1] = 16;
				Local[2] = 1;
			}
			else
			{
				Local[0] = 8;
				Local[1] = 8;
				Local[2] = 4;
			}
		}

		const unsigned GridX = static_cast<unsigned>((Desc.mGlobal[0] + Local[0] - 1) / Local[0]);
		const unsigned GridY = static_cast<unsigned>(Desc.mDim >= 2 ? (Desc.mGlobal[1] + Local[1] - 1) / Local[1] : 1);
		const unsigned GridZ = static_cast<unsigned>(Desc.mDim >= 3 ? (Desc.mGlobal[2] + Local[2] - 1) / Local[2] : 1);

		auto Arguments = kernel->BuildArgumentPointers();

		const CUresult Result = cuLaunchKernel(kernel->GetCUDAFunction(),
											   GridX,
											   GridY,
											   GridZ,
											   static_cast<unsigned>(Local[0]),
											   static_cast<unsigned>(Local[1]),
											   static_cast<unsigned>(Local[2]),
											   0,
											   mpStream,
											   Arguments.data(),
											   nullptr);

		if (Result != CUDA_SUCCESS)
		{
			return nullptr;
		}

		return RecordEvent(true);
	}

	std::shared_ptr<IEvent> Queue::RecordEvent(bool EnableTiming)
	{
		std::shared_ptr<CUDA::Context> context = mpContext.lock();
		if (!context || !mpStream)
		{
			return nullptr;
		}

		ContextGuard guard(context->GetCUDAContext());

		CUevent eventHandle = nullptr;
		const unsigned flags = EnableTiming ? CU_EVENT_DEFAULT : CU_EVENT_DISABLE_TIMING;
		CUresult result = cuEventCreate(&eventHandle,
										flags);

		if (result != CUDA_SUCCESS)
			return nullptr;

		// Insert the event into this queue's stream.
		result = cuEventRecord(eventHandle,
							   mpStream);

		if (result != CUDA_SUCCESS)
		{
			cuEventDestroy(eventHandle);
			return nullptr;
		}
		
		return std::make_shared<CUDA::Event>(eventHandle,
											 context->GetCUDAContext());
	}

}
#endif