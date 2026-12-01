#pragma once

#include "GPUTypes.h"

#include <string>

namespace Gpu
{
	class ProgramPrelude
	{
	public:
		static std::string Get(Backend backend)
		{
			switch (backend)
			{
				case Backend::OpenCL:
				{
					return GetOpenCL();
				}
				case Backend::CUDA:
				{
					return GetCUDA();
				}
				default:
				{
					return "";
				}
			}
		}

	private:
		static std::string GetOpenCL()
		{
			return R"GPUWORKS(
				#define GPU_BACKEND_OPENCL 1
				#define GPU_BACKEND_CUDA 0

				#define GPU_KERNEL __kernel
				#define GPU_DEVICE inline
				#define GPU_GLOBAL __global
				#define GPU_LOCAL __local
				#define GPU_CONSTANT __constant
				#define GPU_PRIVATE __private

				#define GPU_GLOBAL_ID_X() get_global_id(0)
				#define GPU_GLOBAL_ID_Y() get_global_id(1)
				#define GPU_GLOBAL_ID_Z() get_global_id(2)

				#define GPU_LOCAL_ID_X() get_local_id(0)
				#define GPU_LOCAL_ID_Y() get_local_id(1)
				#define GPU_LOCAL_ID_Z() get_local_id(2)

				#define GPU_GROUP_ID_X() get_group_id(0)
				#define GPU_GROUP_ID_Y() get_group_id(1)
				#define GPU_GROUP_ID_Z() get_group_id(2)

				#define GPU_GLOBAL_SIZE_X() get_global_size(0)
				#define GPU_GLOBAL_SIZE_Y() get_global_size(1)
				#define GPU_GLOBAL_SIZE_Z() get_global_size(2)

				#define GPU_LOCAL_SIZE_X() get_local_size(0)
				#define GPU_LOCAL_SIZE_Y() get_local_size(1)
				#define GPU_LOCAL_SIZE_Z() get_local_size(2)

				#define GPU_GROUP_COUNT_X() get_num_groups(0)
				#define GPU_GROUP_COUNT_Y() get_num_groups(1)
				#define GPU_GROUP_COUNT_Z() get_num_groups(2)

				#define GPU_LOCAL_BARRIER() barrier(CLK_LOCAL_MEM_FENCE)

				#define GPU_INT2(x,y) ((int2)((x),(y)))
				#define GPU_INT3(x,y,z) ((int3)((x),(y),(z)))
				#define GPU_INT4(x,y,z,w) ((int4)((x),(y),(z),(w)))

				#define GPU_UINT2(x,y) ((uint2)((x),(y)))
				#define GPU_UINT4(x,y,z,w) ((uint4)((x),(y),(z),(w)))

				#define GPU_FLOAT2(x,y) ((float2)((x),(y)))
				#define GPU_FLOAT3(x,y,z) ((float3)((x),(y),(z)))
				#define GPU_FLOAT4(x,y,z,w) ((float4)((x),(y),(z),(w)))

				#define GPU_MIN(a,b) min((a),(b))
				#define GPU_MAX(a,b) max((a),(b))
				#define GPU_CLAMP(x,a,b) clamp((x),(a),(b))
				#define GPU_LERP(a,b,t) mix((a),(b),(t))
				#define GPU_SATURATE(x) clamp((x),0.0f,1.0f)
				#define GPU_DOT(a,b) dot((a),(b))
				#define GPU_LENGTH(a) length((a))
				#define GPU_NORMALIZE(a) normalize((a))
				#define GPU_FLOOR(a) floor((a))
				#define GPU_FRACT_SCALAR(a) ((a)-floor(a))

				#if GPU_HAS_IMAGE_2D
					#define GPU_IMAGE2D_READ(name) read_only image2d_t name
					#define GPU_IMAGE2D_WRITE(name) write_only image2d_t name
					#define GPU_IMAGE2D_READWRITE(name) read_write image2d_t name
					#define GPU_IMAGE_WIDTH(img) get_image_width(img)
					#define GPU_IMAGE_HEIGHT(img) get_image_height(img)
					#define GPU_IMAGE_IN_BOUNDS(p,w,h) ((p).x >= 0 && (p).y >= 0 && (p).x < (w) && (p).y < (h))

					// Explicit nearest sampler for read_only image2d_t, integer coordinates.
					#define GPUWORKS_NEAREST_SAMPLER (CLK_NORMALIZED_COORDS_FALSE | CLK_ADDRESS_CLAMP_TO_EDGE | CLK_FILTER_NEAREST)
					#define GPUWORKS_READ_F(img,p) read_imagef((img), GPUWORKS_NEAREST_SAMPLER, (p))
					#define GPUWORKS_READ_UI(img,p) read_imageui((img), GPUWORKS_NEAREST_SAMPLER, (p))
					#define GPUWORKS_READ_I(img,p) read_imagei((img), GPUWORKS_NEAREST_SAMPLER, (p))

					// For read_write images (OpenCL 2.0+), use samplerless reads instead.
					#define GPU_IMAGE_RW_LOAD_FLOAT4(img,p) read_imagef((img),(p))
					#define GPU_IMAGE_RW_LOAD_UINT4(img,p) read_imageui((img),(p))
					#define GPU_IMAGE_RW_LOAD_INT4(img,p) read_imagei((img),(p))

					#define GPU_IMAGE_LOAD_R8(img,p) GPUWORKS_READ_F(img,p).x
					#define GPU_IMAGE_LOAD_RG8(img,p) GPUWORKS_READ_F(img,p).xy
					#define GPU_IMAGE_LOAD_RGBA8(img,p) GPUWORKS_READ_F(img,p)

					#if GPU_HAS_FLOAT16
						#define GPU_IMAGE_LOAD_R16F(img,p) GPUWORKS_READ_F(img,p).x
						#define GPU_IMAGE_LOAD_RG16F(img,p) GPUWORKS_READ_F(img,p).xy
						#define GPU_IMAGE_LOAD_RGBA16F(img,p) GPUWORKS_READ_F(img,p)
					#endif

					#define GPU_IMAGE_LOAD_R32F(img,p) GPUWORKS_READ_F(img,p).x
					#define GPU_IMAGE_LOAD_RG32F(img,p) GPUWORKS_READ_F(img,p).xy
					#define GPU_IMAGE_LOAD_RGBA32F(img,p) GPUWORKS_READ_F(img,p)

					#define GPU_IMAGE_LOAD_R32U(img,p) GPUWORKS_READ_UI(img,p).x
					#define GPU_IMAGE_LOAD_RG32U(img,p) GPUWORKS_READ_UI(img,p).xy

					#define GPU_IMAGE_LOAD_RGBA32U(img,p) GPUWORKS_READ_UI(img,p)
					#define GPU_IMAGE_LOAD_R32S(img,p) GPUWORKS_READ_I(img,p).x

					#define GPU_IMAGE_STORE_R8(img,p,v) write_imagef((img),(p),GPU_FLOAT4((v),0.0f,0.0f,1.0f))
					#define GPU_IMAGE_STORE_RG8(img,p,v) write_imagef((img),(p),GPU_FLOAT4((v).x,(v).y,0.0f,1.0f))
					#define GPU_IMAGE_STORE_RGBA8(img,p,v) write_imagef((img),(p),(v))

					#if GPU_HAS_FLOAT16
						#define GPU_IMAGE_STORE_R16F(img,p,v) write_imagef((img),(p),GPU_FLOAT4((v),0.0f,0.0f,1.0f))
						#define GPU_IMAGE_STORE_RG16F(img,p,v) write_imagef((img),(p),GPU_FLOAT4((v).x,(v).y,0.0f,1.0f))
						#define GPU_IMAGE_STORE_RGBA16F(img,p,v) write_imagef((img),(p),(v))
					#endif

					#define GPU_IMAGE_STORE_R32F(img,p,v) write_imagef((img),(p),GPU_FLOAT4((v),0.0f,0.0f,1.0f))
					#define GPU_IMAGE_STORE_RG32F(img,p,v) write_imagef((img),(p),GPU_FLOAT4((v).x,(v).y,0.0f,1.0f))
					#define GPU_IMAGE_STORE_RGBA32F(img,p,v) write_imagef((img),(p),(v))

					#define GPU_IMAGE_STORE_R32U(img,p,v) write_imageui((img),(p),GPU_UINT4((v),0u,0u,0u))
					#define GPU_IMAGE_STORE_RG32U(img,p,v) write_imageui((img),(p),GPU_UINT4((v).x,(v).y,0u,0u))

					#define GPU_IMAGE_STORE_RGBA32U(img,p,v) write_imageui((img),(p),(v))
					#define GPU_IMAGE_STORE_R32S(img,p,v) write_imagei((img),(p),GPU_INT4((v),0,0,0))
				#endif

				#if GPU_HAS_IMAGE_SAMPLING
					// OpenCL texture arguments need a separate sampler argument; CUDA texture handles embed it.
					#define GPU_TEXTURE2D(name) read_only image2d_t name, sampler_t name##_sampler
					#define GPU_SAMPLE2D_FLOAT4(name,uv) read_imagef((name),name##_sampler,(uv))
					#define GPU_SAMPLE2D_UINT4(name,uv) read_imageui((name),name##_sampler,(uv))
					#define GPU_SAMPLE2D_INT4(name,uv) read_imagei((name),name##_sampler,(uv))
				#endif
			)GPUWORKS";
		}

		static std::string GetCUDA()
		{
			return R"GPUWORKS(
				#define GPU_BACKEND_OPENCL 0
				#define GPU_BACKEND_CUDA 1

				#include <cuda_runtime.h>
				#include <cuda_fp16.h>

				#define GPU_KERNEL extern "C" __global__
				#define GPU_DEVICE __device__ __forceinline__
				#define GPU_GLOBAL
				#define GPU_LOCAL __shared__
				#define GPU_CONSTANT __constant__
				#define GPU_PRIVATE

				#define GPU_GLOBAL_ID_X() (blockIdx.x*blockDim.x+threadIdx.x)
				#define GPU_GLOBAL_ID_Y() (blockIdx.y*blockDim.y+threadIdx.y)
				#define GPU_GLOBAL_ID_Z() (blockIdx.z*blockDim.z+threadIdx.z)

				#define GPU_LOCAL_ID_X() threadIdx.x
				#define GPU_LOCAL_ID_Y() threadIdx.y
				#define GPU_LOCAL_ID_Z() threadIdx.z

				#define GPU_GROUP_ID_X() blockIdx.x
				#define GPU_GROUP_ID_Y() blockIdx.y
				#define GPU_GROUP_ID_Z() blockIdx.z

				#define GPU_GLOBAL_SIZE_X() (gridDim.x*blockDim.x)
				#define GPU_GLOBAL_SIZE_Y() (gridDim.y*blockDim.y)
				#define GPU_GLOBAL_SIZE_Z() (gridDim.z*blockDim.z)

				#define GPU_LOCAL_SIZE_X() blockDim.x
				#define GPU_LOCAL_SIZE_Y() blockDim.y
				#define GPU_LOCAL_SIZE_Z() blockDim.z

				#define GPU_GROUP_COUNT_X() gridDim.x
				#define GPU_GROUP_COUNT_Y() gridDim.y
				#define GPU_GROUP_COUNT_Z() gridDim.z

				#define GPU_LOCAL_BARRIER() __syncthreads()

				#define GPU_INT2(x,y) make_int2((x),(y))
				#define GPU_INT3(x,y,z) make_int3((x),(y),(z))
				#define GPU_INT4(x,y,z,w) make_int4((x),(y),(z),(w))

				#define GPU_UINT2(x,y) make_uint2((x),(y))
				#define GPU_UINT4(x,y,z,w) make_uint4((x),(y),(z),(w))

				#define GPU_FLOAT2(x,y) make_float2((x),(y))
				#define GPU_FLOAT3(x,y,z) make_float3((x),(y),(z))
				#define GPU_FLOAT4(x,y,z,w) make_float4((x),(y),(z),(w))

				#define GPU_MIN(a,b) fminf((a),(b))
				#define GPU_MAX(a,b) fmaxf((a),(b))
				#define GPU_CLAMP(x,a,b) fminf(fmaxf((x),(a)),(b))
				#define GPU_LERP(a,b,t) ((a)+((b)-(a))*(t))
				#define GPU_SATURATE(x) GPU_CLAMP((x),0.0f,1.0f)
				#define GPU_DOT(a,b) gpuworks_dot((a),(b))
				#define GPU_LENGTH(a) sqrtf(GPU_DOT((a),(a)))
				#define GPU_NORMALIZE(a) gpuworks_normalize((a))
				#define GPU_FLOOR(a) floorf(a)
				#define GPU_FRACT_SCALAR(a) ((a)-floorf(a))

				GPU_DEVICE float gpuworks_dot(float2 a,float2 b){return a.x*b.x+a.y*b.y;}
				GPU_DEVICE float gpuworks_dot(float3 a,float3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
				GPU_DEVICE float gpuworks_dot(float4 a,float4 b){return a.x*b.x+a.y*b.y+a.z*b.z+a.w*b.w;}
				GPU_DEVICE float2 gpuworks_normalize(float2 a){float s=rsqrtf(gpuworks_dot(a,a));return make_float2(a.x*s,a.y*s);}
				GPU_DEVICE float3 gpuworks_normalize(float3 a){float s=rsqrtf(gpuworks_dot(a,a));return make_float3(a.x*s,a.y*s,a.z*s);}
				GPU_DEVICE float4 gpuworks_normalize(float4 a){float s=rsqrtf(gpuworks_dot(a,a));return make_float4(a.x*s,a.y*s,a.z*s,a.w*s);}
				
				#if GPU_HAS_IMAGE_2D
					#define GPU_IMAGE2D_READ(name) cudaSurfaceObject_t name
					#define GPU_IMAGE2D_WRITE(name) cudaSurfaceObject_t name
					#define GPU_IMAGE2D_READWRITE(name) cudaSurfaceObject_t name

					// CUDA surfaces do not expose their dimensions: pass width/height as kernel arguments.
					#define GPU_IMAGE_IN_BOUNDS(p,w,h) ((p).x>=0 && (p).y>=0 && (p).x<(w) && (p).y<(h))
					GPU_DEVICE unsigned char gpuworks_unorm8(float v){v=fminf(fmaxf(v,0.0f),1.0f);return (unsigned char)floorf(v*255.0f+0.5f);}
					GPU_DEVICE float gpuworks_float8(unsigned char v){return (float)v*(1.0f/255.0f);}

					#if GPU_HAS_FLOAT16
						GPU_DEVICE unsigned short gpuworks_halfbits(float v){return __half_as_ushort(__float2half_rn(v));}
						GPU_DEVICE float gpuworks_fromhalfbits(unsigned short v){return __half2float(__ushort_as_half(v));}
					#endif

					#define GPUWORKS_LOAD(T,img,p) surf2Dread<T>((img),(p).x*(int)sizeof(T),(p).y)
					#define GPUWORKS_STORE(T,img,p,v) surf2Dwrite((v),(img),(p).x*(int)sizeof(T),(p).y)

					GPU_DEVICE float gpuworks_load_r8(cudaSurfaceObject_t s,int2 p){return gpuworks_float8(GPUWORKS_LOAD(unsigned char,s,p));}
					GPU_DEVICE float2 gpuworks_load_rg8(cudaSurfaceObject_t s,int2 p){uchar2 v=GPUWORKS_LOAD(uchar2,s,p);return make_float2(gpuworks_float8(v.x),gpuworks_float8(v.y));}
					GPU_DEVICE float4 gpuworks_load_rgba8(cudaSurfaceObject_t s,int2 p){uchar4 v=GPUWORKS_LOAD(uchar4,s,p);return make_float4(gpuworks_float8(v.x),gpuworks_float8(v.y),gpuworks_float8(v.z),gpuworks_float8(v.w));}
					GPU_DEVICE void gpuworks_store_r8(cudaSurfaceObject_t s,int2 p,float v){GPUWORKS_STORE(unsigned char,s,p,gpuworks_unorm8(v));}
					GPU_DEVICE void gpuworks_store_rg8(cudaSurfaceObject_t s,int2 p,float2 v){GPUWORKS_STORE(uchar2,s,p,make_uchar2(gpuworks_unorm8(v.x),gpuworks_unorm8(v.y)));}
					GPU_DEVICE void gpuworks_store_rgba8(cudaSurfaceObject_t s,int2 p,float4 v){GPUWORKS_STORE(uchar4,s,p,make_uchar4(gpuworks_unorm8(v.x),gpuworks_unorm8(v.y),gpuworks_unorm8(v.z),gpuworks_unorm8(v.w)));}

					#define GPU_IMAGE_LOAD_R8(img,p) gpuworks_load_r8((img),(p))
					#define GPU_IMAGE_LOAD_RG8(img,p) gpuworks_load_rg8((img),(p))
					#define GPU_IMAGE_LOAD_RGBA8(img,p) gpuworks_load_rgba8((img),(p))

					#if GPU_HAS_FLOAT16
						#define GPU_IMAGE_LOAD_R16F(img,p) gpuworks_load_r16f((img),(p))
						#define GPU_IMAGE_LOAD_RG16F(img,p) gpuworks_load_rg16f((img),(p))
						#define GPU_IMAGE_LOAD_RGBA16F(img,p) gpuworks_load_rgba16f((img),(p))
					#endif

					#define GPU_IMAGE_LOAD_R32F(img,p) GPUWORKS_LOAD(float,(img),(p))
					#define GPU_IMAGE_LOAD_RG32F(img,p) GPUWORKS_LOAD(float2,(img),(p))
					#define GPU_IMAGE_LOAD_RGBA32F(img,p) GPUWORKS_LOAD(float4,(img),(p))

					#define GPU_IMAGE_LOAD_R32U(img,p) GPUWORKS_LOAD(unsigned int,(img),(p))
					#define GPU_IMAGE_LOAD_RG32U(img,p) GPUWORKS_LOAD(uint2,(img),(p))

					#define GPU_IMAGE_LOAD_RGBA32U(img,p) GPUWORKS_LOAD(uint4,(img),(p))
					#define GPU_IMAGE_LOAD_R32S(img,p) GPUWORKS_LOAD(int,(img),(p))

					#define GPU_IMAGE_STORE_R8(img,p,v) gpuworks_store_r8((img),(p),(v))
					#define GPU_IMAGE_STORE_RG8(img,p,v) gpuworks_store_rg8((img),(p),(v))
					#define GPU_IMAGE_STORE_RGBA8(img,p,v) gpuworks_store_rgba8((img),(p),(v))

					#if GPU_HAS_FLOAT16
						#define GPU_IMAGE_STORE_R16F(img,p,v) gpuworks_store_r16f((img),(p),(v))
						#define GPU_IMAGE_STORE_RG16F(img,p,v) gpuworks_store_rg16f((img),(p),(v))
						#define GPU_IMAGE_STORE_RGBA16F(img,p,v) gpuworks_store_rgba16f((img),(p),(v))
					#endif

					#define GPU_IMAGE_STORE_R32F(img,p,v) GPUWORKS_STORE(float,(img),(p),(v))
					#define GPU_IMAGE_STORE_RG32F(img,p,v) GPUWORKS_STORE(float2,(img),(p),(v))
					#define GPU_IMAGE_STORE_RGBA32F(img,p,v) GPUWORKS_STORE(float4,(img),(p),(v))
					#define GPU_IMAGE_STORE_R32U(img,p,v) GPUWORKS_STORE(unsigned int,(img),(p),(v))
					#define GPU_IMAGE_STORE_RG32U(img,p,v) GPUWORKS_STORE(uint2,(img),(p),(v))
					#define GPU_IMAGE_STORE_RGBA32U(img,p,v) GPUWORKS_STORE(uint4,(img),(p),(v))
					#define GPU_IMAGE_STORE_R32S(img,p,v) GPUWORKS_STORE(int,(img),(p),(v))

					// Read-write image access uses the same surface handle and typed load/store helpers.
					#define GPU_IMAGE_RW_LOAD_FLOAT4(img,p) GPU_IMAGE_LOAD_RGBA32F((img),(p))
					#define GPU_IMAGE_RW_LOAD_UINT4(img,p) GPU_IMAGE_LOAD_RGBA32U((img),(p))
					#define GPU_IMAGE_RW_LOAD_R32S(img,p) GPU_IMAGE_LOAD_R32S((img),(p))

					#if GPU_HAS_FLOAT16
						// Half formats: raw half bits via 16-bit surface payloads. Validate CUDA array compatibility.
						GPU_DEVICE float gpuworks_load_r16f(cudaSurfaceObject_t s,int2 p){return gpuworks_fromhalfbits(GPUWORKS_LOAD(unsigned short,s,p));}
						GPU_DEVICE float2 gpuworks_load_rg16f(cudaSurfaceObject_t s,int2 p){ushort2 v=GPUWORKS_LOAD(ushort2,s,p);return make_float2(gpuworks_fromhalfbits(v.x),gpuworks_fromhalfbits(v.y));}
						GPU_DEVICE float4 gpuworks_load_rgba16f(cudaSurfaceObject_t s,int2 p){ushort4 v=GPUWORKS_LOAD(ushort4,s,p);return make_float4(gpuworks_fromhalfbits(v.x),gpuworks_fromhalfbits(v.y),gpuworks_fromhalfbits(v.z),gpuworks_fromhalfbits(v.w));}
						GPU_DEVICE void gpuworks_store_r16f(cudaSurfaceObject_t s,int2 p,float v){GPUWORKS_STORE(unsigned short,s,p,gpuworks_halfbits(v));}
						GPU_DEVICE void gpuworks_store_rg16f(cudaSurfaceObject_t s,int2 p,float2 v){GPUWORKS_STORE(ushort2,s,p,make_ushort2(gpuworks_halfbits(v.x),gpuworks_halfbits(v.y)));}
						GPU_DEVICE void gpuworks_store_rgba16f(cudaSurfaceObject_t s,int2 p,float4 v){GPUWORKS_STORE(ushort4,s,p,make_ushort4(gpuworks_halfbits(v.x),gpuworks_halfbits(v.y),gpuworks_halfbits(v.z),gpuworks_halfbits(v.w)));}
					#endif
				#endif

				#if GPU_HAS_IMAGE_SAMPLING
					// Texture object filtering/addressing/normalization configured by host at creation.
					#define GPU_TEXTURE2D(name) cudaTextureObject_t name
					#define GPU_SAMPLE2D_FLOAT4(name,uv) tex2D<float4>((name),(uv).x,(uv).y)
					#define GPU_SAMPLE2D_UINT4(name,uv) tex2D<uint4>((name),(uv).x,(uv).y)
					#define GPU_SAMPLE2D_INT4(name,uv) tex2D<int4>((name),(uv).x,(uv).y)
				#endif
			)GPUWORKS";
		}
	};
}