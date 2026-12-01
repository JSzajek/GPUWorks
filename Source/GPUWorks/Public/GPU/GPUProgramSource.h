#pragma once

#include "GPUTypes.h"
#include "GPUProgramPrelude.h"

#include <string>
#include <unordered_set>
#include <filesystem>

namespace Gpu
{
	class ProgramSource
	{
	public:
		static std::string Build(Gpu::Backend backend,
								 Gpu::ProgramLanguage language,
								 const std::string& source,
								 bool hasImageSupport = true,
								 bool hasImageSampling = true,
								 bool hasHalfFloat = true);

		inline static bool LoadFile(const std::filesystem::path& filepath,
									std::string& outSource,
									std::string* outError)
		{
			return ReadProgram(outSource,
							   filepath,
							   outError);
		}
	private:
		struct FScopeExit
		{
		public:
			~FScopeExit()
			{
				mSet.erase(mKey);
			}
		public:
			std::unordered_set<std::string>& mSet;
			std::string mKey;
		};
	private:
		static bool ReadProgramRecursive(std::string& output,
										 const std::filesystem::path& file,
										 std::unordered_set<std::string>& includedFiles,
										 std::unordered_set<std::string>& activeIncludes,
										 std::string* outError);

		static bool ReadProgram(std::string& output,
								const std::filesystem::path& file,
								std::string* outError = nullptr);
	};
}