#include "tomt/dxasm2mt.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <vector>

namespace Tomt
{
namespace
{
// D3D9 shader instruction and register encodings.
enum Opcode
{
	Nop, Mov, Add, Sub, Mad, Mul, Rcp, Rsq, Dp3, Dp4, Min, Max, Slt, Sge, Exp, Log,
	Lit, Dst, Lrp, Frc, M4x4, M4x3, M3x4, M3x3, M3x2, Call, CallNz, Loop, Ret,
	EndLoop, Label, Dcl, Pow, Crs, Sgn, Abs, Nrm, SinCos, Rep, EndRep, If, IfC,
	Else, EndIf, Break, BreakC, MovA, DefB, DefI,
	TexKill = 65, Tex, Def = 81, Cmp = 88, Dp2Add = 90, Dsx, Dsy, TexLdd,
	SetP, TexLdl, BreakP, Comment = 0xfffe, End = 0xffff
};
enum Register
{
	Temp, Input, Const, AddressOrTexture, RasterOut, AttributeOut, TextureOut,
	IntConst, ColorOut, DepthOut, Sampler, BoolConst = 14, LoopRegister,
	HalfTemp, Misc, Predicate = 19
};

static inline unsigned Type( uint32_t token ) { return ( ( token >> 28 ) & 7 ) | ( ( token >> 8 ) & 24 ); }
static inline unsigned Index( uint32_t token ) { return token & 0x7ff; }

struct Instruction
{
	uint32_t token;
	const uint32_t *args;
	unsigned count;
	size_t offset;
};

struct FieldEntry
{
	std::string name;
	const char *type;
	std::string attribute;
};

struct FloatDef
{
	unsigned index;
	uint32_t bits[4];
};

static inline void AppendHexU32( std::string &out, uint32_t v )
{
	static constexpr char kHex[] = "0123456789abcdef";
	char buf[10];
	int pos = 0;
	if ( v == 0 )
	{
		buf[pos++] = '0';
	}
	else
	{
		char rev[8];
		int n = 0;
		while ( v )
		{
			rev[n++] = kHex[v & 0xfu];
			v >>= 4;
		}
		while ( n > 0 )
			buf[pos++] = rev[--n];
	}
	buf[pos++] = 'u';
	out.append( buf, pos );
}

static inline void AppendUInt( std::string &out, unsigned v )
{
	char buf[16];
	int n = 0;
	if ( v == 0 )
	{
		buf[n++] = '0';
	}
	else
	{
		char rev[16];
		int r = 0;
		while ( v )
		{
			rev[r++] = char( '0' + ( v % 10 ) );
			v /= 10;
		}
		while ( r > 0 )
			buf[n++] = rev[--r];
	}
	out.append( buf, n );
}

static inline void AppendInt( std::string &out, int32_t v )
{
	char buf[16];
	const int n = std::snprintf( buf, sizeof( buf ), "%d", v );
	if ( n > 0 )
		out.append( buf, static_cast<size_t>( n ) );
}

static inline void AppendFloatBits( std::string &out, uint32_t bits )
{
	out.append( "as_type<float>(0x", 17 );
	AppendHexU32( out, bits );
	out.push_back( ')' );
}

static inline void AppendFloat4Bits( std::string &out, const uint32_t bits[4] )
{
	out.append( "float4(", 7 );
	AppendFloatBits( out, bits[0] );
	out.append( ", ", 2 );
	AppendFloatBits( out, bits[1] );
	out.append( ", ", 2 );
	AppendFloatBits( out, bits[2] );
	out.append( ", ", 2 );
	AppendFloatBits( out, bits[3] );
	out.push_back( ')' );
}

static inline std::string CallMSL( const char *name, const std::string &value )
{
	std::string out;
	const size_t nameLen = std::strlen( name );
	out.reserve( nameLen + value.size() + 2 );
	out.append( name, nameLen );
	out.push_back( '(' );
	out.append( value );
	out.push_back( ')' );
	return out;
}

static void SetField( std::vector<FieldEntry> &fields, const std::string &name, const char *type, std::string attribute )
{
	for ( auto &f : fields )
	{
		if ( f.name == name )
		{
			f.type = type;
			f.attribute = std::move( attribute );
			return;
		}
	}
	fields.push_back( FieldEntry{ name, type, std::move( attribute ) } );
}

static bool HasField( const std::vector<FieldEntry> &fields, const char *name )
{
	for ( const auto &f : fields )
	{
		if ( f.name == name )
			return true;
	}
	return false;
}

class Emitter
{
public:
	Emitter( ShaderStage stage, const ShaderTranslationOptions &options, TranslatedShader &result, std::string &error )
		: vertex( stage == ShaderStage::Vertex ), options( options ), result( result ), error( error )
	{
		body.reserve( 4096 );
		stageIn.reserve( 12 );
		stageOut.reserve( 12 );
		parameters.reserve( 16 );
		floatDefs.reserve( 16 );
		blocks.reserve( 8 );
	}

	bool Translate( const uint32_t *words, size_t size );

private:
	bool Declare( const Instruction &ins );
	bool Emit( const Instruction &ins );
	bool Read( const uint32_t *&args, const uint32_t *end, std::string &out );
	bool RegisterName( uint32_t word, const char *relative, bool write, std::string &out );
	bool Varying( unsigned usage, unsigned index, bool write, bool centroid, std::string &out );
	static bool Compare( unsigned control, const std::string &a, const std::string &b, std::string &out );
	const FloatDef *FindFloatDef( unsigned index ) const;
	void WriteSource();

	const bool vertex;
	const ShaderTranslationOptions options;
	TranslatedShader &result;
	std::string &error;
	unsigned major = 0;

	// Fixed-size declaration tables (zero heap allocations).
	uint32_t inputs[24]{};
	uint32_t inputMask = 0;
	uint32_t outputs[16]{};
	uint16_t outputMask = 0;
	uint8_t samplers[16]{};
	uint16_t samplerDeclMask = 0;

	int32_t intDefs[16][4]{};
	uint16_t intDefMask = 0;
	uint8_t boolDefs[16]{};
	uint16_t boolDefMask = 0;
	std::vector<FloatDef> floatDefs;

	std::vector<FieldEntry> stageIn;
	std::vector<FieldEntry> stageOut;
	std::vector<FieldEntry> parameters;

	std::string body;
	std::string scratchA, scratchB, scratchC, scratchDst, scratchExpr;
	std::vector<unsigned> blocks;
	unsigned tempMask = 0;
	unsigned halfTempMask = 0;
	unsigned loopId = 0;
	bool address = false, scalarRegisters = false, frontFacing = false, relativeConstants = false;
};

const FloatDef *Emitter::FindFloatDef( unsigned index ) const
{
	for ( const auto &d : floatDefs )
	{
		if ( d.index == index )
			return &d;
	}
	return nullptr;
}

bool Emitter::Varying( unsigned usage, unsigned index, bool write, bool centroid, std::string &out )
{
	std::string name;
	std::string attr;
	const char *type = "float4";
	switch ( usage )
	{
	case 0: // POSITION
		if ( !write ) return false;
		name = "position";
		attr = "position";
		break;
	case 5: // TEXCOORD
		name.reserve( 6 );
		name.append( "oT", 2 );
		AppendUInt( name, index );
		attr.reserve( 28 );
		attr.append( "user(", 5 );
		attr.append( name );
		attr.push_back( ')' );
		if ( !write && ( centroid || ( options.centroidMask & ( 1u << index ) ) ) )
			attr.append( ", centroid_perspective", 22 );
		break;
	case 10: // COLOR
		name.reserve( 10 );
		name.append( "diffuse", 7 );
		AppendUInt( name, index );
		attr.reserve( 18 );
		attr.append( "user(", 5 );
		attr.append( name );
		attr.push_back( ')' );
		break;
	case 11: // FOG
		name = "fog";
		attr = "user(fog)";
		type = "float";
		break;
	case 4: // PSIZE
		if ( !write ) return false;
		name = "pointSize";
		attr = "point_size";
		type = "float";
		break;
	default:
		return false;
	}
	out.clear();
	out.reserve( 8 + name.size() );
	out.append( write ? "output." : "input.", write ? 7 : 6 );
	out.append( name );
	SetField( write ? stageOut : stageIn, name, type, std::move( attr ) );
	return true;
}

bool Emitter::RegisterName( uint32_t token, const char *relative, bool write, std::string &out )
{
	const unsigned index = Index( token );
	const unsigned regType = Type( token );
	const bool hasRel = ( relative && relative[0] != '\0' );
	if ( hasRel && regType != Const )
		return false;

	out.clear();
	switch ( regType )
	{
	case Temp:
	case HalfTemp:
		if ( index >= 32 ) return false;
		( regType == Temp ? tempMask : halfTempMask ) |= 1u << index;
		out.push_back( regType == Temp ? 'r' : 'h' );
		AppendUInt( out, index );
		return true;
	case Input:
		if ( write || index >= 16 ) return false;
		if ( vertex )
		{
			if ( !( inputMask & ( 1u << index ) ) ) return false;
			std::string name;
			name.push_back( 'v' );
			AppendUInt( name, index );
			std::string attr;
			attr.append( "attribute(", 10 );
			AppendUInt( attr, index );
			attr.push_back( ')' );
			out.append( "input.", 6 );
			out.append( name );
			SetField( stageIn, name, "float4", std::move( attr ) );
			return true;
		}
		if ( major >= 3 )
		{
			if ( !( inputMask & ( 1u << index ) ) ) return false;
			const uint32_t d = inputs[index];
			return Varying( d & 15, ( d >> 16 ) & 15, false, ( d >> 31 ) != 0, out );
		}
		return Varying( 10, index, false, false, out );
	case Const:
	{
		if ( write || index >= ( vertex ? 256u : 224u ) ) return false;
		if ( !hasRel )
		{
			if ( const FloatDef *def = FindFloatDef( index ) )
			{
				AppendFloat4Bits( out, def->bits );
				return true;
			}
		}
		if ( hasRel )
		{
			relativeConstants = true;
			result.constantCount = std::max( result.constantCount, vertex ? 256u : 224u );
			const bool split = vertex && options.endBone > options.firstBone;
			if ( split )
				result.boneCount = options.endBone - options.firstBone;
			out.append( "readConstant(", 13 );
			out.append( vertex ? "vc" : "pc", 2 );
			out.append( split ? ", vcbones, " : ", ", split ? 11 : 2 );
			AppendUInt( out, index );
			out.append( relative );
			out.push_back( ')' );
			return true;
		}
		const bool bone = vertex && index >= options.firstBone && index < options.endBone;
		const unsigned slot = bone ? index - options.firstBone : index;
		auto &count = bone ? result.boneCount : result.constantCount;
		count = std::max( count, slot + 1 );
		if ( bone )
			out.append( "vcbones[", 8 );
		else
			out.append( vertex ? "vc[" : "pc[", 3 );
		AppendUInt( out, slot );
		out.push_back( ']' );
		return true;
	}
	case AddressOrTexture:
		if ( vertex && !index )
		{
			address = true;
			out.assign( "a0", 2 );
			return true;
		}
		if ( !vertex && !write && index < 8 )
		{
			const bool hasInput = ( inputMask & ( 1u << ( 16 + index ) ) ) != 0;
			return Varying( 5, index, false, hasInput && ( inputs[16 + index] >> 31 ) != 0, out );
		}
		return false;
	case RasterOut:
		return vertex && index < 3 && Varying( index == 0 ? 0 : index == 1 ? 11 : 4, 0, true, false, out );
	case AttributeOut:
		return vertex && index < 2 && Varying( 10, index, true, false, out );
	case TextureOut:
		if ( !vertex ) return false;
		if ( major < 3 && index < 8 ) return Varying( 5, index, true, false, out );
		if ( index >= 16 || !( outputMask & ( 1u << index ) ) ) return false;
		return Varying( outputs[index] & 15, ( outputs[index] >> 16 ) & 15, true, false, out );
	case ColorOut:
	{
		if ( vertex || index >= 4 ) return false;
		result.colorMask |= 1u << index;
		std::string name;
		name.append( "color", 5 );
		AppendUInt( name, index );
		std::string attr;
		attr.append( "color(", 6 );
		AppendUInt( attr, index );
		attr.push_back( ')' );
		out.append( "output.", 7 );
		out.append( name );
		SetField( stageOut, name, "float4", std::move( attr ) );
		return true;
	}
	case DepthOut:
		if ( vertex || index ) return false;
		SetField( stageOut, "depth", "float", "depth(any)" );
		out.assign( "output.depth", 12 );
		return true;
	case IntConst:
		if ( write || index >= 16 ) return false;
		if ( intDefMask & ( 1u << index ) )
		{
			out.append( "int4(", 5 );
			AppendInt( out, intDefs[index][0] );
			out.append( ", ", 2 );
			AppendInt( out, intDefs[index][1] );
			out.append( ", ", 2 );
			AppendInt( out, intDefs[index][2] );
			out.append( ", ", 2 );
			AppendInt( out, intDefs[index][3] );
			out.push_back( ')' );
			return true;
		}
		scalarRegisters = true;
		out.append( "scalars.i[", 10 );
		AppendUInt( out, index );
		out.push_back( ']' );
		return true;
	case BoolConst:
		if ( write || index >= 16 ) return false;
		if ( boolDefMask & ( 1u << index ) )
		{
			out.push_back( boolDefs[index] ? '1' : '0' );
			return true;
		}
		scalarRegisters = true;
		out.append( "scalars.b[", 10 );
		AppendUInt( out, index );
		out.push_back( ']' );
		return true;
	case Misc:
		if ( vertex || write ) return false;
		if ( index == 0 )
		{
			SetField( stageIn, "position", "float4", "position" );
			out.assign( "input.position", 14 );
			return true;
		}
		if ( index == 1 )
		{
			frontFacing = true;
			out.assign( "(frontFacing ? 1.f : -1.f)", 26 );
			return true;
		}
		return false;
	default:
		return false;
	}
}

bool Emitter::Read( const uint32_t *&args, const uint32_t *end, std::string &out )
{
	if ( args == end || !( *args & 0x80000000u ) ) return false;
	const uint32_t word = *args++;
	char relBuf[16];
	relBuf[0] = '\0';
	if ( word & 0x2000 )
	{
		if ( args == end || Type( *args ) != AddressOrTexture || Index( *args ) || !vertex )
			return false;
		const char comp = "xyzw"[( *args++ >> 16 ) & 3];
		std::memcpy( relBuf, " + a0.", 6 );
		relBuf[6] = comp;
		relBuf[7] = '\0';
		address = true;
	}

	std::string name;
	name.reserve( 32 );
	if ( !RegisterName( word, relBuf, false, name ) )
		return false;

	char swz[4];
	swz[0] = "xyzw"[( word >> 16 ) & 3];
	swz[1] = "xyzw"[( word >> 18 ) & 3];
	swz[2] = "xyzw"[( word >> 20 ) & 3];
	swz[3] = "xyzw"[( word >> 22 ) & 3];

	std::string value;
	value.reserve( name.size() + 16 );
	if ( Type( word ) == HalfTemp )
	{
		value.push_back( '(' );
		value.append( name );
		value.append( ").", 2 );
	}
	else
	{
		value.append( "(float4(", 8 );
		value.append( name );
		value.append( ")).", 3 );
	}
	value.append( swz, 4 );

	out.clear();
	switch ( ( word >> 24 ) & 15 )
	{
	case 0: out = std::move( value ); return true;
	case 1: out.append( "(-", 2 ); out.append( value ); out.push_back( ')' ); return true;
	case 2: out.push_back( '(' ); out.append( value ); out.append( " - 0.5f)", 8 ); return true;
	case 3: out.append( "(0.5f - ", 8 ); out.append( value ); out.push_back( ')' ); return true;
	case 4: out.append( "(2.f * ", 7 ); out.append( value ); out.append( " - 1.f)", 7 ); return true;
	case 5: out.append( "(1.f - 2.f * ", 13 ); out.append( value ); out.push_back( ')' ); return true;
	case 6: out.append( "(1.f - ", 7 ); out.append( value ); out.push_back( ')' ); return true;
	case 7: out.append( "(2.f * ", 7 ); out.append( value ); out.push_back( ')' ); return true;
	case 8: out.append( "(-2.f * ", 8 ); out.append( value ); out.push_back( ')' ); return true;
	case 9: out.push_back( '(' ); out.append( value ); out.append( " / ", 3 ); out.append( value ); out.append( ".z)", 3 ); return true;
	case 10: out.push_back( '(' ); out.append( value ); out.append( " / ", 3 ); out.append( value ); out.append( ".w)", 3 ); return true;
	case 11: out.append( "abs(", 4 ); out.append( value ); out.push_back( ')' ); return true;
	case 12: out.append( "(-abs(", 6 ); out.append( value ); out.append( "))", 2 ); return true;
	case 13:
		out.append( "select(float4(0.f), float4(1.f), ", 33 );
		out.append( value );
		out.append( " == float4(0.f))", 16 );
		return true;
	default:
		return false;
	}
}

bool Emitter::Declare( const Instruction &ins )
{
	const auto *p = ins.args;
	switch ( ins.token & 0xffff )
	{
	case Dcl:
		if ( ins.count != 2 ) return false;
		if ( Type( p[1] ) == Sampler )
		{
			const unsigned dim = ( p[0] >> 27 ) & 15;
			const unsigned idx = Index( p[1] );
			if ( idx >= 16 || dim < 2 || dim > 4 ) return false;
			samplers[idx] = static_cast<uint8_t>( dim );
			samplerDeclMask |= uint16_t( 1u << idx );
		}
		else if ( Type( p[1] ) == Input )
		{
			const unsigned index = Index( p[1] );
			if ( index >= result.attributes.size() ) return false;
			// Bit 31 is the parameter marker in the declaration token.
			inputs[index] = ( p[0] & 0x7fffffffu ) | ( ( p[1] & 0x00400000u ) ? 0x80000000u : 0u );
			inputMask |= 1u << index;
			if ( vertex )
			{
				result.attributes[index] = uint8_t( ( ( p[0] & 15 ) << 4 ) | ( ( p[0] >> 16 ) & 15 ) );
				result.attributeCount = std::max( result.attributeCount, index + 1 );
			}
		}
		else if ( !vertex && Type( p[1] ) == AddressOrTexture && Index( p[1] ) < 8 )
		{
			const unsigned slot = 16 + Index( p[1] );
			inputs[slot] = ( p[1] & 0x00400000u ) ? 0x80000000u : 0u;
			inputMask |= 1u << slot;
		}
		else if ( vertex && Type( p[1] ) == TextureOut )
		{
			const unsigned idx = Index( p[1] );
			if ( idx >= 16 ) return false;
			outputs[idx] = p[0];
			outputMask |= uint16_t( 1u << idx );
		}
		else if ( Type( p[1] ) != Misc )
		{
			return false;
		}
		break;
	case Def:
		if ( ins.count != 5 ) return false;
		{
			const unsigned idx = Index( p[0] );
			FloatDef def{ idx, { p[1], p[2], p[3], p[4] } };
			bool replaced = false;
			for ( auto &existing : floatDefs )
			{
				if ( existing.index == idx )
				{
					existing = def;
					replaced = true;
					break;
				}
			}
			if ( !replaced )
				floatDefs.push_back( def );
		}
		break;
	case DefI:
		if ( ins.count != 5 ) return false;
		{
			const unsigned idx = Index( p[0] );
			if ( idx >= 16 ) return false;
			intDefs[idx][0] = int32_t( p[1] );
			intDefs[idx][1] = int32_t( p[2] );
			intDefs[idx][2] = int32_t( p[3] );
			intDefs[idx][3] = int32_t( p[4] );
			intDefMask |= uint16_t( 1u << idx );
		}
		break;
	case DefB:
		if ( ins.count != 2 ) return false;
		{
			const unsigned idx = Index( p[0] );
			if ( idx >= 16 ) return false;
			boolDefs[idx] = p[1] ? 1 : 0;
			boolDefMask |= uint16_t( 1u << idx );
		}
		break;
	}
	return true;
}

bool Emitter::Compare( unsigned control, const std::string &a, const std::string &b, std::string &out )
{
	static constexpr const char *kOperators[] = { nullptr, " > ", " == ", " >= ", " < ", " != ", " <= " };
	if ( control >= sizeof( kOperators ) / sizeof( *kOperators ) || !kOperators[control] )
		return false;
	out.clear();
	out.push_back( '(' );
	out.append( a );
	out.append( ".x", 2 );
	out.append( kOperators[control] );
	out.append( b );
	out.append( ".x)", 3 );
	return true;
}

bool Emitter::Emit( const Instruction &ins )
{
	const unsigned op = ins.token & 0xffff;
	const unsigned control = ( ins.token >> 16 ) & 7;
	const auto *p = ins.args;
	const auto *end = p + ins.count;
	if ( ins.token & 0x10000000u ) return false; // predicated instruction
	if ( op == Dcl || op == Def || op == DefI || op == DefB || op == Nop ) return true;

	if ( op == Rep || op == If || op == IfC || op == BreakC )
	{
		if ( !Read( p, end, scratchA ) ) return false;
		if ( op == Rep )
		{
			if ( p != end ) return false;
			const unsigned id = loopId++;
			body.append( "for (int repeat", 15 );
			AppendUInt( body, id );
			body.append( " = 0; repeat", 12 );
			AppendUInt( body, id );
			body.append( " < int(", 7 );
			body.append( scratchA );
			body.append( ".x); ++repeat", 13 );
			AppendUInt( body, id );
			body.append( ") {\n", 4 );
			blocks.push_back( Rep );
		}
		else
		{
			std::string condition;
			if ( op == If )
			{
				condition.append( scratchA );
				condition.append( ".x != 0.f", 9 );
			}
			else
			{
				if ( !Read( p, end, scratchB ) || !Compare( control, scratchA, scratchB, condition ) )
					return false;
			}
			if ( p != end ) return false;
			if ( op == BreakC )
			{
				if ( std::find( blocks.begin(), blocks.end(), Rep ) == blocks.end() ) return false;
				body.append( "if (", 4 );
				body.append( condition );
				body.append( ") break;\n", 9 );
			}
			else
			{
				body.append( "if (", 4 );
				body.append( condition );
				body.append( ") {\n", 4 );
				blocks.push_back( If );
			}
		}
		return true;
	}
	if ( op == Else || op == EndIf || op == EndRep )
	{
		if ( p != end || blocks.empty() ) return false;
		if ( op == Else )
		{
			if ( blocks.back() != If ) return false;
			blocks.back() = Else;
			body.append( "} else {\n", 9 );
		}
		else
		{
			if ( op == EndRep ? blocks.back() != Rep : blocks.back() != If && blocks.back() != Else ) return false;
			blocks.pop_back();
			body.append( "}\n", 2 );
		}
		return true;
	}
	if ( op == Break )
	{
		if ( p != end || std::find( blocks.begin(), blocks.end(), Rep ) == blocks.end() ) return false;
		body.append( "break;\n", 7 );
		return true;
	}

	if ( p == end || !( *p & 0x80000000u ) ) return false;
	const uint32_t destWord = *p++;
	if ( destWord & 0x2000 ) return false;
	if ( op == TexKill )
	{
		if ( vertex || p != end ) return false;
		if ( !RegisterName( destWord, nullptr, false, scratchDst ) ) return false;
		body.append( "if (any((", 9 );
		body.append( scratchDst );
		body.append( ").xyz < float3(0.f))) discard_fragment();\n", 42 );
		return true;
	}

	if ( !RegisterName( destWord, nullptr, true, scratchDst ) ) return false;
	if ( !Read( p, end, scratchA ) ) return false;

	scratchExpr.clear();
	if ( op == Tex || op == TexLdl || op == TexLdd )
	{
		if ( p == end || Type( *p ) != Sampler ) return false;
		const unsigned sampler = Index( *p++ );
		if ( sampler >= 16 || !( samplerDeclMask & ( 1u << sampler ) ) ) return false;
		const unsigned dim = samplers[sampler];
		const bool shadow = ( options.shadowSamplers & ( 1u << sampler ) ) != 0;
		if ( shadow && dim != 2 ) return false;
		result.samplerMask |= 1u << sampler;
		result.samplerTypes |= ( dim - 2 ) << ( sampler * 2 );

		std::string tex;
		tex.append( "tex", 3 );
		AppendUInt( tex, sampler );
		std::string state;
		state.append( "samp", 4 );
		AppendUInt( state, sampler );
		std::string texAttr;
		texAttr.append( "texture(", 8 );
		AppendUInt( texAttr, sampler );
		texAttr.push_back( ')' );
		std::string sampAttr;
		sampAttr.append( "sampler(", 8 );
		AppendUInt( sampAttr, sampler );
		sampAttr.push_back( ')' );

		SetField( parameters, tex,
			shadow ? "depth2d<float>" : dim == 2 ? "texture2d<float>" : dim == 3 ? "texturecube<float>" : "texture3d<float>",
			std::move( texAttr ) );
		SetField( parameters, state, "sampler", std::move( sampAttr ) );

		std::string coord;
		if ( control == 1 && !shadow )
		{
			coord.push_back( '(' );
			coord.append( scratchA );
			coord.append( dim == 2 ? ".xy" : ".xyz" );
			coord.append( " / ", 3 );
			coord.append( scratchA );
			coord.append( ".w)", 3 );
		}
		else
		{
			coord.append( scratchA );
			coord.append( dim == 2 ? ".xy" : ".xyz" );
		}

		if ( shadow )
		{
			if ( op != Tex || vertex ) return false;
			scratchExpr.append( "float4(", 7 );
			scratchExpr.append( tex );
			scratchExpr.append( ".sample_compare(", 16 );
			scratchExpr.append( state );
			scratchExpr.append( ", ", 2 );
			scratchExpr.append( coord );
			scratchExpr.append( ", ", 2 );
			scratchExpr.append( scratchA );
			scratchExpr.append( ".z))", 4 );
		}
		else
		{
			scratchExpr.append( tex );
			scratchExpr.append( ".sample(", 8 );
			scratchExpr.append( state );
			scratchExpr.append( ", ", 2 );
			scratchExpr.append( coord );
			if ( op == TexLdl )
			{
				scratchExpr.append( ", level(", 8 );
				scratchExpr.append( scratchA );
				scratchExpr.append( ".w)", 3 );
			}
			else if ( op == TexLdd )
			{
				if ( vertex || dim == 3 ) return false;
				if ( !Read( p, end, scratchB ) || !Read( p, end, scratchC ) ) return false;
				const char *swz = dim == 2 ? ".xy" : ".xyz";
				scratchExpr.append( dim == 2 ? ", gradient2d(" : ", gradient3d(" );
				scratchExpr.append( scratchB );
				scratchExpr.append( swz );
				scratchExpr.append( ", ", 2 );
				scratchExpr.append( scratchC );
				scratchExpr.append( swz );
				scratchExpr.push_back( ')' );
			}
			else if ( vertex )
			{
				scratchExpr.append( ", level(0.f)", 12 );
			}
			else if ( control == 2 )
			{
				scratchExpr.append( ", bias(", 7 );
				scratchExpr.append( scratchA );
				scratchExpr.append( ".w)", 3 );
			}
			scratchExpr.push_back( ')' );
		}
	}
	else
	{
		const bool hasB = ( p < end ) && Read( p, end, scratchB );
		if ( p < end && !hasB ) return false;
		const bool hasC = ( p < end ) && Read( p, end, scratchC );
		if ( p < end && !hasC ) return false;

		switch ( op )
		{
		case Mov:
			scratchExpr = scratchA;
			break;
		case MovA:
			scratchExpr.append( "int4(rint(", 10 );
			scratchExpr.append( scratchA );
			scratchExpr.append( "))", 2 );
			break;
		case Add:
			if ( !hasB ) return false;
			scratchExpr.append( scratchA );
			scratchExpr.append( " + ", 3 );
			scratchExpr.append( scratchB );
			break;
		case Sub:
			if ( !hasB ) return false;
			scratchExpr.append( scratchA );
			scratchExpr.append( " - ", 3 );
			scratchExpr.append( scratchB );
			break;
		case Mul:
			if ( !hasB ) return false;
			scratchExpr.append( scratchA );
			scratchExpr.append( " * ", 3 );
			scratchExpr.append( scratchB );
			break;
		case Mad:
			if ( !hasB || !hasC ) return false;
			scratchExpr.append( scratchA );
			scratchExpr.append( " * ", 3 );
			scratchExpr.append( scratchB );
			scratchExpr.append( " + ", 3 );
			scratchExpr.append( scratchC );
			break;
		case Rcp:
			scratchExpr.append( "tomt_rcp(", 9 );
			scratchExpr.append( scratchA );
			scratchExpr.append( ".x)", 3 );
			break;
		case Rsq:
			scratchExpr.append( "tomt_rsq(", 9 );
			scratchExpr.append( scratchA );
			scratchExpr.append( ".x)", 3 );
			break;
		case Dp3:
			if ( !hasB ) return false;
			scratchExpr.append( "dot(", 4 );
			scratchExpr.append( scratchA );
			scratchExpr.append( ".xyz, ", 6 );
			scratchExpr.append( scratchB );
			scratchExpr.append( ".xyz)", 5 );
			break;
		case Dp4:
			if ( !hasB ) return false;
			scratchExpr.append( "dot(", 4 );
			scratchExpr.append( scratchA );
			scratchExpr.append( ", ", 2 );
			scratchExpr.append( scratchB );
			scratchExpr.push_back( ')' );
			break;
		case Dp2Add:
			if ( !hasB || !hasC ) return false;
			scratchExpr.append( "dot(", 4 );
			scratchExpr.append( scratchA );
			scratchExpr.append( ".xy, ", 5 );
			scratchExpr.append( scratchB );
			scratchExpr.append( ".xy) + ", 7 );
			scratchExpr.append( scratchC );
			scratchExpr.append( ".x", 2 );
			break;
		case Min:
			if ( !hasB ) return false;
			scratchExpr.append( "min(", 4 );
			scratchExpr.append( scratchA );
			scratchExpr.append( ", ", 2 );
			scratchExpr.append( scratchB );
			scratchExpr.push_back( ')' );
			break;
		case Max:
			if ( !hasB ) return false;
			scratchExpr.append( "max(", 4 );
			scratchExpr.append( scratchA );
			scratchExpr.append( ", ", 2 );
			scratchExpr.append( scratchB );
			scratchExpr.push_back( ')' );
			break;
		case Slt:
		case Sge:
			if ( !hasB ) return false;
			scratchExpr.append( "select(float4(0.f), float4(1.f), ", 33 );
			scratchExpr.append( scratchA );
			scratchExpr.append( op == Slt ? " < " : " >= " );
			scratchExpr.append( scratchB );
			scratchExpr.push_back( ')' );
			break;
		case Exp:
			scratchExpr.append( "exp2(", 5 );
			scratchExpr.append( scratchA );
			scratchExpr.append( ".x)", 3 );
			break;
		case Log:
			scratchExpr.append( "tomt_log(", 9 );
			scratchExpr.append( scratchA );
			scratchExpr.append( ".x)", 3 );
			break;
		case Abs:
			scratchExpr = CallMSL( "abs", scratchA );
			break;
		case Frc:
			scratchExpr = CallMSL( "fract", scratchA );
			break;
		case Nrm:
			scratchExpr.append( "tomt_nrm(", 9 );
			scratchExpr.append( scratchA );
			scratchExpr.append( ".xyz)", 5 );
			break;
		case Pow:
			if ( !hasB ) return false;
			scratchExpr.append( "tomt_pow(", 9 );
			scratchExpr.append( scratchA );
			scratchExpr.append( ".x, ", 4 );
			scratchExpr.append( scratchB );
			scratchExpr.append( ".x)", 3 );
			break;
		case Crs:
			if ( !hasB ) return false;
			scratchExpr.append( "float4(cross(", 13 );
			scratchExpr.append( scratchA );
			scratchExpr.append( ".xyz, ", 6 );
			scratchExpr.append( scratchB );
			scratchExpr.append( ".xyz), 0.f)", 11 );
			break;
		case Dst:
			if ( !hasB ) return false;
			scratchExpr.append( "float4(1.f, ", 12 );
			scratchExpr.append( scratchA );
			scratchExpr.append( ".y * ", 5 );
			scratchExpr.append( scratchB );
			scratchExpr.append( ".y, ", 4 );
			scratchExpr.append( scratchA );
			scratchExpr.append( ".z, ", 4 );
			scratchExpr.append( scratchB );
			scratchExpr.append( ".w)", 3 );
			break;
		case Lrp:
			if ( !hasB || !hasC ) return false;
			scratchExpr.append( "mix(", 4 );
			scratchExpr.append( scratchC );
			scratchExpr.append( ", ", 2 );
			scratchExpr.append( scratchB );
			scratchExpr.append( ", ", 2 );
			scratchExpr.append( scratchA );
			scratchExpr.push_back( ')' );
			break;
		case Cmp:
			if ( !hasB || !hasC ) return false;
			scratchExpr.append( "select(", 7 );
			scratchExpr.append( scratchC );
			scratchExpr.append( ", ", 2 );
			scratchExpr.append( scratchB );
			scratchExpr.append( ", ", 2 );
			scratchExpr.append( scratchA );
			scratchExpr.append( " >= float4(0.f))", 16 );
			break;
		case Dsx:
			if ( vertex ) return false;
			scratchExpr = CallMSL( "dfdx", scratchA );
			break;
		case Dsy:
			if ( vertex ) return false;
			scratchExpr = CallMSL( "dfdy", scratchA );
			break;
		case SinCos:
			scratchExpr.append( "float4(cos(", 11 );
			scratchExpr.append( scratchA );
			scratchExpr.append( ".x), sin(", 9 );
			scratchExpr.append( scratchA );
			scratchExpr.append( ".x), 0.f, 0.f)", 14 );
			break;
		default:
			return false;
		}
	}

	if ( scratchExpr.empty() || p != end ) return false;

	const unsigned mask = ( destWord >> 16 ) & 15;
	if ( !mask ) return false;
	const unsigned shift = ( destWord >> 24 ) & 15;
	if ( shift ) return false;

	char swz[4];
	int swzLen = 0;
	for ( unsigned i = 0; i < 4; ++i )
	{
		if ( mask & ( 1u << i ) )
			swz[swzLen++] = "xyzw"[i];
	}

	const bool saturate = ( destWord & 0x00100000u ) != 0;
	const bool isInt = ( op == MovA );
	const bool scalar = Type( destWord ) == DepthOut ||
		( Type( destWord ) == RasterOut && Index( destWord ) != 0 ) ||
		( Type( destWord ) == TextureOut && major >= 3 && ( ( outputs[Index( destWord )] & 15 ) == 11 || ( outputs[Index( destWord )] & 15 ) == 4 ) );

	body.append( scratchDst );
	if ( scalar )
	{
		body.append( " = (", 4 );
	}
	else if ( mask != 15 )
	{
		body.push_back( '.' );
		body.append( swz, swzLen );
		body.append( " = (", 4 );
	}
	else
	{
		body.append( " = ", 3 );
	}

	if ( saturate )
		body.append( "saturate(", 9 );
	if ( isInt )
		body.append( "int4(", 5 );
	else if ( Type( destWord ) == HalfTemp )
		body.append( "tomt_h4(", 8 );
	else
		body.append( "float4(", 7 );
	body.append( scratchExpr );
	body.push_back( ')' );
	if ( saturate )
		body.push_back( ')' );

	if ( scalar )
	{
		body.append( ").", 2 );
		body.push_back( swz[0] );
		body.append( ";\n", 2 );
	}
	else if ( mask != 15 )
	{
		body.append( ").", 2 );
		body.append( swz, swzLen );
		body.append( ";\n", 2 );
	}
	else
	{
		body.append( ";\n", 2 );
	}
	return true;
}

void Emitter::WriteSource()
{
	std::string &msl = result.source;
	msl.clear();
	msl.reserve( body.size() + 3072 );

	msl.append(
		"#include <metal_stdlib>\nusing namespace metal;\n"
		"#ifdef TOMT_USE_HALF_TEMP\nusing tomt_h4 = half4;\n#else\nusing tomt_h4 = float4;\n#endif\n"
		"static inline float tomt_rcp(float x) { return x != 0.f ? (1.f / x) : 0.f; }\n"
		"static inline float tomt_rsq(float x) { float ax = abs(x); return ax > 0.f ? rsqrt(ax) : 0.f; }\n"
		"static inline float tomt_log(float x) { float ax = abs(x); return ax > 0.f ? log2(ax) : -32.f; }\n"
		"static inline float tomt_pow(float x, float y) { float ax = abs(x); return ax > 0.f ? pow(ax, y) : (y > 0.f ? 0.f : 1.f); }\n"
		"static inline float4 tomt_nrm(float3 v) { float l2 = dot(v, v); return float4(l2 > 0.f ? (v * rsqrt(l2)) : float3(0.f), 0.f); }\n" );

	if ( relativeConstants )
	{
		const bool split = vertex && options.endBone > options.firstBone;
		msl.append( "float4 readConstant(constant float4 *registers, " );
		if ( split )
			msl.append( "constant float4 *bones, " );
		msl.append( "int index) {\n" );
		if ( !floatDefs.empty() )
		{
			msl.append( "switch (index) {\n" );
			for ( const auto &def : floatDefs )
			{
				msl.append( "case " );
				AppendUInt( msl, def.index );
				msl.append( ": return " );
				AppendFloat4Bits( msl, def.bits );
				msl.append( ";\n" );
			}
			msl.append( "}\n" );
		}
		if ( split )
		{
			msl.append( "if (index >= " );
			AppendUInt( msl, options.firstBone );
			msl.append( " && index < " );
			AppendUInt( msl, options.endBone );
			msl.append( ") return bones[index - " );
			AppendUInt( msl, options.firstBone );
			msl.append( "];\n" );
		}
		msl.append( "return uint(index) < " );
		AppendUInt( msl, vertex ? 256u : 224u );
		msl.append( " ? registers[index] : float4(0.f);\n}\n" );
	}

	const auto writeStruct = [&]( const char *name, const std::vector<FieldEntry> &fields, bool addClipDistance ) {
		if ( fields.empty() ) return;
		msl.append( "struct " );
		msl.append( name );
		msl.append( " {\n" );
		for ( const auto &f : fields )
		{
			msl.append( f.type );
			msl.push_back( ' ' );
			msl.append( f.name );
			msl.append( " [[" );
			msl.append( f.attribute );
			msl.append( "]];\n" );
		}
		if ( addClipDistance )
			msl.append( "#ifndef TOMT_NO_CLIP_PLANES\nfloat clipDistance [[clip_distance]] [2];\n#endif\n" );
		msl.append( "};\n" );
	};

	writeStruct( "ShaderInput", stageIn, false );
	writeStruct( "ShaderOutput", stageOut, vertex && !stageOut.empty() );

	std::string args;
	args.reserve( 512 );
	const auto addArg = [&]( const char *arg ) {
		if ( !args.empty() ) args.append( ", ", 2 );
		args.append( arg );
	};

	if ( !stageIn.empty() ) addArg( "ShaderInput input [[stage_in]]" );
	if ( frontFacing ) addArg( "bool frontFacing [[front_facing]]" );
	if ( result.constantCount ) addArg( vertex ? "constant float4 *vc [[buffer(16)]]" : "constant float4 *pc [[buffer(16)]]" );
	if ( result.boneCount ) addArg( "constant float4 *vcbones [[buffer(17)]]" );
	if ( vertex ) addArg( "constant float4 &vcscreen [[buffer(18)]]" );
	if ( !vertex && ( result.colorMask & 1 ) && options.srgbWrite )
	{
		addArg( "constant float &srgbWrite [[buffer(19)]]" );
		args.append( "\n#ifndef TOMT_NO_SRGB_FETCH\n, float4 dstColor0 [[color(0)]]\n#endif\n" );
	}
	if ( scalarRegisters )
	{
		msl.append( "struct ScalarRegisters { int i[16]; int b[16]; };\n" );
		addArg( "constant ScalarRegisters &scalars [[buffer(20)]]" );
	}
	if ( vertex && !stageOut.empty() )
	{
		msl.append( "#ifndef TOMT_NO_CLIP_PLANES\nstruct ClipPlanes { float4 plane[2]; int enableMask; int pad[3]; };\n#endif\n" );
		if ( !args.empty() )
			args.append( "\n#ifndef TOMT_NO_CLIP_PLANES\n, constant ClipPlanes &clipPlanes [[buffer(21)]]\n#endif\n" );
		else
			args.append( "\n#ifndef TOMT_NO_CLIP_PLANES\nconstant ClipPlanes &clipPlanes [[buffer(21)]]\n#endif\n" );
	}
	if ( !vertex && ( result.colorMask & 1 ) )
	{
		msl.append( "struct AlphaTest { int enable; int func; float ref; float pad; };\n" );
		addArg( "constant AlphaTest &alphaTest [[buffer(21)]]" );
	}
	for ( const auto &p : parameters )
	{
		if ( !args.empty() ) args.append( ", ", 2 );
		args.append( p.type );
		args.push_back( ' ' );
		args.append( p.name );
		args.append( " [[" );
		args.append( p.attribute );
		args.append( "]]" );
	}

	if ( !vertex && ( result.colorMask & 1 ) )
		msl.append( "constant bool kTomtFCAlphaTest [[function_constant(0)]];\n" );
	msl.append( vertex ? "vertex " : "fragment " );
	msl.append( stageOut.empty() ? "void" : "ShaderOutput" );
	msl.append( " main0(" );
	msl.append( args );
	msl.append( ") {\n" );

	if ( !stageOut.empty() )
		msl.append( "ShaderOutput output = {};\n" );
	for ( unsigned i = 0; i < 32; ++i )
	{
		if ( tempMask & ( 1u << i ) )
		{
			msl.append( "float4 r" );
			AppendUInt( msl, i );
			msl.append( " = float4(0.f);\n" );
		}
		if ( halfTempMask & ( 1u << i ) )
		{
			msl.append( "tomt_h4 h" );
			AppendUInt( msl, i );
			msl.append( " = tomt_h4(0.f);\n" );
		}
	}
	if ( address )
		msl.append( "int4 a0 = int4(0);\n" );

	msl.append( body );

	if ( vertex && !stageOut.empty() )
	{
		msl.append(
			"#ifndef TOMT_NO_CLIP_PLANES\n"
			"output.clipDistance[0] = (clipPlanes.enableMask & 1) ? dot(output.position, clipPlanes.plane[0]) : 1.0f;\n"
			"output.clipDistance[1] = (clipPlanes.enableMask & 2) ? dot(output.position, clipPlanes.plane[1]) : 1.0f;\n"
			"#endif\n"
			"output.position.xy += vcscreen.xy * output.position.w;\n" );
	}
	if ( !vertex && ( result.colorMask & 1 ) )
	{
		msl.append( R"MSL(
if (kTomtFCAlphaTest && alphaTest.enable) {
    float a = output.color0.a, ref = alphaTest.ref;
    bool pass = true;
    switch (alphaTest.func) {
        case 0x0200: pass = false; break;
        case 0x0201: pass = a < ref; break;
        case 0x0202: pass = a == ref; break;
        case 0x0203: pass = a <= ref; break;
        case 0x0204: pass = a > ref; break;
        case 0x0205: pass = a != ref; break;
        case 0x0206: pass = a >= ref; break;
    }
    if (!pass) discard_fragment();
}
)MSL" );
		if ( options.srgbWrite )
		{
			msl.append( R"MSL(
#ifndef TOMT_NO_SRGB_FETCH
if (srgbWrite > 0.5f) {
    float3 c = clamp(output.color0.xyz, 0.f, 1.f);
    if (srgbWrite > 1.5f) {
        float3 d = clamp(dstColor0.xyz, 0.f, 1.f);
        float3 dstLin = select(pow((d + 0.055f) / 1.055f, float3(2.4f)), d / 12.92f, d <= 0.04045f);
        float srcA = clamp(output.color0.w, 0.f, 1.f);
        float dstA = clamp(dstColor0.w, 0.f, 1.f);
        if (srgbWrite < 2.5f) {
            c = c * srcA + dstLin * (1.f - srcA);
            output.color0.w = srcA * srcA + dstA * (1.f - srcA);
        } else if (srgbWrite < 3.5f) {
            c = c * srcA + dstLin;
            output.color0.w = srcA * srcA + dstA;
        } else if (srgbWrite < 4.5f) {
            c = c + dstLin;
            output.color0.w = srcA + dstA;
        } else {
            c = c + dstLin * (1.f - srcA);
            output.color0.w = srcA + dstA * (1.f - srcA);
        }
        c = clamp(c, 0.f, 1.f);
    }
    output.color0.xyz = select(1.055f * pow(c, float3(1.f/2.4f)) - 0.055f, c * 12.92f, c <= 0.0031308f);
}
#endif
)MSL" );
		}
	}
	if ( !stageOut.empty() )
		msl.append( "return output;\n" );
	msl.append( "}\n" );
}

bool Emitter::Translate( const uint32_t *words, size_t size )
{
	if ( !words || size < 2 || ( words[0] >> 16 ) != ( vertex ? 0xfffeu : 0xffffu ) )
	{
		error = "missing or mismatched DXSO version token";
		return false;
	}
	major = ( words[0] >> 8 ) & 255;
	if ( major != 2 && major != 3 )
	{
		error = "DXSO shader model must be 2 or 3";
		return false;
	}
	result.attributes.fill( 0xbb );

	std::vector<Instruction> instructions;
	instructions.reserve( size / 3 + 1 );
	bool ended = false;
	for ( size_t offset = 1; offset < size; )
	{
		const uint32_t header = words[offset++];
		const unsigned op = header & 0xffff;
		if ( op == End )
		{
			ended = true;
			break;
		}
		const unsigned count = op == Comment ? ( header >> 16 ) & 0x7fff : ( header >> 24 ) & 15;
		if ( count > size - offset )
		{
			error = "truncated DXSO instruction";
			return false;
		}
		if ( op != Comment )
		{
			Instruction ins{ header, words + offset, count, offset - 1 };
			if ( !Declare( ins ) )
			{
				error = "invalid DXSO declaration at word " + std::to_string( ins.offset );
				return false;
			}
			instructions.push_back( ins );
		}
		offset += count;
	}
	if ( !ended )
	{
		error = "missing DXSO END token";
		return false;
	}
	for ( const auto &ins : instructions )
	{
		if ( !Emit( ins ) )
		{
			error = "unsupported DXSO instruction or operands (opcode " + std::to_string( ins.token & 0xffff ) +
				", word " + std::to_string( ins.offset ) + ")";
			return false;
		}
	}
	if ( !blocks.empty() || ( vertex && !HasField( stageOut, "position" ) ) )
	{
		error = "unbalanced control flow or missing vertex position";
		return false;
	}
	WriteSource();
	return true;
}
} // namespace

bool TranslateDXSOToMetal( const uint32_t *words, size_t count, ShaderStage stage,
	const ShaderTranslationOptions &options, TranslatedShader &shader, std::string &error )
{
	shader = {};
	error.clear();
	return Emitter( stage, options, shader, error ).Translate( words, count );
}
} // namespace Tomt
