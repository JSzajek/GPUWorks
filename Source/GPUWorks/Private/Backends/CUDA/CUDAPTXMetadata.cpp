#include "Backends/CUDA/CUDAPTXMetadata.h"

#if GPUWORKS_WITH_CUDA

#include <algorithm>
#include <cctype>
#include <limits>
#include <stdexcept>
#include <string_view>

namespace Gpu::CUDA
{
	namespace
	{
		struct Token
		{
			std::string Text;
		};
		
		std::vector<Token>Tokenize(std::string_view S)
		{
			std::vector < Token > T;
			for (size_t i = 0; i < S.size();)
			{
				if (std::isspace(static_cast <unsigned char>(S[i])))
				{
					++i;
					continue;
				}

				if (i + 1 < S.size() && S[i] == '/' && S[i + 1] == '/')
				{
					i += 2;
					while (i < S.size() && S[i] != '\n') ++i;
					continue;
				}

				if (i + 1 < S.size() && S[i] == '/' && S[i + 1] == '*')
				{
					i += 2;
					while (i + 1 < S.size() && !(S[i] == '*' && S[i + 1] == '/')) ++i;
					i = std::min(S.size(), i + 2);
					continue;
				}

				if (S[i] == '"')
				{
					size_t j = ++i;
					while (i < S.size())
					{
						if (S[i] == '\\' && i + 1 < S.size())
						{
							i += 2;
							continue;
						}

						if (S[i++] == '"')
						{
							break;
						}
					}

					T.push_back(
					{
						std::string(S.substr(j, i - j - 1))
					});
					
					continue;
				}

				if (std::isalnum(static_cast <unsigned char> (S[i])) || S[i] == '_' || S[i] == '.' || S[i] == '$')
				{
					size_t j = i++;
					while (i < S.size() &&
						   (std::isalnum(static_cast <unsigned char>(S[i])) || S[i] == '_' || S[i] == '.' || S[i] == '$'))
					{
						++i;
					}
					T.push_back(
					{
						std::string(S.substr(j, i - j))
					});

					continue;
				}

				T.push_back(
				{
					std::string(1, S[i++])
				});
			}
			return T;
		}

		bool ParseUnsigned(const std::string& S,
						   size_t& Out)
		{
			try
			{
				size_t Pos = 0;
				unsigned long long V = std::stoull(S, &Pos, 0);
				if (Pos != S.size() || V > std::numeric_limits < size_t > ::max())
				{
					return false;
				}

				Out = static_cast <size_t> (V);

				return true;
			}
			catch (...)
			{
				return false;
			}
		}

		bool ParseParam(const std::vector < Token >& T,
						size_t Begin,
						size_t End,
						CUDAKernelParameterInfo& P,
						std::string& Err)
		{
			size_t i = Begin;
			if (i == End || T[i++].Text != ".param") {
				Err = "Expected .param";
				return false;
			}
			size_t Align = 1;
			if (i < End && T[i].Text == ".align") {
				++i;
				if (i == End || !ParseUnsigned(T[i++].Text, Align) || Align == 0 || (Align & (Align - 1))) {
					Err = "Invalid .align";
					return false;
				}
			}
			if (i == End) {
				Err = "Missing PTX parameter type";
				return false;
			}
			const std::string Type = T[i++].Text;
			size_t ScalarSize = 0;
			if (Type == ".u8" || Type == ".s8" || Type == ".b8") ScalarSize = 1;
			else if (Type == ".u16" || Type == ".s16" || Type == ".b16" || Type == ".f16") ScalarSize = 2;
			else if (Type == ".u32" || Type == ".s32" || Type == ".b32" || Type == ".f32") ScalarSize = 4;
			else if (Type == ".u64" || Type == ".s64" || Type == ".b64" || Type == ".f64") ScalarSize = 8;
			else {
				Err = "Unsupported PTX parameter type: " + Type;
				return false;
			}
			if (i == End) {
				Err = "Missing parameter name";
				return false;
			}
			++i; // name, not needed for ABI validation
			size_t Count = 1;
			if (i < End && T[i].Text == "[") {
				++i;
				if (i == End || !ParseUnsigned(T[i++].Text, Count) || Count == 0 || i == End || T[i++].Text != "]") {
					Err = "Invalid parameter array";
					return false;
				}
			}
			if (i != End || Count > std::numeric_limits < size_t > ::max() / ScalarSize) {
				Err = "Invalid parameter suffix/size";
				return false;
			}
			P.SizeBytes = Count * ScalarSize;
			P.AlignmentBytes = Align;
			return true;
		}
	}

	bool ParsePTXKernelMetadata(const std::string& PTX,
								KernelMetadataMap& Out,
								std::string* Error)
	{
		Out.clear();
		auto T = Tokenize(PTX);
		size_t EntryCount = 0;
		for (size_t i = 0; i < T.size(); ++i) {
			if (T[i].Text != ".entry") continue;
			++EntryCount;
			if (i + 2 >= T.size() || T[i + 2].Text != "(") {
				if (Error) *Error = "Malformed .entry declaration";
				return false;
			}
			CUDAKernelInfo Info;
			Info.Name = T[i + 1].Text;
			size_t j = i + 3;
			while (j < T.size() && T[j].Text != ")") {
				const size_t Begin = j;
				while (j < T.size() && T[j].Text != "," && T[j].Text != ")") ++j;
				CUDAKernelParameterInfo P;
				P.Index = static_cast <uint32_t>(Info.Parameters.size());
				std::string Err;
				if (!ParseParam(T, Begin, j, P, Err)) {
					if (Error) *Error = Info.Name + ": " + Err;
					Out.clear();
					return false;
				}
				Info.Parameters.push_back(P);
				if (j < T.size() && T[j].Text == ",") ++j;
			}
			if (j == T.size()) {
				if (Error) *Error = "Unterminated .entry parameter list";
				Out.clear();
				return false;
			}
			if (!Out.emplace(Info.Name, std::move(Info)).second) {
				if (Error) *Error = "Duplicate .entry";
				Out.clear();
				return false;
			}
			i = j;
		}
		if (EntryCount == 0) {
			if (Error) *Error = "No .entry declarations found";
			return false;
		}
		return true;
	}
}

#endif