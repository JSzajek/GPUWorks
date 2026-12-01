// CUDAImage.h

#pragma once

#include "GPU/GPUImage.h"
#include "GPU/GPUNativeHandles.h"

#if GPUWORKS_WITH_CUDA

#include <cuda.h>

namespace Gpu::CUDA
{
	class Context;

	class Image final : public IImage,
						public INativeHandleProvider
	{
	public:
		Image(std::shared_ptr<Context> Context,
			  const ImageDescription& Description);

		virtual ~Image() override;

		bool Initialize();

		virtual Backend GetBackend() const override
		{
			return Backend::CUDA;
		}

		virtual const ImageDescription& GetDesc() const override
		{
			return mDescription;
		}

		virtual uint32_t GetWidth() const override
		{
			return mDescription.Width;
		}

		virtual uint32_t GetHeight() const override
		{
			return mDescription.Height;
		}

		virtual uint32_t GetDepthOrLayers() const override
		{
			return mDescription.DepthOrLayers;
		}

		virtual uint32_t GetChannels() const override;

		virtual PixelFormat GetFormat() const override
		{
			return mDescription.Format;
		}

		virtual uint32_t GetBytesSize() const override;

		virtual ImageType GetType() const override
		{
			return mDescription.Type;
		}

		virtual bool Upload(IQueue& queue,
								const void* srcData,
								size_t srcBytes,
								const ImageRegion& region,
								const ImageLayout& layout = {}) override;

		virtual bool Download(IQueue& queue,
								void* dstData,
								size_t dstBytes,
								const ImageRegion& region,
								const ImageLayout& layout = {}) override;

		virtual bool Fill(IQueue& queue,
						  const IColor& color,
						  const ImageRegion& region) override;

		virtual std::shared_ptr<IEvent> UploadAsync(IQueue& queue,
													const void* srcData,
													size_t srcBytes,
													const ImageRegion& region,
													const ImageLayout& layout = {}) override;

		virtual std::shared_ptr<IEvent> DownloadAsync(IQueue& queue,
														void* dstData,
														size_t dstBytes,
														const ImageRegion& region,
														const ImageLayout& layout = {}) override;

		virtual std::shared_ptr<IEvent> FillAsync(IQueue& queue,
												  const IColor& color,
												  const ImageRegion& region) override;

		virtual NativeHandle GetNativeHandle() const override
		{
			return { Backend::CUDA, reinterpret_cast<void*>(mArray) };
		}

		CUarray GetCUDAArray() const
		{
			return mArray;
		}

		CUtexObject GetTextureObject() const
		{
			return mTextureObject;
		}

		CUsurfObject GetSurfaceObject() const
		{
			return mSurfaceObject;
		}
	private:
		bool SetFillColorArgument(IKernel& kernel,
								  uint32_t index,
								  const IColor& color) const;
	private:
		std::weak_ptr<Context> mContext;
		ImageDescription mDescription;

		CUarray mArray = nullptr;
		CUtexObject mTextureObject = 0;
		CUsurfObject mSurfaceObject = 0;
	};
}

#endif