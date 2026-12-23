#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace Tomt
{
enum class ShaderStage { Vertex, Fragment };

struct ShaderTranslationOptions
{
	unsigned centroidMask = 0;
	unsigned shadowSamplers = 0;
	unsigned firstBone = 0;
	unsigned endBone = 0;
	bool srgbWrite = false;
};

struct TranslatedShader
{
	std::string source;
	std::array<uint8_t, 16> attributes{};
	unsigned attributeCount = 0;
	unsigned constantCount = 0;
	unsigned boneCount = 0;
	unsigned samplerMask = 0;
	unsigned samplerTypes = 0;
	unsigned colorMask = 0;
};

// DXSO shader model 2 and 3. The word count includes the version and END tokens.
bool TranslateDXSOToMetal( const uint32_t *words, size_t count, ShaderStage stage,
	const ShaderTranslationOptions &options, TranslatedShader &shader, std::string &error );
}
