// Copyright © 2008-, Valve LLC, All rigStahts reserved. 
//
//  DRMClient.h
//
//	This file is to be imported by client applications that wish to link with our DRM library !
//
//	We provide 3 sets of mechanisms for incorporating CEG protection into the executable.
//
//	Direct Functions Calls -
//	Steamworks_TestSecret(), Steamworks_TestSecretAlways(), Steamorks_SelfCheck().
//
//	These are the simplest mechanisms to use.  These functions directly check whether the game 
//	is on the correct machine, and whether the image has been tampered with.  Additionally, 
//	they will throw and catch execeptions, and do several other things to make debugging and
//	reverse engineering difficult.   Because these are simple functions calls, these are also 
//	simple to remove once identified.
//
//	Macros modifying game program flow : 
//	CEG_Protect_Function(), CEG_Protect_StaticMemberFunction(), CEG_Protect_Member_Function()
//
//	These macros, in conjunction with mingle.exe modify .obj's so that a CEG function is 
//	called to generate the address of actual game code to be executed.   The address is computed
//	through a CRC computation on the running game image, meaning attempts to tamper with the 
//	executable necessarily change the result.   These mechanisms are very difficult to remove, 
//	as it is hard to determine what address the game requires to continue execution.
//
//	Macros modifying game behavior : 
//
//	CEG_Define_Constant_Function(), CEG_Define_ConstantFloat_Function(), CEG_GetConstantValue()
//
//	These macros allow the game to retrieve constants based on CRC's of the executing game image.
//	When the image is tampered with, these function will return random variations - 
//	The game designer must determine how best to use the results so that small variations in 
//	the results of these macros result in unplayable games.   This mechanism doesn't necessarily 
//	lead to game exits or crashes, making it much harder to diagnose.   Care should be used
//	so that other CEG checks are executed prior to these, making it easier to identify customers
//	who are 'stealing' the game but reporting bugs/issues on forums, etc...
//
//	It is important to use all 3 mechanisms - 
//	
//	The Direct Function calls provide basic protection, and serve as sacrificial pawns.
//	Since they are most easily identified and first attacked, modifications to eliminate these
//	result in the hacker losing information, as the CRC computations in the macro 
//	mechanisms can no longer be recovered.   Because these functions contain several anti-debug
//	mechanisms, they are also a necessary first target for the hacker before the more sophisticated 
//	mechanisms get invoked.
//
//	The 2 macro mechanisms listed above provide real teeth, in that once the hacker starts down
//	the path of modifying the executable, it becomes very hard to determine what values 
//	these evaluate too.  Additionally, it is very hard to determine how these macros affect game 
//	play from static analysis of the binary, although it is possible to do so when examining the function call mechanisms.
//
//


#ifndef _CEGCLIENT_H_
#define _CEGCLIENT_H_

#pragma once


//
//	Many of the CEG functions implement below compute CRC's over the executing image 
//	of the game when invoked.  This results in their performance impact varying with
//	the size of the game executable file.
//	A typical result for Steamworks_SelfCheck() and CEG_Protect_Member_Function() is 
//	3ms of overhead in a 6MB executable.  (Measured in L4D2).
//
//	In order to allow more fine grain control of which part of the executable is covered 
//	by CEG CRC's this macro is provided.
//
//	Executable code that is placed in this section WILL NOT have any CRC's covering the code.
//	To place code in this section on an entire source file basis use '#pragma code_seg( NO_CEG_SECTION )'
//	This places all of the code following the pragma into the NO_CEG_SECTION of the executable.
//
//	Care should be taken that the marked code cannot be modified to prevent execution of CEG checks.
//	Do not put direct CEG call sites into this section, or most of the call stack leading to a CEG call site.
//	This can be used to improve the performance of the Steamwork_SelfCheck() and CEG_Protect_Member_Function() mechanisms
//	as they will operate on a smaller portion of the game image.
//	Do not overuse, as placing all code into such sections would mean that the hackers could easily 
//	identify CEG library code - which would be the code not in NO_CEG_SECTION.
//
#define	NO_CEG_SECTION	".textnc"




//
//	This is the result code the DRM library passes to ExitProcess() when it terminates
//	a process that requires DRM processing.
//
#define	STEAM_PROCESS_TERMINATE_DRM_REQUIRED	0x8000DEAD

//
//	This function should be called exactly once by a client application.
//	The Steamworks_InitCEGLibrary() and Steamworks_TermCEGLibrary() will let steam know that a game was
//	running no matter what mechanism the user used to start the game.
//
extern	bool __cdecl Steamworks_InitCEGLibrary() ;

//
//	This function should be called exactly once by a client application, immediately 
//	before it is going to exit the game.
//
extern	bool __cdecl Steamworks_TermCEGLibrary() ;

//
//	This function checks to see whether an application has been 'stolen' - it does 
//	so by examining properties of the system on which we are running and checking if 
//	those properties match those expected through the encoding we've done into the binary !
//
//	IMPORTANT NOTE : This function has internal metering, it does not always perform its 
//	full check.   The goal is to make it more difficult to discover for hackers to locate 
//	all of these checks.
//
extern bool	__cdecl Steamworks_TestSecret() ; 

//
//	This function performs the same type of checks as Steamworks_TestSecret(), however 
//	it has no internal metering - it will always perform a check.
//
extern bool	__cdecl	Steamworks_TestSecretAlways() ; 

//
//	This function checks to see whether an application has been 'stolen' - it does
//	so by examining the PE file (.dll or .exe) in which the DRM library has been linked
//	and determines whether the PE file has been modified.
//
extern bool __cdecl Steamworks_SelfCheck() ;

//
//	This function takes an interface pointer returned from a steam dll, and verifies 
//	that it actually references a legitimate steam client.
//
extern bool	__cdecl	Steamworks_ValidateComponentInterface(void** lpv) ; 



////////////////////////////////////////////////////
//
//	DO NOT DO NOT CALL THIS FUNCTION !
//	this is only to be referenced indirectly through the CEG_Protect_Function macro !!
//
extern bool __cdecl	Steamworks_ProtectedFunctionCheck() ; 
//
//	DO NOT CALL THIS FUNCTION !
//	This is referenced only through the CEG_Define_Constant_Function 
//
extern DWORD __cdecl Steamworks_ComputeDwordValue() ; 
//
//	DO NOT DO NOT CALL THIS FUNCTION !
//
//	This is only referenced indirectly through the CEG_Protect_Virtual_Function macro !
//
extern bool __cdecl Steamworks_VirtualFunctionCheck() ; 
//
//	DO NOT DO NOT CALL THIS FUNCTION !
//
//	This symbol exists for the benefit of mingle.exe when it processes your .obj files
//	and should only appear in the initializers of a CEGProtectedFunction structure !
//
extern	void __cdecl Steamworks_InvalidReference() ; 
//
//	DO NOT CALL THIS FUNCTION - Exists solely for use in macros defined below !
//
//	This function exists so we can force optimizing compilers to emit all the CEG 
//	relevant data, as otherwise the compiler would discard them as unreferenced.
//
extern	void __cdecl CEG_ForceReference(const struct CEG_Protection_Thunk&, const char* ) ; 
//
//	This class is defined purely so we can create derived classes in the CEG_Protect_Member_Function() macro.
//	Because that macro must be used within a function, defining a class allows us to generate the necessary 
//	compiler references to ensure that the compiler does not optimize out CEG functions and symbols.
//
class	I_CEG_ForceReference_Interface 
{
	virtual	const CEG_Protection_Thunk*	ReferencingFunction(unsigned index) = 0 ; 
} ; 
////////////////////////////////////////////////////////////////////////////////
//	DO NOT CALL THIS FUNCTION - Exists solely for use in macros defined below !
//
//	Together with the I_CEG_ForceReference_Interface allows us to force compilation 
//	of some of our fancy CEG symbols !
//
extern	int __cdecl CEG_ForceReference( class I_CEG_ForceReference_Interface* p ) ; 
//
//
///////////////////////////////////////////////////////////////////////////////




//
//	These handy macros help to generate unique variable names, as well as messages
//	through __pragma( message() ) !
//
#define CEG_UNIQNAME2(x,y) x##y
#define CEG_UNIQNAME1(x,y) CEG_UNIQNAME2(x,y)
#define CEG_UNIQNAME(x) CEG_UNIQNAME1(x,__COUNTER__)
#define	CEG_STRING(z)	#z
#define CEG_LINE_NUMBER(x) CEG_STRING(x)
#define	CEG_UNIQNAME3(x, y) CEG_STRING( x##y ) 

//
//	Too bad there's no hexadecimal 'G', F+1 will do
//
#define	CEG_PROTECT_SIGNATURE	0xCEF1CEF1
#define CEG_PROTECT_VIRTUAL_SIGNATURE	0xCEF10000

#define	CEG_SECTION_START_NAME	".ceg$a"
#define	CEG_SECTION_END_NAME	".ceg$x"
#define	CEG_SECTION_NAME		".ceg$m"
#define	CEG_THUNK_SECTION		".ceg$n"
#define	CEG_THUNK_DIVIDER		".ceg$o"
#define	CEG_INDIRECT_THUNKS		".ceg$p"
#define	CEG_INDIRECT_V2_THUNKS	".ceg$pb"
#define	CEG_CONST_THUNKS		".ceg$pn"
#define	CEG_CONST_V2_THUNKS		".ceg$po"
#define	CEG_THUNK_STRINGS		".ceg$y"

//
//	These sections will be converted to .text sections by mingle and merged into the 
//	executable !
//
#define	CEG_TEXT_SECTION		".cegtxt"	// make it 8 characters to leave a NUL char in the .obj file !
#define	CEG_CONST_SECTION		".cegcon"	// mingle looks for these sections, and again restrict to 8 chars including NUL 
#define	CEG_CONST_FLOAT_SECTION	".cegflt"	// mingle looks for these sections, and again restrict to 8 chars including NUL 


//
//	This structure, when located in the CEG_SECTION_NAME section of an .obj file
//	instructs mingle on how to process the .obj file.
//	Mingle will modify customer .obj files to change the function pointers 
//	in m_PFNProtectedFuncion and m_PFNAssignedFunction.
//
//	This structure is entirely initialized by the CEG_Protect_Function and CEG_Protect_StaticMemberFunction 
//	and is included here for reference through those macros, and should not be directly used otherwise.
//
struct	CEGProtectedFunction	{
	DWORD		m_Signature ;
	DWORD		m_cb ;	 
	void*		m_PFNProtectedFunction ; 
	void*		m_PFNAssignedFunction ; 
} ; 


/***************************************************************
****************************************************************

	The CEG_Protect_Function(x) macro would be used as follows : 

	Void SampleFunction(int *arg1, char* arg2, struct Sample& arg3 ) 
	{
					// Do work
	}

	CEG_Protect_Function( SampleFunction ) 

	Another valid usage is : 

	class	SampleClass {
		static Void SampleFunction(int *arg1, char* arg2, struct Sample& arg3 ) 
		{
			// Do work ....
		}
	}

	CEG_Protect_StaticMemberFunction( SampleFunction, SampleClass::SampleFunction ) 

	In both usages, this macro emits into the .obj data that is used by mingle.exe
	to modify the executable such that all calls to SampleFunction or SampleClass::SampleFunction 
	first go into the CEG library.  It is very important that this is done only with functions
	that DO NOT REQUIRE A THIS POINTER!

	The reason for the limits, is that each usage consumes an available function within the CEG library.

****************************************************************
***************************************************************/

#define	CEG_Protect_Function(x)	\
/* We use extern C so that CEG_UNIQNAME3 can generate the correct symbol in the pragma(comment)) step below */ \
extern "C" {	\
	/* The linker will use this section information to place this next to other CEG_Protect_Function records in the final image!*/ \
	__pragma( section(CEG_SECTION_NAME, read, execute) )	\
	/* The selectany allows you to define this multiple times, align(16) takes care of debug builds that aren't packed properly otherwise */ \
	/* The allocate(CEG_SECTION_NAME) ensures this winds up with other similar symbols in the final image!*/ \
	extern __declspec(selectany)	__declspec(align(16)) __declspec(allocate(CEG_SECTION_NAME))	const	CEGProtectedFunction 	CEG_UNIQNAME1( CEGProtect_, x ) =	\
	{	\
		CEG_PROTECT_SIGNATURE,	\
		sizeof(CEGProtectedFunction),	\
		(x),	\
		Steamworks_ProtectedFunctionCheck,	\
	} ; \
	/* We have to force the linker to include this symbol in the image, in cast the target is linked with OPT:REF */ \
	__pragma( comment(linker, "/INCLUDE:" CEG_UNIQNAME3(_CEGProtect_, x) ) ) \
} 


#define     CEG_Protect_StaticMemberFunction(x, y)    \
extern "C" {	\
	/* The linker will use this section information to place this next to other CEG_Protect_Function records in the final image!*/ \
	__pragma( section(CEG_SECTION_NAME, read, execute) )	\
	/* The selectany allows you to define this multiple times, align(16) takes care of debug builds that aren't packed properly otherwise */ \
	/* The allocate(CEG_SECTION_NAME) ensures this winds up with other similar symbols in the final image!*/ \
	extern __declspec(selectany)  __declspec(align(16)) __declspec(allocate(CEG_SECTION_NAME))    const CEGProtectedFunction    CEG_UNIQNAME1( CEGProtect_, x ) =      \
	{     \
		CEG_PROTECT_SIGNATURE,  \
		sizeof(CEGProtectedFunction), \
		(y),  \
		Steamworks_ProtectedFunctionCheck,  \
	} ; \
	/* We have to force the linker to include this symbol in the image, in cast the target is linked with OPT:REF */ \
	__pragma( comment(linker, "/INCLUDE:" CEG_UNIQNAME3(_CEGProtect_, x) ) ) \
}

//
//	This structure defines a 'thunk' - a piece of code that will be called by applications
//	to enter the CEG library.  This thunk is used by the CEG_Protect_Virtual_Function3() and 
//	CEG_Protect_Member_Function() functions.  Because those macros used the MSVC __FUNCDNAME__ 
//	preprocessor directive, they must emit these thunks as data, and mingle will modify  
//	the .obj file so these actually link as code.
//
#pragma pack(push, 1)
//
//	This is how we specify the various thunks now in use !
//
struct	CEG_ThunkSpec_V2
{
	//	For CEG_Protect_Member_Function2 thunks - we will use mov eax, 0xDEADBEEF which 
	//	will encode as 0xb8 0xDEADBEEF
	//	For CEG_ConstValue Thunks - we will use mov mov ebx which start with 0xbb
	//	For CEG_ConstFloatValue - These will also start with 0xbb (mov ebx !)
	//
	unsigned char	m_mov ; 
	DWORD			m_Value ;			// In ConstValue specifications this is something
										//	meaningfull - in Protect_Member specs this is 0xDEADBEEF
	unsigned char	m_RelativeCall1 ;	// Opcode for a relative call (0xe8)
	DWORD			m_ProtectFunction ; 
	unsigned char	m_RelativeCall2 ;	// Opcode for a relative call (0xe8)
	DWORD			m_Specification ;	
	unsigned char	m_Ret ;				// Contains a ret instruct (0xc3)
} ;

struct	CEG_ThunkSpec_V2_void
{
	//
	//	This thunk specification is identical to CEG_ThunkSpec_V2, however 
	//	DWORD's have been replaced with void*.
	//	This is more convenient in certain compilation situations !
	//	
	unsigned char	m_mov ; 
	void*			m_Value ;			// In ConstValue specifications this is something
										//	meaningfull - in Protect_Member specs this is 0xDEADBEEF
	unsigned char	m_RelativeCall1 ;	// Opcode for a relative call (0xe8)
	void*			m_ProtectFunction ; 
	unsigned char	m_RelativeCall2 ;	// Opcode for a relative call (0xe8)
	void*			m_Specification ;	
	unsigned char	m_Ret ;				// Contains a ret instruct (0xc3)
} ;

struct	CEG_ThunkSpec_V2_float
{
	//	For CEG_Protect_Member_Function2 thunks - we will use mov eax, 0xDEADBEEF which 
	//	will encode as 0xb8 0xDEADBEEF
	//	For CEG_ConstValue Thunks - we will use mov mov ebx which start with 0xbb
	//	For CEG_ConstFloatValue - These will also start with 0xbb (mov ebx !)
	//
	unsigned char	m_mov ; 
	float			m_Value ;			// In ConstValue specifications this is something
										//	meaningfull - in Protect_Member specs this is 0xDEADBEEF
	unsigned char	m_RelativeCall1 ;	// Opcode for a relative call (0xe8)
	void*			m_ProtectFunction ; 
	unsigned char	m_RelativeCall2 ;	// Opcode for a relative call (0xe8)
	void*			m_Specification ;	
	unsigned char	m_Ret ;				// Contains a ret instruct (0xc3)
} ;


//
//	This is a 48 byte thunk as emitted into an .obj file compiled with 
//	cegclient.h.   Mingle may entirely replace this function with a
//	functionaly equivalent implementation.
//
struct	CEG_Protection_Function2 {
	unsigned char	m_PushEBP ;		/* Generate a standard stack frame ! */
	unsigned char	m_MovEbp_Esp1 ; 
	unsigned char	m_MovEbp_Esp2 ;
	unsigned char	m_PushEdi ;  
	unsigned char	m_MovEdi_Ecx1 ; /* Preserve the this pointer ! */
	unsigned char	m_MovEdi_Ecx2 ; 
	unsigned char	m_Call ;		/* Call the actual CEG library function ! */
	void*			m_ProtectFunction ; 
	unsigned char	m_MovEax_Edi1 ; /* Restore the this pointer ! */
	unsigned char	m_MovEax_Edi2 ; 
	unsigned char	m_PopEdi ;		/* Restore caller's edi !*/
	unsigned char	m_MovEsp_Ebp1 ; /* Remove stack frame ! */
	unsigned char	m_MovEsp_Ebp2 ; 
	unsigned char	m_PopEbp ; 
	unsigned char	m_Ret ;			/* Return - this pointer in EAX ! */
	unsigned char	m_Fill1 ; 
	unsigned char	m_FillPad[13] ;	/* Int3 filling between functions ! */
	unsigned char	m_FillPad2[16] ;	/* Further Fill - to 48 bytes ! */
};

struct	CEG_Protection_Function_RAW {
	unsigned	char	m_OpCodes[48] ; 
} ; 

union	CEG_Modified_Protection_Function	{
	CEG_Protection_Function2		m_CompiledForm ; 
	CEG_Protection_Function_RAW		m_RawOpcodes ; 
} ; 


//
//	This is a 16 byte representation of the code generate for a constant value
//	Function !
//	We pad the structure to 16 bytes as it will be aligned in memory !
//
struct	CEG_ConstantValue_FunctionV2
{
	unsigned char	m_RelativeCall ; 
	DWORD			m_ProtectFunction ; 
	unsigned char	m_Ret ; 
	unsigned char	m_Fill1 ; 
	unsigned char	m_FillPad[9] ; 
} ; 

//
//	This is a 16 byte representation of the code generate for a constant value
//	Function !
//	We pad the structure to 16 bytes as it will be aligned in memory !
//
struct	CEG_ConstantFloatValue_FunctionV2 
{
	unsigned char	m_RelativeCall ; 
	DWORD			m_ProtectFunction ; 
	unsigned char	m_Mov;			// Intel OpCode - 0x89
	unsigned char	m_Mov1 ; 
	unsigned char	m_Mov2 ; 
	unsigned char	m_Mov3 ; 
	unsigned char	m_Fld ;			// Intel Opcode - 0xD9
	unsigned char	m_Fld1 ; 
	unsigned char	m_Fld2 ; 
	unsigned char	m_Fld3 ; 
	unsigned char	m_Ret ;		// 0xC3
	unsigned char	m_Fill1 ; 
	unsigned char	m_FIll2 ; 
} ; 	


struct	CEG_Protection_Thunk {
	unsigned char	m_PushECXOpCode ; 
	unsigned char	m_MovEAXImmediate ; 
	void*			m_ProtectFunction ; 
	unsigned char	m_CallEAX ; 
	unsigned char	m_CallModRM ; 
	unsigned char	m_PopECXOpCode ; 
	unsigned char	m_JmpOpcode ;
	unsigned char	m_JmpEAXByte ; 
	unsigned char	m_Fill1 ; 
	void*			m_Specification ; 
};

#if	defined(CEG_OLD_SDK_SUPPORT)


//
//	This thunk captures the game developers desired result in 'm_Value'
//
struct	CEG_ConstValue_Thunk {
	unsigned char	m_PushECXOpCode ; 
	unsigned char	m_MovEAXImmediate ; 
	void*			m_ProtectFunction ; 
	unsigned char	m_CallEAX ; 
	unsigned char	m_CallModRM ; 
	DWORD			m_Value ; 
	void*			m_Specification ; 
};

struct	CEG_ConstFloatValue_Thunk {
	unsigned char	m_PushECXOpCode ; 
	unsigned char	m_MovEAXImmediate ; 
	void*			m_ProtectFunction ; 
	unsigned char	m_CallEAX ; 
	unsigned char	m_CallModRM ; 
	float			m_FloatValue ; 
	void*			m_Specification ; 
};


struct	CEG_ConstValue_Function {
	unsigned char	m_MovEAXImmediate ;		// Intel OpCode - 0xB8
	void*			m_ProtectFunction ; 
	unsigned char	m_CallEAX ;		// Intel OpCode - 0xF0 
	unsigned char	m_CallModRM ;	// Intel OpCode - 0xD0 
	unsigned char	m_Ret ;			// Intel OpCode - 0xC3
	unsigned char	m_Fill[8] ;		// Int3's (0xCC) 
};

struct	CEG_ConstFloatValue_Function {
	unsigned char	m_MovEAXImmediate ;		// Intel OpCode - 0xB8
	void*			m_ProtectFunction ; 
	unsigned char	m_CallEAX ;		// Intel OpCode - 0xF0 
	unsigned char	m_CallModRM ;	// Intel OpCode - 0xD0 
	unsigned char	m_Mov;			// Intel OpCode - 0x89
	unsigned char	m_Mov1 ; 
	unsigned char	m_Mov2 ; 
	unsigned char	m_Mov3 ; 
	unsigned char	m_Fld ;			// Intel Opcode - 0xD9
	unsigned char	m_Fld1 ; 
	unsigned char	m_Fld2 ; 
	unsigned char	m_Fld3 ; 
	unsigned char	m_Ret ;		// 0xC3
} ; 
#endif

//
//	This captures the code implmenting the CEG_GetConstantValue() functionality !
//

#pragma pack(pop)


/***************************************************
****************************************************

	CEG_Protect_Member_Function and CEG_Protect_Virtual_Function3 
	are macros.   You instantiate the macro within a member function of some class.
	You should use these in at least 30 functions, and 50 would be better.

	These macro's are similar in function to CEG_Protect_Function and CEG_Protect_StaticMemberFunction
	
	you would use them like this : 

	class CMyClass {
					virtual   void MyVirtualFunction( int SomeArg ) ; 
	} ; 

	__declspec(noinline)	// This is necessary to prevent compiler optimizations from eliminating CEG check.
	void
	CMyClass::MyVirtualFunction( int SomeArg ) {
		CEG_Protect_Virtual_Function3( 
						Unique_Identifier_To_Make_Linker_Happy_Otherwise_DontCare_CMYClass__MyVirtualFunction_Would_be_handy_for_debugging 
						) ; 

		//
		//            Now do the real work !
		//
	}

	Void ExampleCall(CMyClass * p )
	{
					p->MyVirtualFunction( EXAMPLE_CONSTANT ) ; }
	}


	Now what happens to your binary is the following : 

	The vtable for CMyClass has been changed to reference a CEG function.  When ExampleCall() is executed, 
	It will actually end up calling CEG code through the vtable.   The CEG code will compute a checksum, and your binary
	Has been manipulated so that that CheckSum will compute to the address of CMyClass::MyVirtualFunction().
	The CEG code will check the result of the CheckSum with an MD5, so that if it is incorrect CEG can crash the application in a controlled fashion.  If the result is correct, it will jump to the correct function, and ExampleCall() will never know that something else executed before CMyClass::MyVirtualFunction() executed.

	(In more detail - Your vtable points to the thunk function which is created within one of the CEG_Protection_Thunk 
	objects created by the macro.  This thunk function computes the address of your code, which is returned to the Thunk function.
	The thunk function then calls the actual code, with ecx (the this pointer) preserved.

	Note that it is not strictly necessary that this macro be used within virtual functions.
	All references to to CMyClass::MyVirtualFunction() will go through the thunk generated by the 
	CEG_Protect_Member_Function() macro.   There is a difference between references that fall in the .cpp file 
	defining the function, and those in other .cpp files.   The references to CMyClass::MyVirtualFunction() that are 
	within the .cpp file defining the function can eliminate the CEG check in two ways - 
	1) The Compiler may inline the CMyClass::MyVirtualFunction() call - to prevent this use __declspec(noinline).
	2) The Compiler may resolve type information in pointers and skip vtable evaluations etc... binding the call site directly to the function.
	Mingle.exe will attempt to patch all of these transformations that it recognizes, however we add transformations on a case by case 
	basis as we discover different optimization paths available in different compiler versions.   

	These macros can be used with static member functions or non-member functions.
	It is strongest if they are used with virtual member functions.

	If a hacker tampers with the binary, the Checksum will go wrong.  If he removes the MD5 check, the Checksum is still wrong and the game will crash in an uncontrolled manner (jump to a random address).

*******************************************************
******************************************************/


#if	defined(CEG_OLD_SDK_SUPPORT)
//
//	CEG_Protect_Virtual_Function3 - usage described above.
//	This macro has been superceded by CEG_Protect_Member_Function(), which should be used instead !
//
#define	CEG_Protect_Virtual_Function3( name ) 	\
	__pragma( section(CEG_THUNK_STRINGS, read, execute )) \
	static const char	CEG_UNIQNAME1( CEGThunk_Specification_, name )[] = __FUNCDNAME__ ; \
	/* We use extern C so that CEG_UNIQNAME3 can generate the correct symbol in the pragma(comment)) step below */ \
	/* The linker will use this section information to place this next to other CEG_Protect_Function records in the final image!*/ \
	__pragma( section(CEG_THUNK_SECTION, read, execute) )	\
	/* The selectany allows you to define this multiple times, align(16) takes care of debug builds that aren't packed properly otherwise */ \
	/* The allocate(CEG_SECTION_NAME) ensures this winds up with other similar symbols in the final image!*/ \
	static __declspec(align(16)) __declspec(allocate(CEG_THUNK_SECTION))	const	CEG_Protection_Thunk 	CEG_UNIQNAME1( CEGProtect_, name ) =	\
	{	\
		0x51, /* Push ECX */ \
		0xB8, /* mov eax, offset Steamworks_VirtualFunctionCheck */ \
		(void*)Steamworks_VirtualFunctionCheck, \
		0xFF, /* CALL */ \
		0xD0, /* mod r/M - Call through EAX */ \
		0x59, /* pop ECX */	\
		0xff, /* jmp - partial opcode */	\
		0xe0,  /* jmp eax - full opcode */	\
		0xcc, /* int3's */ \
		(void*) CEG_UNIQNAME1( CEGThunk_Specification_, name)	\
	} ; \
	CEG_ForceReference( CEG_UNIQNAME1( CEGProtect_, name ),CEG_UNIQNAME1( CEGThunk_Specification_, name )  )
#else
//
//	we no longer support CEG_Protect_Virtual_Function3 in SDK's produced after October 2010.
//
#define	CEG_Protect_Virtual_Function3( name ) \
	__pragma( message( __FILE__ "(" CEG_LINE_NUMBER(__LINE__) ") : CEG_Protect_Virtual_Function3 has been retired and can no longer be used! - use CEG_Protect_Member_Function2!") ) 
#endif



#if	defined(CEG_OLD_SDK_SUPPORT)
//
//	Definition of CEG_Protect_Member_Function removed !
//
#else
#define	CEG_Protect_Member_Function( name ) \
	__pragma( message( __FILE__ "(" CEG_LINE_NUMBER(__LINE__) ") : CEG_Protect_Member_Function has been retired and can no longer be used! - use CEG_Protect_Member_Function2!") ) 
#endif

//
//	CEG_Protect_Member_Function( name ) 
//
//	This macro supercedes CEG_Protect_Virtual_Function3( name ) - 
//
//	It's principle advantage is that it emits a thunk that will be incorporated into the 
//	body of the executable, whereas CEG_Protect_Virtual_Function3() caused all of its thunks to 
//	be located together within the binary.   This macro will actually emit two thunks, to 
//	provide the necessary information on how to update the binary, but only one will actually 
//	ever be executed.  The second thunk will be modified to provide a decoy.
//


#define	CEG_Protect_Member_Function2( name ) 	\
	__pragma( section(CEG_THUNK_STRINGS, read, execute )) \
	static const char	CEG_UNIQNAME1( CEGThunk_Specification_, name )[] = __FUNCDNAME__ ; \
	/* We use extern C so that CEG_UNIQNAME3 can generate the correct symbol in the pragma(comment)) step below */ \
	/* The linker will use this section information to place this next to other CEG_Protect_Function records in the final image!*/ \
	__pragma( section(CEG_TEXT_SECTION, read, execute) )	\
	/* The CEG_TEXT_SECTION will be changed by mingle to .text and this thunk will be mixed into the rest of the binary */ \
	static __declspec(align(16))	__declspec(allocate(CEG_TEXT_SECTION)) const	CEG_Protection_Function2 	CEG_UNIQNAME1( CEGProtect2_, name ) =	\
	{	\
		0x55,			/* push ebp */	\
		0x8b, 0xec,		/* mov	ebp, esp */	\
		0x57,			/* push edi */ \
		0x8b, 0xf9,		/* mov	edi, ecx */	\
		0xe8,			/* call */	\
		(void*)CEG_UNIQNAME1( CEGThunk_Specification_, name), \
		0x8b, 0xc7,		/* mov	eax, edi */	\
		0x5f,			/* pop  edi */ \
		0x8b, 0xe5,		/* mov	esp, ebp */	\
		0x5d,			/* pop	ebp */	\
		0xc3,			/* ret 0 */	\
		0xcc, 0xcc,		/* int 3 - pad */	\
		0xcc, 0xcc,	0xcc, 0xcc, /* int 3 - pad */	\
		0xcc, 0xcc,	0xcc, 0xcc, /* int 3 - pad */	\
		0xcc, 0xcc,	0xcc, 0xcc, /* int 3 - pad */	\
		0xcc, 0xcc,	0xcc, 0xcc, /* int 3 - pad */	\
		0xcc, 0xcc,	0xcc, 0xcc, /* int 3 - pad */	\
		0xcc, 0xcc,	0xcc, 0xcc, /* int 3 - pad */	\
		0xcc, 0xcc,	0xcc, 0xcc, /* int 3 - pad */	\
	} ; \
	__pragma( section(CEG_INDIRECT_V2_THUNKS, read, execute) )	\
	/* The selectany allows you to define this multiple times, align(16) takes care of debug builds that aren't packed properly otherwise */ \
	/* The allocate(CEG_INDIRECT_THUNKS) ensures this winds up with other similar symbols in the final image!*/ \
	static __declspec(align(16)) __declspec(allocate(CEG_INDIRECT_V2_THUNKS))	const	CEG_ThunkSpec_V2	CEG_UNIQNAME1( CEGThunk_Ref_, name ) = \
	{	\
		0xb8, /* Meaningless constant, selected so mingle can recognize this thunk!*/ \
		0x0,	\
		0xe8,	\
		static_cast<DWORD>(reinterpret_cast<DWORD_PTR>((void*)Steamworks_VirtualFunctionCheck)), \
		0xe8,	\
		static_cast<DWORD>(reinterpret_cast<DWORD_PTR>((void*) &CEG_UNIQNAME1( CEGProtect2_, name ))), /* This refers to the real thunk that will be executed !*/	\
		0xc3	\
	} ; \
	class	CEG_UNIQNAME1( CEG_ForceRefClass_, name ) : public I_CEG_ForceReference_Interface { \
		const CEG_Protection_Thunk*	ReferencingFunction( unsigned index ) {		\
				if( index==0 ) return  (CEG_Protection_Thunk*)&(&CEG_UNIQNAME1(CEGProtect2_, name))[ 34 * ( __COUNTER__ + 2 ) ] ; \
				else if( index==1 ) return	&(reinterpret_cast<const CEG_Protection_Thunk*>(&CEG_UNIQNAME1( CEGThunk_Specification_, name )))[ ( __COUNTER__ + 29 ) * __COUNTER__ ]  ;  \
				else if( index==2 ) return	(CEG_Protection_Thunk*)&(&CEG_UNIQNAME1( CEGThunk_Ref_, name ))[( __COUNTER__ + 7 ) * __COUNTER__  * 31 ] ; \
				return	NULL ; \
		} \
	}	CEG_UNIQNAME1( CEG_ForceRefClass_Instance_, name ) ; \
	CEG_ForceReference( & CEG_UNIQNAME1( CEG_ForceRefClass_Instance_, name ) ) 


//
//	The flowing three macros :
//		CEG_Define_Constant_Function( name, value ), 
//		CEG_Declare_Constant_Function( name ), 
//		CEG_GetConstantValue( name ) 
//
//	Operate together to provide another CEG mechanism for protecting your binary.
//
//	Example usage : 
//	
//	header.h : 
//  /* macro is at File Scope !*/
//	CEG_Declare_Constant_Function( ZombiesPerSecond ) ; 
//
//	main.cpp : 
//	/* macro is at File Scope !*/
//	CEG_Define_Constant_Function( ZombiesPerSecond, 17 ) ; 
//
//	zombies.cpp : 
//	/* CEG_GetConstantValue( ZombiesPerSecond ) must be used within a  function !*/
//
//	void
//	ClockTick() 
//	{
//		if( ElapsedTime > 1 ) /* Has 1 second passed ? */
//		{
//			DWORD	cZombies = CEG_GetConstantValue( ZombiesPerSecond ) ; 
//			for( DWORD i=0; i<cZombies; ++i ) 
//			{
//				/* Create a Zombie !*/
//			}
//		}
//	}
//
//	Explanation : 
//
//	CEG_Define_Constant_Fucntion( ZombiesPerSecond, 17 ) defines a function 
//	that will return 17 (as a DWORD) every time it is called, IF your executable
//	has not been tampered with, or copied.   This function must NOT be inlined, 
//	when your game is CEG'd, the code bytes of the function will be modified.
//	Putting the Definition in the same file as the usage may allow aggressive compiler 
//	settings to inline some usages of the function - we recommend that the definition 
//	never appear with the usage.
//
//	CEG_Declare_Constant_Function( ZombiesPerSecond ) generates an extern declaration
//	of this function.
//
//	CEG_GetConstantValue( ZombiesPerSecond ) calls the function defined by 
//	CEG_Define_Constant_Function() and declared by CEG_Declare_Constant_Function().
//
//	How it Works : 
//	
//	This mechanism is very similar to that provided by CEG_Protect_Member_Function()
//	The CEG code will compute checksums over your executing image, and these checksums 
//	will come to the result specified in the CEG_Declare_Constant_Function() if the 
//	image has not been tampered with.   If a hacker has tampered, this will return a 
//	random number.    By choosing appropriate constants, your game may be rendered 
//	unplayable, although CEG will not crash the game.
//
//	Recommendation : 
//
//	This CEG functionality degrades the game when the game is tampered with.
//	It should be used in conjunction with all the other CEG mechanisms.
//	The other CEG mechanisms will immediately crash the game when tampered, 
//	which makes these mechanisms easy to identify in support calls, online forums etc...
//
//	Make sure you include a small number of Steamworks_TestSecretAlways() call 
//	during the start/load of the game.  These will catch Casual Piracy.
//	The game degradation caused through this the CEG_Define_Constant_Function() is 
//	directed at sophisticaed pirates, who will have a hard time tracking 
//	down the results of their modifications of the game image.
//
//	IMPORTANT NOTE ABOUT ZERO !
//
//	Don't use :
//	CEG_Define_Constant_Function( Zero, 0 ) 
//	or : 
//	CEG_Define_ConstantFloat_Function( FloatZero, 0.0f ) 
//
//	The .obj and .exe parsing mechanisms assume 0 (also known as NULL) is an unbound 
//	usage - and the resulting calls to CEG_GetConstantValue() will not return 0 (zero)
//
//
#if	defined(CEG_OLD_SDK_SUPPORT)
#define	CEG_Define_Constant_Function( name, value )		\
	extern	DWORD	__cdecl	CEG_UNIQNAME1( CEG_ConstantValue_, name )( void ) ; \
	__pragma( section(CEG_CONST_THUNKS, read, execute) ) \
	static	__declspec(align(16))	__declspec(allocate(CEG_CONST_THUNKS))	const	CEG_ConstValue_Thunk	CEG_UNIQNAME1( CEGConstant_Specification_, name ) = \
		{	\
			0xDE, /* Meaningless constant, selected so mingle can recognize this thunk!*/ \
			0xAD, /* Another meaningless constant !*/ \
			(void*)Steamworks_ComputeDwordValue, \
			0xFF, /* CALL */ \
			0xD0, /* mod r/M - Call through EAX */ \
			value,	\
			(void*) &CEG_UNIQNAME1( CEG_ConstantValue_, name ) /* This refers to the real thunk that will be executed !*/	\
		} ; \
	__pragma( code_seg(push, CEG_CONST_SECTION) )	\
	__declspec(naked)	 	\
	DWORD	__cdecl	CEG_UNIQNAME1( CEG_ConstantValue_, name )( void )		\
	{	\
		__asm	{	\
			__asm	mov	eax, offset CEG_UNIQNAME1( CEGConstant_Specification_, name )	\
			__asm	call	eax	\
			__asm	ret	\
		}	\
	}	\
	__pragma( code_seg(pop) ) 
#else
#define	CEG_Define_Constant_Function( name, value )		\
	__pragma( message( __FILE__ "(" CEG_LINE_NUMBER(__LINE__) ") : CEG_Defined_Constant_Function has been retired and can no longer be used! - use CEG_Define_Constant_Function2!") ) 
#endif

#define	CEG_Define_Constant_Function2( name, value )	\
	extern	DWORD	__cdecl	CEG_UNIQNAME1( CEG_ConstantValue_, name )( void ) ; \
	__pragma( section(CEG_CONST_V2_THUNKS, read, execute) )	\
	__pragma( code_seg(push, CEG_CONST_V2_THUNKS) )		\
	static	void		__declspec(naked)	CEG_UNIQNAME1( CEGConstant_Specification_, name ) ()	{	\
		__asm	{	\
			__asm	mov		ebx,	value	\
			__asm	call	Steamworks_ComputeDwordValue	\
			__asm	call	CEG_UNIQNAME1( CEG_ConstantValue_, name )	\
			__asm	ret	\
		}	\
	}	\
	__pragma( code_seg(pop) )	\
	__pragma( code_seg(push, CEG_CONST_SECTION) )	\
	__declspec(naked)	\
	DWORD	__cdecl	CEG_UNIQNAME1( CEG_ConstantValue_, name )( void )		\
	{	\
		__asm	{	\
			__asm	call	CEG_UNIQNAME1( CEGConstant_Specification_, name )	\
			__asm	ret	\
			__asm	int 3 /* PAD to 16 bytes for the benefit of simpler processing in mingle!*/ \
			__asm	int 3 \
			__asm	int 3 \
			__asm	int 3 \
			__asm	int 3 \
			__asm	int 3 \
			__asm	int 3 \
			__asm	int 3 \
			__asm	int 3 \
			__asm	int 3 \
		}	\
	}	\
	__pragma( code_seg(pop) ) 



#define	CEG_Declare_Constant_Function( name ) \
	extern	DWORD	__cdecl	CEG_UNIQNAME1( CEG_ConstantValue_, name )() 

#define	CEG_GetConstantValue( name )	\
	CEG_UNIQNAME1( CEG_ConstantValue_, name )()

//
//	Similar to CEG_Define_Constant_Function() - however we provide the ability 
//	to retrieve floating point types.
//	
//	We are relying on the fact that the CEG_ConstFloatValue_Thunk and the CEG_ConstantValue_Thunk 
//	have identical layouts, as the float and DWORD types are both 32 bit quantities.
//
//
#if	defined(CEG_OLD_SDK_SUPPORT)
#define	CEG_Define_ConstantFloat_Function( name, value )		\
	extern	float	__cdecl	CEG_UNIQNAME1( CEG_ConstantValue_, name )( void ) ; \
	__pragma( section(CEG_CONST_THUNKS, read, execute) ) \
	static	__declspec(align(16))	__declspec(allocate(CEG_CONST_THUNKS))	const	CEG_ConstFloatValue_Thunk	CEG_UNIQNAME1( CEGConstant_Specification_, name ) = \
		{	\
			0xDE, /* Meaningless constant, selected so mingle can recognize this thunk!*/ \
			0xAD, /* Another meaningless constant !*/ \
			(void*)Steamworks_ComputeDwordValue, \
			0xFF, /* CALL */ \
			0xD0, /* mod r/M - Call through EAX */ \
			/* NOTE : This will generate compiler errors if float's are not 32 bits for whatever reason!*/ \
			sizeof( float[sizeof(DWORD)==sizeof(float)] ) == sizeof(DWORD) ? value : 0,	\
			(void*) &CEG_UNIQNAME1( CEG_ConstantValue_, name ) /* This refers to the real thunk that will be executed !*/	\
		} ; \
	__pragma( code_seg(push, CEG_CONST_SECTION) )	\
	__declspec(naked)	 	\
	float	__cdecl	CEG_UNIQNAME1( CEG_ConstantValue_, name )( void )		\
	{	\
		/* NOTE - This function must fit in 16 bytes, and must be modified the same way as CEG_DefineConstant_Function ! */ \
		__asm	{	\
			/* SUPERCRITICAL - this must be the same first instruction as defined by */ \
			/* ths CEG_DefineConstant_Function() macro, as both functions will be modified the same way when CEG'ing */ \
			__asm	mov	eax, offset CEG_UNIQNAME1( CEGConstant_Specification_, name )	\
			__asm	call	eax	\
			__asm	mov	$[esp]-4, eax	\
			__asm	fld $[esp]-4	\
			__asm	ret	\
			__asm	int 3 /* PAD to 16 bytes !*/ \
		}	\
	}	\
	__pragma( code_seg(pop) ) 
#else
#define	CEG_Define_ConstantFloat_Function( name, value )		\
	__pragma( message( __FILE__ "(" CEG_LINE_NUMBER(__LINE__) ") : CEG_Defined_Constant_Function has been retired and can no longer be used! - use CEG_Define_Constant_Function2!") ) 
#endif


#define	CEG_Define_ConstantFloat_Function2( name, value )	\
	extern	float	__cdecl	CEG_UNIQNAME1( CEG_ConstantValue_, name )( void ) ; \
	__pragma( section(CEG_CONST_V2_THUNKS, read, execute) )	\
	static	__declspec(align(16))	__declspec(allocate(CEG_CONST_V2_THUNKS))	const	CEG_ThunkSpec_V2_float	CEG_UNIQNAME1( CEGConstant_Specification_, name ) = \
		{	\
			0xBB,	\
			value,	\
			0xe8,	\
			(void*)Steamworks_ComputeDwordValue, \
			0xe8,	\
			(void*) &CEG_UNIQNAME1( CEG_ConstantValue_, name ), /* This refers to the real thunk that will be executed !*/	\
			0xc3	\
		} ; \
	__pragma( code_seg(push, CEG_CONST_FLOAT_SECTION) )	\
	__declspec(naked)	\
	float	__cdecl	CEG_UNIQNAME1( CEG_ConstantValue_, name )( void )		\
	{	\
		__asm	{	\
			/* We assemble a mov here - but mingle will change this to correct code !*/ \
			__asm	mov CEG_UNIQNAME1( CEGConstant_Specification_, name ), eax	\
			__asm	mov	$[esp]-4, eax	\
			__asm	fld $[esp]-4	\
			__asm	ret	\
			__asm	int 3	\
			__asm	int 3 /* PAD to 16 bytes for the benefit of mingle!*/ \
		}	\
	}	\
	__pragma( code_seg(pop) ) 

#define	CEG_Declare_ConstantFloat_Function( name ) \
	extern	float	__cdecl	CEG_UNIQNAME1( CEG_ConstantValue_, name )() 


//////////////////////////////////////////////////////////////
//
//	Reference Macros !
//	
//	These macro's instantiate several CEG data structures as the CEG tools 
//	(mingle.exe and drmpe.exe) will see them in .obj and .exe files.
//
//	

#define	CEG_Indirect_V2_Thunk_Reference( name ) \
	CEG_ThunkSpec_V2 	name =	\
	{	\
		0xb8,	\
		0x0, \
		0xe8, /* CALL */ \
		0x0,	\
		0xe8, /* int3's */ \
		0,	\
		0xC3 /* ret ! */	\
	} 

#define	CEG_ConstValue_V2_Thunk_Reference( name )	\
	CEG_ThunkSpec_V2 	name =	\
	{	\
		0xbb,	\
		0,		\
		0xe8, /* CALL */	\
		0x0,	\
		0xe8, /* int3's */	\
		0, 	\
		0xC3 /* ret ! */	\
	} 


#define	CEG_Cegtxt_V2_Thunk_Reference( name ) 	\
	CEG_Protection_Function2 	name =	\
	{	\
		0x55,			/* push ebp */	\
		0x8b, 0xec,		/* mov	ebp, esp */	\
		0x57,			/* push edi */ \
		0x8b, 0xf9,		/* mov	edi, ecx */	\
		0xe8,			/* call */	\
		NULL, \
		0x8b, 0xc7,		/* mov	eax, edi */	\
		0x5f,			/* pop edi */ \
		0x8b, 0xe5,		/* mov	esp, ebp */	\
		0x5d,			/* pop	ebp */	\
		0xc3,			/* ret 0 */	\
		0xcc, 0xcc, /* int 3 - pad */	\
		0xcc, 0xcc,	0xcc, 0xcc, /* int 3 - pad */	\
		0xcc, 0xcc,	0xcc, 0xcc, /* int 3 - pad */	\
		0xcc, 0xcc,	0xcc, 0xcc, /* int 3 - pad */	\
	} 

#define	CEG_ConstValue_V2_Function_Reference( name ) \
	CEG_ConstantValue_FunctionV2	name	=	\
		{	\
			0xe8,	/* mov EAX, imm32 */	\
			NULL,	/* A function pointer will be here */ \
			0xC3,	/* ret */ \
			0xCC,	/* int 3 */	\
			{	0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC }	/* Int3 padding */ \
		}

#define	CEG_ConstFloatValue_V2_Function_Reference( name ) \
	CEG_ConstantFloatValue_FunctionV2	name	=	\
		{	\
			0xe8,	/* mov EAX, imm32 */	\
			NULL,	/* A function pointer will be here */ \
			0x89, 0x44, 0x24, 0xfc, \
			0xd9, 0x44, 0x24, 0xfc,	\
			0xC3, 	\
			0xCC,	/* int3 pad */	\
			0xCC	/* int3 pad */	\
		}

#if	defined(CEG_OLD_SDK_SUPPORT)
#define	CEG_Protect_Member_Function_Reference( name ) 	\
	CEG_Protection_Thunk 	name =	\
	{	\
		0xBE, /* Arbitrary byte !*/ \
		0xEF, /* Another arbitrary byte */ \
		(void*)NULL, \
		0xFF, /* CALL */ \
		0xD0, /* mod r/M - Call through EAX */ \
		0x59, /* pop ECX */	\
		0xff, /* jmp - partial opcode */	\
		0xe0,  /* jmp eax - full opcode */	\
		0xcc, /* int3's */ \
		(void*)NULL	\
	} ; 
#else
#define	CEG_Protect_Member_Function_Reference( name ) \
	__pragma( message( __FILE__ "(" CEG_LINE_NUMBER(__LINE__) ") : CEG_Protect_Member_Function_Reference has been retired !") ) 
#endif
	
#define	CEG_ProtectedFunction_Reference( name ) \
	CEGProtectedFunction	name = {	\
		CEG_PROTECT_SIGNATURE,			\
		sizeof(CEGProtectedFunction),	\
		NULL,							\
		NULL							\
	}

#if	defined(CEG_OLD_SDK_SUPPORT)
#define	CEG_Protect_Virtual_Function_Reference( name ) 	\
	CEG_Protection_Thunk 	name =	\
	{	\
		0x51, /* Push ECX */ \
		0xB8, /* mov eax, offset Steamworks_VirtualFunctionCheck */ \
		(void*)NULL, \
		0xFF, /* CALL */ \
		0xD0, /* mod r/M - Call through EAX */ \
		0x59, /* pop ECX */	\
		0xff, /* jmp - partial opcode */	\
		0xe0,  /* jmp eax - full opcode */	\
		0xcc, /* int3's */ \
		(void*)NULL	\
	}
#else
#define	CEG_Protect_Virtual_Function_Reference( name ) \
	__pragma( message( __FILE__ "(" CEG_LINE_NUMBER(__LINE__) ") : CEG_Protect_Virtual_Function_Reference has been retired !") ) 
#endif

#if	defined(CEG_OLD_SDK_SUPPORT)
#define	CEG_Indirect_Thunk_Reference( name ) 	\
	CEG_Protection_Thunk 	name =	\
	{	\
		0xBE, /* Push ECX */ \
		0xEF, /* mov eax, offset Steamworks_VirtualFunctionCheck */ \
		(void*)NULL, \
		0xFF, /* CALL */ \
		0xD0, /* mod r/M - Call through EAX */ \
		0x59, /* pop ECX */	\
		0xff, /* jmp - partial opcode */	\
		0xe0,  /* jmp eax - full opcode */	\
		0xcc, /* int3's */ \
		(void*)NULL	\
	} 
#else
#define	CEG_Indirect_Thunk_Reference( name ) \
	__pragma( message( __FILE__ "(" CEG_LINE_NUMBER(__LINE__) ") : CEG_Indirect_Thunk_Reference has been retired !") ) 
#endif

#if	defined(CEG_OLD_SDK_SUPPORT)
#define	CEG_Cegtxt_Thunk_Reference( name ) 	\
	CEG_Protection_Thunk 	name =	\
	{	\
		0x51, /* Push ECX */ \
		0xB8, /* mov eax, offset Steamworks_VirtualFunctionCheck */ \
		(void*)NULL, \
		0xFF, /* CALL */ \
		0xD0, /* mod r/M - Call through EAX */ \
		0x59, /* pop ECX */	\
		0xff, /* jmp - partial opcode */	\
		0xe0,  /* jmp eax - full opcode */	\
		0xcc, /* int3's */ \
		(void*)0xcccccccccccccccc \
	} 
#else
#define	CEG_Cegtxt_Thunk_Reference( name ) \
	__pragma( message( __FILE__ "(" CEG_LINE_NUMBER(__LINE__) ") : CEG_Cegtxt_Thunk_Reference has been retired !") ) 
#endif

#if	defined(CEG_OLD_SDK_SUPPORT)
#define	CEG_ConstValue_Thunk_Reference( name )	\
	CEG_ConstValue_Thunk	name	=	\
		{	\
			0xDE, /* Meaningless constant, selected so mingle can recognize this thunk!*/ \
			0xAD, /* Another meaningless constant !*/ \
			(void*)NULL, \
			0xFF, /* CALL */ \
			0xD0, /* mod r/M - Call through EAX */ \
			0, /* pop ECX */	\
			(void*) 0	/* This refers to the real thunk that will be executed !*/	\
		} ; 
#else
#define	CEG_ConstValue_Thunk_Reference( name ) \
	__pragma( message( __FILE__ "(" CEG_LINE_NUMBER(__LINE__) ") : CEG_ConstValue_Thunk_Reference has been retired !") ) 
#endif

#if	defined(CEG_OLD_SDK_SUPPORT)
#define	CEG_ConstValue_Function_Reference( name ) \
	CEG_ConstValue_Function	name	=	\
		{	\
			0xB8,	/* mov EAX, imm32 */	\
			NULL,	/* A function pointer will be here */ \
			0xFF,	/* call eax */	\
			0xD0,	/* ceal eax mod r/m byte */ \
			0xC3,	/* ret */ \
			{	0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, }	/* Int3 padding */ \
		}
#else
#define	CEG_ConstValue_Function_Reference( name ) \
	__pragma( message( __FILE__ "(" CEG_LINE_NUMBER(__LINE__) ") : CEG_ConstValue_Function_Reference has been retired !") ) 
#endif

#if	defined(CEG_OLD_SDK_SUPPORT)
#define	CEG_ConstFloatValue_Function_Reference( name ) \
	CEG_ConstFloatValue_Function	name	=	\
		{	\
			0xb8,	/* mov EAX, imm32 */	\
			NULL,	/* A function pointer will be here */ \
			0xFF,	/* call eax */	\
			0xD0,	/* ceal eax mod r/m byte */ \
			0x89, 0x44, 0x24, 0xfc, \
			0xd9, 0x44, 0x24, 0xfc,	\
			0xC3	\
		}
#else
#define	CEG_ConstFloatValue_Function_Reference( name ) \
	__pragma( message( __FILE__ "(" CEG_LINE_NUMBER(__LINE__) ") : CEG_ConstFloatValue_Function_Reference has been retired !") ) 
#endif

#define	CEG_PROTECT_START_SIGNATURE	0xCCEEFF11
#define	CEG_PROTECT_END_SIGNATURE	0x11ffeeCC 

//
//	DO NOT REFERENCE 
//
//	We specify these symbols here so that the linker will properly 
//	concatenate the CEG sections together in the final image.
//
//	These symbols are only for use by internal code of the CEG library !
//	
//
extern "C" {
__pragma( section(CEG_SECTION_START_NAME, read, execute) ) 
extern	__declspec(allocate(CEG_SECTION_START_NAME))	const	CEGProtectedFunction	CEG_ProtectionStart ;

__pragma( section(CEG_SECTION_END_NAME, read, execute) ) 
extern	__declspec(allocate(CEG_SECTION_END_NAME))		const	CEGProtectedFunction	CEG_ProtectionEnd ;
}


//#pragma	comment(merge
		
//
//////////////////////////////////////////////////////////////



#endif	// _CEGCLIENT_H_