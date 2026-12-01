#include "GPU/GPUProgramSource.h"

#include "CoreMinimal.h"

#include <sstream>
#include <fstream>
#include <unordered_set>

namespace Gpu
{
	std::string ProgramSource::Build(Backend backend,
									 ProgramLanguage language,
									 const std::string& source,
									 bool hasImageSupport,
									 bool hasImageSampling,
									 bool hasHalfFloat)
	
	{
		// Feature flags must precede the prelude so its #if blocks work.
		// These are requested profile features, not runtime capability probes.
		const bool enableImage = hasImageSupport;
		const bool enableSampling = enableImage && hasImageSampling;
		const bool enableHalf = enableImage && hasHalfFloat;

		std::string flags;
		flags += "#define GPUWORKS_KERNEL_LANGUAGE_VERSION 1\n";
		flags += std::string("#define GPU_HAS_IMAGE_2D ") + (enableImage ? "1\n" : "0\n");
		flags += std::string("#define GPU_HAS_IMAGE_SAMPLING ") + (enableSampling ? "1\n" : "0\n");
		flags += std::string("#define GPU_HAS_FLOAT16 ") + (enableHalf ? "1\n" : "0\n");

		const std::string prelude = ProgramPrelude::Get(backend);

		std::string result;
		result.reserve(flags.size() + prelude.size() + source.size() + 64);

		result += flags;
		result += prelude;
		result += "\n#line 1 \"GPUWorksProgram\"\n";
		result += source;

		return result;
	}

	bool ProgramSource::ReadProgramRecursive(std::string& output,
											 const std::filesystem::path& file,
											 std::unordered_set<std::string>& includedFiles,
											 std::unordered_set<std::string>& activeIncludes,
											 std::string* outError)
	
	{
		// Normalize paths so different relative paths referring
		// to the same file are treated consistently.
		std::error_code errorCode;
		const std::filesystem::path normalizedPath = std::filesystem::weakly_canonical(file, errorCode);
		if (errorCode)
		{
			if (outError)
			{
				*outError = "Failed to resolve file path: " + file.string();
			}

			return false;
		}

		const std::string fileKey = normalizedPath.generic_string();

		// Detect recursive inclusion cycles.
		if (activeIncludes.contains(fileKey))
		{
			if (outError)
			{
				*outError = "Circular include detected: " + fileKey;
			}
			return false;
		}

		std::ifstream input(normalizedPath, std::ios::binary);
		if (!input.is_open())
		{
			if (outError)
			{
				*outError = "Could not open file: " + fileKey;
			}
			return false;
		}

		activeIncludes.insert(fileKey);
		includedFiles.insert(fileKey);

		// Remove this file from the active recursion stack
		// regardless of how this function exits.
		FScopeExit scopeExit{ activeIncludes, fileKey };

		std::ostringstream expanded;
		std::string line;
		size_t lineNumber = 0;
		while (std::getline(input, line))
		{
			++lineNumber;

			// Remove CR from Windows CRLF files.
			if (!line.empty() && line.back() == '\r')
			{
				line.pop_back();
			}

			const size_t first = line.find_first_not_of(" \t");
			if (first == std::string::npos)
			{
				expanded << '\n';
				continue;
			}

			constexpr std::string_view includeDirective = "#include";

			const bool bIsInclude = line.compare(first,
												 includeDirective.size(),
												 includeDirective) == 0 &&
												 (first + includeDirective.size() == line.size() ||
												 std::isspace(static_cast<unsigned char>(line[first + includeDirective.size()])));

			if (!bIsInclude)
			{
				expanded << line << '\n';
				continue;
			}

			// Only quoted local includes are supported.
			const size_t quoteStart = line.find('"', first + includeDirective.size());
			const size_t quoteEnd = quoteStart == std::string::npos ? std::string::npos :
																		line.find('"', quoteStart + 1);

			if (quoteStart == std::string::npos ||
				quoteEnd == std::string::npos ||
				quoteEnd == quoteStart + 1)
			{
				if (outError)
				{
					*outError = "Invalid #include directive in " +
								fileKey +
								":" + 
								std::to_string(lineNumber);
				}
				return false;
			}

			const std::filesystem::path includePath = normalizedPath.parent_path() / line.substr(quoteStart + 1, quoteEnd - quoteStart - 1);

			std::string includeContent;
			if (!ReadProgramRecursive(includeContent,
										includePath,
										includedFiles,
										activeIncludes,
										outError))
			{
				return false;
			}

			// Insert expanded include content exactly here.
			expanded << includeContent;

			// Ensure subsequent source begins on a new line.
			if (!includeContent.empty() &&
				includeContent.back() != '\n')
			{
				expanded << '\n';
			}
		}

		if (input.bad())
		{
			if (outError)
			{
				*outError = "Error reading file: " + fileKey;
			}
			return false;
		}

		output = expanded.str();
		return true;
	}

	bool ProgramSource::ReadProgram(std::string& output,
									const std::filesystem::path& file,
									std::string* outError)
	{
		output.clear();

		if (outError)
		{
			outError->clear();
		}

		std::unordered_set<std::string> activeIncludes;
		std::unordered_set<std::string> includedFiles;
		const bool success = ReadProgramRecursive(output,
												  file,
												  includedFiles,
												  activeIncludes,
												  outError);

		if (!success)
		{
			output.clear();
			if (!outError)
			{
				UE_LOG(LogTemp,
					   Error,
					   TEXT("Failed to read GPU program: %s"),
					   *FString(file.string().c_str()));
			}
		}
		return success;
	}
}