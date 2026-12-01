#include "Backends/CUDA/CUDAEvent.h"
#include "Backends/CUDA/CUDACommon.h"

#include <thread>

#if GPUWORKS_WITH_CUDA

namespace Gpu::CUDA
{
	Event::State::~State()
	{
		if (mpEvent)
		{
			ContextGuard Guard(mpContext);

			cuEventDestroy(mpEvent);
			mpEvent = nullptr;
		}
	}

	Event::Event(CUevent Event,
				 CUcontext Context)
		: mState(std::make_shared<State>())
	{
		mState->mpEvent = Event;
		mState->mpContext = Context;
	}

	Event::~Event() = default;

	bool Event::IsComplete() const
	{
		if (!mState || !mState->mpEvent)
		{
			return true;
		}

		ContextGuard Guard(mState->mpContext);

		const CUresult result = cuEventQuery(mState->mpEvent);

		if (result == CUDA_SUCCESS)
		{
			return true;
		}

		if (result == CUDA_ERROR_NOT_READY)
		{
			return false;
		}

		return false;
	}

	bool Event::Wait()
	{
		if (!mState || !mState->mpEvent)
		{
			return false;
		}

		ContextGuard Guard(mState->mpContext);

		const CUresult Result = cuEventSynchronize(mState->mpEvent);

		return Result == CUDA_SUCCESS;
	}

	void Event::SetCompletionCallback(Callback&& InCallback)
	{
		if (!mState || !InCallback)
		{
			return;
		}

		if (IsComplete())
		{
			InCallback();
			return;
		}

		bool Expected = false;

		if (!mState->CallbackRegistered.compare_exchange_strong(Expected,
																true))
		{
			// Current interface allows one callback.
			return;
		}

		{
			std::scoped_lock Lock(mState->Mutex);
			mState->CompletionCallback = std::move(InCallback);
		}

		std::shared_ptr<State> statePtr = mState;
		std::thread([statePtr]()
		{
			std::shared_ptr<State> stateCopy = statePtr;
			if (!stateCopy)
				return;

			CUresult result = CUDA_SUCCESS;

			{
				ContextGuard Guard(stateCopy->mpContext);

				result = cuEventSynchronize(stateCopy->mpEvent);
			}

			if (result != CUDA_SUCCESS)
			{
				// Log the error.
				return;
			}

			Callback CallbackToRun;

			{
				const std::scoped_lock Lock(stateCopy->Mutex);
				CallbackToRun = std::move(stateCopy->CompletionCallback);
			}

			if (CallbackToRun)
			{
				CallbackToRun();
			}

		}).detach();
	}
}

#endif