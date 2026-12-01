#pragma once

#include "GPU/GPUCore.h"

#if GPUWORKS_WITH_CUDA

namespace Gpu::CUDA
{
	class Core final : public ICore
	{
	public:
		static std::shared_ptr<Core> TryCreate();

		virtual Backend GetBackend() const override
		{
			return Backend::CUDA;
		}

		virtual uint32_t GetDeviceCount() const override;
		virtual std::shared_ptr<IDevice> GetDevice(uint32_t Index) override;

		virtual std::shared_ptr<IContext> CreateContext(std::shared_ptr<IDevice> device) override;
	private:
		std::vector<std::shared_ptr<IDevice>> mDevices;
	};
}

#endif