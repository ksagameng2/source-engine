// ALL SKIP STATEMENTS THAT AFFECT THIS SHADER!!!
// defined $LIGHTING_PREVIEW && defined $FASTPATH && $LIGHTING_PREVIEW && $FASTPATH
#include "shaderlib/cshader.h"
class engine_post_vs20_Static_Index
{
public:
	// CONSTRUCTOR
	engine_post_vs20_Static_Index( IShaderShadow *pShaderShadow, IMaterialVar **params )
	{
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
#endif // _DEBUG
		return 0;
	}
};
#define shaderStaticTest_engine_post_vs20 0
class engine_post_vs20_Dynamic_Index
{
public:
	// CONSTRUCTOR
	engine_post_vs20_Dynamic_Index( IShaderDynamicAPI *pShaderAPI )
	{
	}
	int GetIndex()
	{
		// Asserts to make sure that we aren't using any skipped combinations.
		// Asserts to make sure that we are setting all of the combination vars.
#ifdef _DEBUG
#endif // _DEBUG
		return 0;
	}
};
#define shaderDynamicTest_engine_post_vs20 0
static const ShaderComboSemantics_t Engine_Post_vs20_combos =
{
	"Engine_Post_vs20", NULL, 0, NULL, 0 
};

class ConstructMe_Engine_Post_vs20
{
public:
	ConstructMe_Engine_Post_vs20()
	{
		GetShaderDLL()->AddShaderComboInformation( &Engine_Post_vs20_combos );
	}
};

static ConstructMe_Engine_Post_vs20 s_ConstructMe_Engine_Post_vs20;
