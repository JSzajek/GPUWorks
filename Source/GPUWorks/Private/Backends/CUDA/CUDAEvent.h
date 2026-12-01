#pragma once

#include "GPU/GPUEvent.h"

#if GPUWORKS_WITH_CUDA

#include <cuda.h>

#include <atomic>
#include <mutex>
#include <memory>

namespace Gpu::CUDA
{
	class Event final : public IEvent
	{
	public:
		explicit Event(CUevent Event,
					   CUcontext Context);

		virtual ~Event() override;

		virtual bool IsComplete() const override;
		virtual bool Wait() override;
		virtual void SetCompletionCallback(Callback&& Callback) override;

		CUevent GetCUDAEvent() const
		{
			return mState ? mState->mpEvent : nullptr;
		}
	private:
		struct State
		{
			CUevent mpEvent = nullptr;
			CUcontext mpContext = nullptr;

			std::mutex Mutex;
			Callback CompletionCallback;

			std::atomic<bool> CallbackRegistered = false;

			~State();
		};

		std::shared_ptr<State> mState;
	};
}

#endif