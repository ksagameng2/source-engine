#pragma once

#if defined( TOMT ) && !defined( __OBJC__ )
#include "tier0/basetypes.h"
#endif

// Crucial: Only include the headers here, NOT the implementation macros
#include "metal-cpp/Foundation/Foundation.hpp"
#include "metal-cpp/Metal/MTLLibrary.hpp"
#include "metal-cpp/QuartzCore/QuartzCore.hpp"
#include "metal-cpp/Metal/Metal.hpp"

class __attribute__((visibility("default"))) MetalRenderer {
public:
    MetalRenderer(void* layer);
    ~MetalRenderer();

    // Initialization & Lifecycle
    bool Initialize();
    void InitializeInitialFrame();
    void Shutdown();

    // Context Accessors
    MTL::Device* GetDevice() const { return _pDevice; }
    MTL::CommandQueue* GetCommandQueue() const { return _pCommandQueue; }

    // Surface Management (Equivalent to swap chain setup)
    void SetupSurface(void* nativeWindowHandle); 
    MTL::CommandBuffer *CommandBuffer();
    void Present(MTL::Texture *surface);

    // Resource Management
    MTL::Buffer *GenBuffer( uint size, MTL::ResourceOptions options );
    void FillBuffer( MTL::Buffer* buffer, uint offset, uint size, const void* data );
    MTL::Texture* NewTexture( MTL::TextureDescriptor* descriptor );
    void BlitBuffer( const MTL::Buffer* src, int sourceOffset, const MTL::Buffer* destinationBuffer, int destinationOffset, int size );
    MTL::Library* CreateShader( const char* source, MTL::CompileOptions *options, NS::Error** errorptr );

private:
    // Core Metal Objects
    MTL::Device*       _pDevice;
    MTL::CommandQueue* _pCommandQueue;
    CA::MetalLayer*    _pMetalLayer;
    MTL::CommandBuffer* _pCmdBuffer;
    
    // Memory Management Helper
    // Since we use metal-cpp, we manually track reference counts.
    void ReleaseResources();

    // Delete copy constructors for safety
    MetalRenderer(const MetalRenderer&) = delete;
    MetalRenderer& operator=(const MetalRenderer&) = delete;
};

extern __attribute__((visibility("default"))) MetalRenderer* g_pMetalRenderer;