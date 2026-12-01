#include "Backends/CUDA/CUDAImageFillModule.h"

#if GPUWORKS_WITH_CUDA

#include "Backends/CUDA/CUDACommon.h"
#include "Backends/CUDA/CUDAEvent.h"
#include "Backends/CUDA/CUDAContext.h"

namespace Gpu::CUDA
{
	// Format IDs are internal to this module: 0=R32F, 1=RG32F, 2=RGBA32F, 3=RGBA8.
	// Image kind IDs: 0=2D, 1=2D layered, 2=3D.
	constexpr const char* FillSource = R"CUDA(
		#include <cuda_runtime.h>
        #include <cuda_fp16.h>

        // kind: 0 = 2D, 1 = 2D array, 2 = 3D
        template<typename T>
        __device__ __forceinline__
        void store(
            cudaSurfaceObject_t surface,
            int kind,
            int x, int y, int z,
            T value)
        {
            // Surface x coordinates are measured in bytes.
            const int byteX = x * static_cast<int>(sizeof(T));

            if (kind == 0)
                surf2Dwrite(value, surface, byteX, y);
            else if (kind == 1)
                surf2DLayeredwrite(value, surface, byteX, y, z);
            else
                surf3Dwrite(value, surface, byteX, y, z);
        }

        template<typename T>
        __device__ __forceinline__
        void fill(
            cudaSurfaceObject_t surface,
            int kind,
            int ox, int oy, int oz,
            int width, int height, int depth,
            T color)
        {
            const int x = static_cast<int>(
                blockIdx.x * blockDim.x + threadIdx.x);
            const int y = static_cast<int>(
                blockIdx.y * blockDim.y + threadIdx.y);
            const int z = static_cast<int>(
                blockIdx.z * blockDim.z + threadIdx.z);

            if (x < width && y < height && z < depth)
                store(surface, kind,
                      ox + x, oy + y, oz + z, color);
        }

        // Float16 conversion helpers.
        // Represent half values as their raw 16-bit bit patterns.

        __device__ __forceinline__
        unsigned short toHalfBits(float v)
        {
            return __half_as_ushort(__float2half_rn(v));
        }

        __device__ __forceinline__
        ushort2 toHalfBits(float2 v)
        {
            return make_ushort2(
                toHalfBits(v.x),
                toHalfBits(v.y));
        }

        __device__ __forceinline__
        ushort4 toHalfBits(float4 v)
        {
            return make_ushort4(
                toHalfBits(v.x),
                toHalfBits(v.y),
                toHalfBits(v.z),
                toHalfBits(v.w));
        }

        // Generate kernels that directly store their argument.
        #define DEFINE_FILL_KERNEL(NAME, TYPE)                      \
        extern "C" __global__ void NAME(                            \
            cudaSurfaceObject_t s, int kind,                        \
            int ox, int oy, int oz, int w, int h, int d,            \
            TYPE value)                                             \
        {                                                           \
            fill(s, kind, ox, oy, oz, w, h, d, value);              \
        }

        // 8-bit unsigned normalized (already packed on CPU)
        DEFINE_FILL_KERNEL(FillR8, uchar1)
        DEFINE_FILL_KERNEL(FillRG8, uchar2)
        DEFINE_FILL_KERNEL(FillRGBA8, uchar4)

        // 32-bit floating point
        DEFINE_FILL_KERNEL(FillR32F, float)
        DEFINE_FILL_KERNEL(FillRG32F, float2)
        DEFINE_FILL_KERNEL(FillRGBA32F, float4)

        // 32-bit unsigned integer
        DEFINE_FILL_KERNEL(FillR32U, unsigned int)
        DEFINE_FILL_KERNEL(FillRG32U, uint2)
        DEFINE_FILL_KERNEL(FillRGBA32U, uint4)

        // 32-bit signed integer
        DEFINE_FILL_KERNEL(FillR32S, int)

        #undef DEFINE_FILL_KERNEL

        // 16-bit floating point.
        // Input ABI uses 32-bit floats; storage uses 16-bit half bits.

        extern "C" __global__
        void FillR16F(
            cudaSurfaceObject_t s, int kind,
            int ox, int oy, int oz, int w, int h, int d,
            float value)
        {
            fill(s, kind, ox, oy, oz, w, h, d,
                 toHalfBits(value));
        }

        extern "C" __global__
        void FillRG16F(
            cudaSurfaceObject_t s, int kind,
            int ox, int oy, int oz, int w, int h, int d,
            float2 value)
        {
            fill(s, kind, ox, oy, oz, w, h, d,
                 toHalfBits(value));
        }

        extern "C" __global__
        void FillRGBA16F(
            cudaSurfaceObject_t s, int kind,
            int ox, int oy, int oz, int w, int h, int d,
            float4 value)
        {
            fill(s, kind, ox, oy, oz, w, h, d,
                 toHalfBits(value));
        }
	)CUDA";

	
	CUDAImageFillModule::CUDAImageFillModule(const std::shared_ptr<Context>& Context)
		: mContext(Context)
	{
		Initialize();
	}

	bool CUDAImageFillModule::Initialize(std::string* outError)
	{
		std::lock_guard<std::mutex> Lock(mInitializeMutex);

		if (mProgram)
			return true;

		auto ContextPtr = mContext.lock();

		if (!ContextPtr)
			return false;

		mProgram = ContextPtr->CreateProgramFromSource(FillSource,
													   ProgramLanguage::CUDA,
													   outError);

		return mProgram != nullptr;
	}

	std::shared_ptr<IKernel> CUDAImageFillModule::CreateFillKernel(PixelFormat Format)
	{
		std::lock_guard<std::mutex> Lock(mInitializeMutex);

		if (!mProgram)
			return nullptr;

		const char* Name = nullptr;

		switch (Format)
		{
		case PixelFormat::R8:       Name = "FillR8";       break;
		case PixelFormat::RG8:      Name = "FillRG8";      break;
		case PixelFormat::RGBA8:    Name = "FillRGBA8";    break;

		case PixelFormat::R16F:     Name = "FillR16F";     break;
		case PixelFormat::RG16F:    Name = "FillRG16F";    break;
		case PixelFormat::RGBA16F:  Name = "FillRGBA16F";  break;

		case PixelFormat::R32F:     Name = "FillR32F";     break;
		case PixelFormat::RG32F:    Name = "FillRG32F";    break;
		case PixelFormat::RGBA32F:  Name = "FillRGBA32F";  break;

		case PixelFormat::R32U:     Name = "FillR32U";     break;
		case PixelFormat::RG32U:    Name = "FillRG32U";    break;
		case PixelFormat::RGBA32U:  Name = "FillRGBA32U";  break;

		case PixelFormat::R32S:     Name = "FillR32S";     break;

		default:
			return nullptr;
		}

		return mProgram->CreateKernel(Name);
	}
}

#endif // GPUWORKS_WITH_CUDA