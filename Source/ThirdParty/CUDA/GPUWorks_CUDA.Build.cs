using UnrealBuildTool;
using System;
using System.IO;

public class GPUWorks_CUDA : ModuleRules
{
	public GPUWorks_CUDA(ReadOnlyTargetRules Target) : base(Target)
	{
		Type = ModuleType.External;

		PublicDefinitions.Add("GPUWORKS_WITH_CUDA=0");
		PublicDefinitions.Add("GPUWORKS_WITH_NVRTC=0");
		
		if (Target.Platform != UnrealTargetPlatform.Win64)
		{
            System.Console.WriteLine("GPUWorksCUDA: CUDA backend disabled. " +
									 "Currently configured only for Win64.");
			return;
		}
		
		string CudaPath = Environment.GetEnvironmentVariable("CUDA_PATH");
		if (string.IsNullOrWhiteSpace(CudaPath))
		{
            System.Console.WriteLine("GPUWorksCUDA: CUDA_PATH environment variable is not set. " +
									 "CUDA backend will not be compiled.");
			return;
		}

		CudaPath = Path.GetFullPath(CudaPath);

		string IncludePath	= Path.Combine(CudaPath, "include");
		string LibPath		= Path.Combine(CudaPath, "lib", "x64");
        string BinPath		= Path.Combine(CudaPath, "bin");

        string CudaHeader	= Path.Combine(IncludePath, "cuda.h");
		string NvrtcHeader	= Path.Combine(IncludePath, "nvrtc.h");

		string CudaLib		= Path.Combine(LibPath, "cuda.lib");
		string NvrtcLib		= Path.Combine(LibPath, "nvrtc.lib");

		if (!Directory.Exists(IncludePath))
		{
            System.Console.WriteLine($"GPUWorksCUDA: CUDA include directory not found: {IncludePath}");
			return;
		}

		if (!File.Exists(CudaHeader))
		{
            System.Console.WriteLine($"GPUWorksCUDA: cuda.h not found: {CudaHeader}");
			return;
		}

		if (!File.Exists(NvrtcHeader))
		{
            System.Console.WriteLine($"GPUWorksCUDA: nvrtc.h not found: {NvrtcHeader}");
			return;
		}

		if (!File.Exists(CudaLib))
		{
            System.Console.WriteLine($"GPUWorksCUDA: cuda.lib not found: {CudaLib}");
			return;
		}

		if (!File.Exists(NvrtcLib))
		{
            System.Console.WriteLine($"GPUWorksCUDA: nvrtc.lib not found: {NvrtcLib}");
			return;
		}

		// CUDA Toolkit is valid ----------------------------------------------
		PublicSystemIncludePaths.Add(IncludePath);

		// Driver API.
		PublicAdditionalLibraries.Add(CudaLib);

		// Runtime compiler.
		PublicAdditionalLibraries.Add(NvrtcLib);

		// Replace the default definition -----------------
		PublicDefinitions.Remove("GPUWORKS_WITH_CUDA=0");
		PublicDefinitions.Remove("GPUWORKS_WITH_NVRTC=0");
		
		PublicDefinitions.Add("GPUWORKS_WITH_CUDA=1");
		PublicDefinitions.Add("GPUWORKS_WITH_NVRTC=1");
        // ------------------------------------------------

        // Add runtime dependencies for the DLLs in the CUDA bin directory.
        if (Directory.Exists(BinPath))
        {
            string[] NvrtcDlls = Directory.GetFiles(BinPath, "nvrtc*.dll");
            foreach (string NvrtcDll in NvrtcDlls)
            {
                RuntimeDependencies.Add(NvrtcDll);
            }
        }

        System.Console.WriteLine($"GPUWorksCUDA: CUDA Toolkit detected at '{CudaPath}'.");
		// --------------------------------------------------------------------
	}
}