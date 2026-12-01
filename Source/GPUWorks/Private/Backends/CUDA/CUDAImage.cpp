#include "Backends/CUDA/CUDAImage.h"

#if GPUWORKS_WITH_CUDA

#include "Backends/CUDA/CUDAContext.h"
#include "Backends/CUDA/CUDACommon.h"
#include "Backends/CUDA/CUDAQueue.h"
#include "Backends/CUDA/CUDAEvent.h"

#include "Backends/CUDA/CUDAImageFillModule.h"

namespace Gpu::CUDA
{
	static bool MakeArrayDescription(const ImageDescription& desc,
									 CUDA_ARRAY3D_DESCRIPTOR& out)
	{
		out = {};

		if (!desc.Width || !desc.Height)
		{
			return false;
		}

		out.Width = desc.Width;
		out.Height = desc.Height;

		switch (desc.Type)
		{
		case ImageType::Tex2D:
			if (desc.DepthOrLayers > 1) return false;
			out.Depth = 0;
			break;
		case ImageType::Tex2DArray:
			if (!desc.DepthOrLayers) return false;
			out.Depth = desc.DepthOrLayers;
			out.Flags |= CUDA_ARRAY3D_LAYERED;
			break;
		case ImageType::Tex3D:
			if (!desc.DepthOrLayers) return false;
			out.Depth = desc.DepthOrLayers;
			break;
		default: return false;
		}
		switch (desc.Format)
		{
		case PixelFormat::R8:       out.Format = CU_AD_FORMAT_UNSIGNED_INT8; out.NumChannels = 1; break;
		case PixelFormat::RG8:      out.Format = CU_AD_FORMAT_UNSIGNED_INT8; out.NumChannels = 2; break;
		case PixelFormat::RGBA8:    out.Format = CU_AD_FORMAT_UNSIGNED_INT8; out.NumChannels = 4; break;
		case PixelFormat::R16F:     out.Format = CU_AD_FORMAT_HALF; out.NumChannels = 1; break;
		case PixelFormat::RG16F:    out.Format = CU_AD_FORMAT_HALF; out.NumChannels = 2; break;
		case PixelFormat::RGBA16F:  out.Format = CU_AD_FORMAT_HALF; out.NumChannels = 4; break;
		case PixelFormat::R32F:     out.Format = CU_AD_FORMAT_FLOAT; out.NumChannels = 1; break;
		case PixelFormat::RG32F:    out.Format = CU_AD_FORMAT_FLOAT; out.NumChannels = 2; break;
		case PixelFormat::RGBA32F:  out.Format = CU_AD_FORMAT_FLOAT; out.NumChannels = 4; break;
		case PixelFormat::R32U:     out.Format = CU_AD_FORMAT_UNSIGNED_INT32; out.NumChannels = 1; break;
		case PixelFormat::RG32U:    out.Format = CU_AD_FORMAT_UNSIGNED_INT32; out.NumChannels = 2; break;
		case PixelFormat::RGBA32U:  out.Format = CU_AD_FORMAT_UNSIGNED_INT32; out.NumChannels = 4; break;
		case PixelFormat::R32S:     out.Format = CU_AD_FORMAT_SIGNED_INT32; out.NumChannels = 1; break;
		default: return false;
		}

		if (desc.AccessMode != Access::ReadOnly)
			out.Flags |= CUDA_ARRAY3D_SURFACE_LDST;

		return true;
	}

	static bool ValidRegion(const ImageDescription& desc, const ImageRegion& r)
	{
		const size_t depth = desc.Type == ImageType::Tex2D ? 1 : desc.DepthOrLayers;
		return r.Width && r.Height && r.Depth &&
			r.X <= desc.Width && r.Y <= desc.Height && r.Z <= depth &&
			r.Width <= desc.Width - r.X &&
			r.Height <= desc.Height - r.Y &&
			r.Depth <= depth - r.Z;
	}

	// CUDA_MEMCPY3D has no independent slice-pitch field: slice stride
	// is Pitch * Height. Reject unrepresentable host layouts.
	static bool MakeHostLayout(const ImageRegion& region, const ImageLayout& layout,
		size_t bpp, size_t bufferBytes,
		size_t& widthBytes, size_t& pitch,
		size_t& hostHeight)
	{
		if (!bpp || region.Width > SIZE_MAX / bpp) return false;
		widthBytes = size_t(region.Width) * bpp;
		pitch = layout.RowPitchBytes ? layout.RowPitchBytes : widthBytes;
		if (pitch < widthBytes) return false;
		hostHeight = region.Height;
		if (layout.SlicePitchBytes)
		{
			if (layout.SlicePitchBytes % pitch) return false;
			hostHeight = layout.SlicePitchBytes / pitch;
			if (hostHeight < region.Height) return false;
		}
		if (hostHeight && pitch > SIZE_MAX / hostHeight) return false;
		const size_t sliceStride = pitch * hostHeight;
		if (region.Depth - 1 > SIZE_MAX / sliceStride) return false;
		const size_t sliceOffset = size_t(region.Depth - 1) * sliceStride;
		if (region.Height - 1 > (SIZE_MAX - sliceOffset) / pitch) return false;
		const size_t rowOffset = size_t(region.Height - 1) * pitch;
		if (widthBytes > SIZE_MAX - sliceOffset - rowOffset) return false;
		return sliceOffset + rowOffset + widthBytes <= bufferBytes;
	}

	Image::Image(std::shared_ptr<Context> Context,
				 const ImageDescription& Description)
		: mContext(Context),
		mDescription(Description)
	{
	}

	Image::~Image()
	{
		auto context = mContext.lock();
		if (!context)
		{
			return; // Context must outlive its resources.
		}

		ContextGuard guard(context->GetCUDAContext());

		// Caller must complete outstanding GPU work before image destruction.
		if (mSurfaceObject)
		{
			cuSurfObjectDestroy(mSurfaceObject);
			mSurfaceObject = 0;
		}

		if (mTextureObject)
		{
			cuTexObjectDestroy(mTextureObject);
			mTextureObject = 0;
		}

		if (mArray)
		{
			cuArrayDestroy(mArray);
			mArray = nullptr;
		}
	}

	bool Image::Initialize()
	{
		auto context = mContext.lock();

		if (!context || mArray)
		{
			return false;
		}

		ContextGuard guard(context->GetCUDAContext());
		CUDA_ARRAY3D_DESCRIPTOR desc{};
		if (!MakeArrayDescription(mDescription, desc)) return false;
		if (cuArray3DCreate(&mArray, &desc) != CUDA_SUCCESS) return false;

		CUDA_RESOURCE_DESC resource{};
		resource.resType = CU_RESOURCE_TYPE_ARRAY;
		resource.res.array.hArray = mArray;

		if (mDescription.AccessMode != Access::WriteOnly)
		{
			CUDA_TEXTURE_DESC texture{};
			texture.addressMode[0] = CU_TR_ADDRESS_MODE_CLAMP;
			texture.addressMode[1] = CU_TR_ADDRESS_MODE_CLAMP;
			texture.addressMode[2] = CU_TR_ADDRESS_MODE_CLAMP;
			texture.filterMode = CU_TR_FILTER_MODE_POINT;
			// Integer formats use integer reads; normalized 8-bit formats
			// must use normalized-float reads for texture sampling.
			if (mDescription.Format == PixelFormat::R32U ||
				mDescription.Format == PixelFormat::RG32U ||
				mDescription.Format == PixelFormat::RGBA32U ||
				mDescription.Format == PixelFormat::R32S)
				texture.flags |= CU_TRSF_READ_AS_INTEGER;
			if (cuTexObjectCreate(&mTextureObject, &resource, &texture, nullptr) != CUDA_SUCCESS)
				return false; // Destructor releases the array.
		}
		if (mDescription.AccessMode != Access::ReadOnly)
		{
			if (cuSurfObjectCreate(&mSurfaceObject, &resource) != CUDA_SUCCESS)
				return false;
		}
		return true;
	}

	uint32_t Image::GetChannels() const
	{
		switch (mDescription.Format)
		{
			case PixelFormat::R8:
			case PixelFormat::R16F:
			case PixelFormat::R32F:
			case PixelFormat::R32U:
			case PixelFormat::R32S:
			{
				return 1;
			}
			case PixelFormat::RG8:
			case PixelFormat::RG16F:
			case PixelFormat::RG32F:
			case PixelFormat::RG32U:
			{
				return 2;
			}
			case PixelFormat::RGBA8:
			case PixelFormat::RGBA16F:
			case PixelFormat::RGBA32F:
			case PixelFormat::RGBA32U:
			{
				return 4;
			}
			default:
			{
				return 0;
			}
		}
	}

	uint32_t Image::GetBytesSize() const
	{
		return mDescription.Width *
			   mDescription.Height *
			   mDescription.DepthOrLayers *
			   GetPixelFormatSize(mDescription.Format);
	}

	bool Image::Upload(IQueue& queue,
					   const void* srcData,
					   size_t srcBytes,
					   const ImageRegion& region,
					   const ImageLayout& layout)
	{
		auto _event = UploadAsync(queue,
								  srcData,
								  srcBytes,
								  region,
								  layout);

		if (!_event)
		{
			return false;
		}

		_event->Wait();
		return true;
	}

	bool Image::Download(IQueue& queue,
						 void* dstData,
						 size_t dstBytes,
						 const ImageRegion& region,
						 const ImageLayout& layout)
	{
		auto _event = DownloadAsync(queue,
									dstData,
									dstBytes,
									region,
									layout);

		if (!_event)
		{
			return false;
		}

		_event->Wait();
		return true;
	}

	bool Image::Fill(IQueue& queue,
					 const IColor& color,
					 const ImageRegion& region)
	{
		auto _event = FillAsync(queue,
								color,
								region);

		if (!_event)
		{
			return false;
		}

		_event->Wait();
		return true;
	}

	std::shared_ptr<IEvent> Image::UploadAsync(IQueue& queue,
											   const void* srcData,
											   size_t srcBytes,
											   const ImageRegion& region,
											   const ImageLayout& layout)
	{
		CUDA::Queue* _queue = reinterpret_cast<CUDA::Queue*>(&queue);
		auto context = mContext.lock();

		if (!_queue || !context || !mArray || !srcData || !ValidRegion(mDescription, region))
		{
			return nullptr;
		}

		size_t widthBytes = 0, pitch = 0, hostHeight = 0;
		if (!MakeHostLayout(region, layout, GetPixelFormatSize(mDescription.Format),
			srcBytes, widthBytes, pitch, hostHeight))
		{
			return nullptr;
		}
		ContextGuard Guard(context->GetCUDAContext());

		const size_t Bpp = GetPixelFormatSize(mDescription.Format);

		CUDA_MEMCPY3D copy;

		copy.srcMemoryType = CU_MEMORYTYPE_HOST;
		copy.srcHost = srcData;
		copy.srcPitch = pitch;
		copy.srcHeight = hostHeight;
		copy.dstMemoryType = CU_MEMORYTYPE_ARRAY;
		copy.dstArray = mArray;
		copy.dstXInBytes = size_t(region.X) * GetPixelFormatSize(mDescription.Format);
		copy.dstY = region.Y;
		copy.dstZ = region.Z;
		copy.WidthInBytes = widthBytes;
		copy.Height = region.Height;
		copy.Depth = region.Depth;

		CUresult result = cuMemcpy3DAsync(&copy, _queue->GetCUDAStream());
		if (result != CUDA_SUCCESS)
		{
			return nullptr;
		}
		return _queue->RecordEvent();
	}

	std::shared_ptr<Gpu::IEvent> Image::DownloadAsync(IQueue& queue,
													  void* dstData,
													  size_t dstBytes,
													  const ImageRegion& region,
													  const ImageLayout& layout)
	{
		CUDA::Queue* _queue = reinterpret_cast<CUDA::Queue*>(&queue);
		auto context = mContext.lock();

		if (!_queue || !context || !mArray || !dstData || !ValidRegion(mDescription, region))
		{
			return nullptr;
		}

		size_t widthBytes = 0, pitch = 0, hostHeight = 0;
		if (!MakeHostLayout(region, layout, GetPixelFormatSize(mDescription.Format),
			dstBytes, widthBytes, pitch, hostHeight))
		{
			return nullptr;
		}

		ContextGuard guard(context->GetCUDAContext());
		CUDA_MEMCPY3D copy{};
		copy.dstMemoryType = CU_MEMORYTYPE_HOST;
		copy.dstHost = dstData;
		copy.dstPitch = pitch;
		copy.dstHeight = hostHeight;
		copy.srcMemoryType = CU_MEMORYTYPE_ARRAY;
		copy.srcArray = mArray;
		copy.srcXInBytes = size_t(region.X) * GetPixelFormatSize(mDescription.Format);
		copy.srcY = region.Y;
		copy.srcZ = region.Z;
		copy.WidthInBytes = widthBytes;
		copy.Height = region.Height;
		copy.Depth = region.Depth;

		CUresult result = cuMemcpy3DAsync(&copy, _queue->GetCUDAStream());
		if (result != CUDA_SUCCESS)
		{
			return nullptr;
		}
		return _queue->RecordEvent();
	}

	std::shared_ptr<Gpu::IEvent> Image::FillAsync(IQueue& queue,
												  const IColor& color,
												  const ImageRegion& region)
	{
		CUDA::Queue* _queue = reinterpret_cast<CUDA::Queue*>(&queue);
		auto Context = mContext.lock();

		if (!_queue || !Context || !mArray || !mSurfaceObject)
		{
			return nullptr;
		}

		if (mDescription.AccessMode == Access::ReadOnly)
		{
			return nullptr;
		}

		const size_t Depth = mDescription.Type == ImageType::Tex2D ? 1 : mDescription.DepthOrLayers;

		if (region.Width == 0 ||
			region.Height == 0 ||
			region.Depth == 0 ||
			region.X > mDescription.Width ||
			region.Y > mDescription.Height ||
			region.Z > Depth ||
			region.Width > mDescription.Width - region.X ||
			region.Height > mDescription.Height - region.Y ||
			region.Depth > Depth - region.Z)
		{
			return nullptr;
		}

		// Kernel parameters use int coordinates.
		constexpr size_t MaxCoordinate = static_cast<size_t>(std::numeric_limits<int>::max());

		if (region.X > MaxCoordinate ||
			region.Y > MaxCoordinate ||
			region.Z > MaxCoordinate ||
			region.Width > MaxCoordinate ||
			region.Height > MaxCoordinate ||
			region.Depth > MaxCoordinate)
		{
			return nullptr;
		}

		std::shared_ptr<CUDAImageFillModule> fillModule = Context->GetImageFillModule();
		if (!fillModule)
		{
			return nullptr;
		}

		std::shared_ptr<IKernel> kernel = fillModule->CreateFillKernel(mDescription.Format);
		if (!kernel)
		{
			return nullptr;
		}

		int kind = 0;
		int dim = 1;
		switch (mDescription.Type)
		{
			case ImageType::Tex2D:
			{
				kind = 0;
				dim = 2;
				break;
			}
			case ImageType::Tex2DArray:
			{
				kind = 1;
				dim = 3;
				break;
			}
			case ImageType::Tex3D:
			{
				kind = 2;
				dim = 3;
				break;
			}
			default:
			{
				return nullptr;
			}
		}

		const CUsurfObject Surface = mSurfaceObject;

		const int OriginX = static_cast<int>(region.X);
		const int OriginY = static_cast<int>(region.Y);
		const int OriginZ = static_cast<int>(region.Z);

		const int Width = static_cast<int>(region.Width);
		const int Height = static_cast<int>(region.Height);
		const int RegionDepth = static_cast<int>(region.Depth);

		// Bind all nine parameters.
		// Assumes SetValueArg returns bool.
		if (!kernel->SetValueArg(0, &Surface, sizeof(Surface)) ||
			!kernel->SetValueArg(1, &kind, sizeof(kind)) ||
			!kernel->SetValueArg(2, &OriginX, sizeof(OriginX)) ||
			!kernel->SetValueArg(3, &OriginY, sizeof(OriginY)) ||
			!kernel->SetValueArg(4, &OriginZ, sizeof(OriginZ)) ||
			!kernel->SetValueArg(5, &Width, sizeof(Width)) ||
			!kernel->SetValueArg(6, &Height, sizeof(Height)) ||
			!kernel->SetValueArg(7, &RegionDepth, sizeof(RegionDepth)) ||
			!SetFillColorArgument(*kernel, 8, color))
		{
			return nullptr;
		}

		// Use the same workgroup configuration for all formats.
		constexpr uint32_t GroupX = 8;
		constexpr uint32_t GroupY = 8;
		constexpr uint32_t GroupZ = 4;

		// Construct using your existing DispatchDescription API.
		DispatchDescription Dispatch;

		// These assignments are illustrative; adapt field names
		// to the actual DispatchDescription declaration.
		Dispatch.mGlobal[0] = region.Width;
		Dispatch.mGlobal[1] = region.Height;
		Dispatch.mGlobal[2] = region.Depth;

		Dispatch.mLocal[0] = GroupX;
		Dispatch.mLocal[1] = GroupY;
		Dispatch.mLocal[2] = GroupZ;

		Dispatch.mDim = dim;

		ContextGuard Guard(Context->GetCUDAContext());

		return _queue->Dispatch(*kernel,
								Dispatch);
	}

	namespace
	{
		template<typename T, size_t N>
		bool BindComponents(Gpu::IKernel& Kernel,
							uint32_t Index,
							const Gpu::IColor& Color)
		{
			static_assert(sizeof(T) == 4);
			static_assert(N >= 1 && N <= 4);

			const auto Components = Color.As<T>();

			// Preserve the natural ABI alignment of T.
			alignas(16) std::array<T, N> Values{};

			for (size_t I = 0; I < N; ++I)
			{
				Values[I] = Components[I];
			}

			return Kernel.SetValueArg(Index,
									  Values.data(),
									  sizeof(Values));
		}

		template<size_t N>
		bool BindNormalized8(
			Gpu::IKernel& Kernel,
			uint32_t Index,
			const Gpu::IColor& Color)
		{
			static_assert(N >= 1 && N <= 4);

			const auto Components = Color.As<float>();

			alignas(4) std::array<uint8_t, N> Values{};

			for (size_t I = 0; I < N; ++I)
			{
				const float Component =
					std::isnan(Components[I])
					? 0.0f
					: std::clamp(
						Components[I], 0.0f, 1.0f);

				Values[I] = static_cast<uint8_t>(
					std::lround(Component * 255.0f));
			}

			return Kernel.SetValueArg(
				Index,
				Values.data(),
				sizeof(Values));
		}
	}

	bool Image::SetFillColorArgument(IKernel& kernel,
									 uint32_t index,
									 const IColor& color) const
	{
		switch (mDescription.Format)
		{
		// ----------------------------------------
		// Unsigned normalized 8-bit formats
		// ----------------------------------------

		case PixelFormat::R8:
			return color.Type == ImageFillColorType::Float &&
				BindNormalized8<1>(kernel, index, color);

		case PixelFormat::RG8:
			return color.Type == ImageFillColorType::Float &&
				BindNormalized8<2>(kernel, index, color);

		case PixelFormat::RGBA8:
			return color.Type == ImageFillColorType::Float &&
				BindNormalized8<4>(kernel, index, color);

		// ----------------------------------------
		// Half-precision floating-point formats
		//
		// CUDA kernel receives float/float2/float4
		// and converts to half storage.
		// ----------------------------------------
		case PixelFormat::R16F:
			return color.Type == ImageFillColorType::Float &&
				BindComponents<float, 1>(
					kernel, index, color);

		case PixelFormat::RG16F:
			return color.Type == ImageFillColorType::Float &&
				BindComponents<float, 2>(
					kernel, index, color);

		case PixelFormat::RGBA16F:
			return color.Type == ImageFillColorType::Float &&
				BindComponents<float, 4>(
					kernel, index, color);

		// ----------------------------------------
		// 32-bit floating-point formats
		// ----------------------------------------
		case PixelFormat::R32F:
			return color.Type == ImageFillColorType::Float &&
								 BindComponents<float, 1>(kernel, index, color);

		case PixelFormat::RG32F:
			return color.Type == ImageFillColorType::Float &&
								 BindComponents<float, 2>(kernel, index, color);

		case PixelFormat::RGBA32F:
			return color.Type == ImageFillColorType::Float &&
								 BindComponents<float, 4>(kernel, index, color);

			// ----------------------------------------
			// 32-bit unsigned integer formats
			// ----------------------------------------

		case PixelFormat::R32U:
			return color.Type == ImageFillColorType::UnsignedInteger &&
				BindComponents<uint32_t, 1>(
					kernel, index, color);

		case PixelFormat::RG32U:
			return color.Type == ImageFillColorType::UnsignedInteger &&
				BindComponents<uint32_t, 2>(
					kernel, index, color);

		case PixelFormat::RGBA32U:
			return color.Type == ImageFillColorType::UnsignedInteger &&
				BindComponents<uint32_t, 4>(
					kernel, index, color);

			// ----------------------------------------
			// 32-bit signed integer format
			// ----------------------------------------

		case PixelFormat::R32S:
			return color.Type == ImageFillColorType::SignedInteger &&
				BindComponents<int32_t, 1>(
					kernel, index, color);

		default:
			return false;
		}
	}
}

#endif