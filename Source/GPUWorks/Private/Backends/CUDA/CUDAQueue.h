#pragma once

#include "GPU/GPUQueue.h"

#if GPUWORKS_WITH_CUDA
#include <cuda.h>

namespace Gpu::CUDA
{
	class Context;

	class Queue final : public IQueue
	{
	public:
		Queue(const std::shared_ptr<Context>& Context,
			  CUstream Stream);

		virtual ~Queue() override;

		virtual void Flush() override;

		virtual void Finish() override;

		virtual std::shared_ptr<IEvent> Dispatch(IKernel& Kernel,
												 const DispatchDescription& Desc) override;

		CUstream GetCUDAStream() const
		{
			return mpStream;
		}

		std::shared_ptr<IEvent> RecordEvent(bool EnableTiming = false);
	private:
		std::weak_ptr<Context> mpContext;
		CUstream mpStream = nullptr;
	};
}

#endif