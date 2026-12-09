/* Hand-written compile-only Metal declarations (no framework binary needed). */
#pragma once
#include <Foundation/Foundation.h>
#include <IOSurface/IOSurfaceRef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef NSUInteger MTLResourceOptions; typedef NSUInteger MTLTextureUsage;
typedef struct { NSUInteger width, height, depth; } MTLSize;
typedef struct { NSUInteger x, y, z; } MTLOrigin;
typedef struct { MTLOrigin origin; MTLSize size; } MTLRegion;
typedef struct { NSUInteger x, y, width, height; } MTLScissorRect;
typedef struct { double originX, originY, width, height, znear, zfar; } MTLViewport;
typedef struct { double red, green, blue, alpha; } MTLClearColor;
typedef struct { NSUInteger width, height; } MTLSizeAndAlign_unused;
typedef struct { NSUInteger size, align; } MTLSizeAndAlign;
typedef struct { uint8_t red, green, blue, alpha; } MTLTextureSwizzleChannels;
typedef struct { NSUInteger threadgroupsPerGrid_unused; } MTLDispatchThreadgroupsIndirectArguments_unused;
static inline MTLSize MTLSizeMake(NSUInteger w, NSUInteger h, NSUInteger d) { MTLSize s = {w,h,d}; return s; }
static inline MTLOrigin MTLOriginMake(NSUInteger x, NSUInteger y, NSUInteger z) { MTLOrigin o = {x,y,z}; return o; }
static inline MTLRegion MTLRegionMake2D(NSUInteger x, NSUInteger y, NSUInteger w, NSUInteger h) { MTLRegion r = {{x,y,0},{w,h,1}}; return r; }
static inline MTLRegion MTLRegionMake3D(NSUInteger x, NSUInteger y, NSUInteger z, NSUInteger w, NSUInteger h, NSUInteger d) { MTLRegion r = {{x,y,z},{w,h,d}}; return r; }
static inline MTLClearColor MTLClearColorMake(double r, double g, double b, double a) { MTLClearColor c = {r,g,b,a}; return c; }
static inline MTLTextureSwizzleChannels MTLTextureSwizzleChannelsMake(uint8_t r, uint8_t g, uint8_t b, uint8_t a) { MTLTextureSwizzleChannels c = {r,g,b,a}; return c; }

@class MTLTextureDescriptor, MTLRenderPipelineDescriptor, MTLComputePipelineDescriptor, MTLHeapDescriptor;
@class MTLRenderPipelineReflection, MTLComputePipelineReflection, MTLRenderPipelineState, MTLComputePipelineState, MTLLinkedFunctions, MTLStructType, MTLArrayType, MTLPointerType, MTLTextureReferenceType, MTLArgumentEncoder, MTLTexture;
typedef MTLRenderPipelineReflection *MTLAutoreleasedRenderPipelineReflection;
typedef MTLComputePipelineReflection *MTLAutoreleasedComputePipelineReflection;
@class MTLStitchedLibraryDescriptor, MTLFunctionStitchingGraph, MTLFunctionStitchingFunctionNode, MTLTileRenderPipelineDescriptor, MTLSharedEventListener, MTLRenderPipelineColorAttachmentDescriptorArray, MTLRenderPassColorAttachmentDescriptorArray, MTLDepthStencilDescriptor, MTLSamplerDescriptor, MTLVertexDescriptor, MTLRenderPassDescriptor, MTLBinaryArchiveDescriptor;
@class MTLCommandBufferDescriptor, MTLCompileOptions, MTLFunctionDescriptor, MTLFunctionConstantValues, MTLStageInputOutputDescriptor;
@protocol MTLDevice, MTLResource, MTLBuffer, MTLTexture, MTLCommandQueue, MTLCommandBuffer, MTLCommandEncoder, MTLBlitCommandEncoder;
@protocol MTLComputeCommandEncoder, MTLRenderCommandEncoder, MTLParallelRenderCommandEncoder, MTLRenderPipelineState, MTLComputePipelineState;
@protocol MTLLibrary, MTLFunction, MTLBinaryArchive, MTLHeap, MTLFence, MTLEvent, MTLSharedEvent, MTLDrawable, MTLDepthStencilState;
@protocol MTLSamplerState, MTLArgumentEncoder, MTLResourceStateCommandEncoder, MTLAccelerationStructureCommandEncoder;
#define MTL_EXPORT extern
MTL_EXPORT id<MTLDevice> MTLCreateSystemDefaultDevice(void);
MTL_EXPORT NSArray *MTLCopyAllDevices(void);
MTL_EXPORT id MTLCopyDeviceForRegistryID(uint64_t registryID);
MTL_EXPORT NSString *const MTLLibraryErrorDomain;
typedef NS_ENUM(NSUInteger, MTLLibraryError) { MTLLibraryErrorUnsupported = 1, MTLLibraryErrorInternal = 2, MTLLibraryErrorCompileFailure = 3, MTLLibraryErrorCompileWarning = 4, MTLLibraryErrorFunctionNotFound = 5, MTLLibraryErrorFileNotFound = 6 };
typedef NS_ENUM(NSUInteger, MTLCommandBufferErrorCode_unused) { MTLCommandBufferErrorCodeNone_unused = 0 };
MTL_EXPORT NSString *const MTLCommandBufferErrorDomain;
MTL_EXPORT NSString *const MTLCompileTimeErrorDomain;

typedef NS_ENUM(NSUInteger, MTLPixelFormat) {
 MTLPixelFormatInvalid = 0,
 MTLPixelFormatA8Unorm = 1,
 MTLPixelFormatR8Unorm = 10,
 MTLPixelFormatR8Unorm_sRGB = 11,
 MTLPixelFormatR8Snorm = 12,
 MTLPixelFormatR8Uint = 13,
 MTLPixelFormatR8Sint = 14,
 MTLPixelFormatR16Unorm = 20,
 MTLPixelFormatR16Snorm = 22,
 MTLPixelFormatR16Uint = 23,
 MTLPixelFormatR16Sint = 24,
 MTLPixelFormatR16Float = 25,
 MTLPixelFormatRG8Unorm = 30,
 MTLPixelFormatRG8Unorm_sRGB = 31,
 MTLPixelFormatRG8Snorm = 32,
 MTLPixelFormatRG8Uint = 33,
 MTLPixelFormatRG8Sint = 34,
 MTLPixelFormatB5G6R5Unorm = 40,
 MTLPixelFormatA1BGR5Unorm = 41,
 MTLPixelFormatABGR4Unorm = 42,
 MTLPixelFormatBGR5A1Unorm = 43,
 MTLPixelFormatR32Uint = 53,
 MTLPixelFormatR32Sint = 54,
 MTLPixelFormatR32Float = 55,
 MTLPixelFormatRG16Unorm = 60,
 MTLPixelFormatRG16Snorm = 62,
 MTLPixelFormatRG16Uint = 63,
 MTLPixelFormatRG16Sint = 64,
 MTLPixelFormatRG16Float = 65,
 MTLPixelFormatRGBA8Unorm = 70,
 MTLPixelFormatRGBA8Unorm_sRGB = 71,
 MTLPixelFormatRGBA8Snorm = 72,
 MTLPixelFormatRGBA8Uint = 73,
 MTLPixelFormatRGBA8Sint = 74,
 MTLPixelFormatBGRA8Unorm = 80,
 MTLPixelFormatBGRA8Unorm_sRGB = 81,
 MTLPixelFormatRGB10A2Unorm = 90,
 MTLPixelFormatRGB10A2Uint = 91,
 MTLPixelFormatRG11B10Float = 92,
 MTLPixelFormatRGB9E5Float = 93,
 MTLPixelFormatBGR10A2Unorm = 94,
 MTLPixelFormatBGR10_XR = 554,
 MTLPixelFormatBGR10_XR_sRGB = 555,
 MTLPixelFormatRG32Uint = 103,
 MTLPixelFormatRG32Sint = 104,
 MTLPixelFormatRG32Float = 105,
 MTLPixelFormatRGBA16Unorm = 110,
 MTLPixelFormatRGBA16Snorm = 112,
 MTLPixelFormatRGBA16Uint = 113,
 MTLPixelFormatRGBA16Sint = 114,
 MTLPixelFormatRGBA16Float = 115,
 MTLPixelFormatBGRA10_XR = 552,
 MTLPixelFormatBGRA10_XR_sRGB = 553,
 MTLPixelFormatRGBA32Uint = 123,
 MTLPixelFormatRGBA32Sint = 124,
 MTLPixelFormatRGBA32Float = 125,
 MTLPixelFormatBC1_RGBA = 130,
 MTLPixelFormatBC1_RGBA_sRGB = 131,
 MTLPixelFormatBC2_RGBA = 132,
 MTLPixelFormatBC2_RGBA_sRGB = 133,
 MTLPixelFormatBC3_RGBA = 134,
 MTLPixelFormatBC3_RGBA_sRGB = 135,
 MTLPixelFormatBC4_RUnorm = 140,
 MTLPixelFormatBC4_RSnorm = 141,
 MTLPixelFormatBC5_RGUnorm = 142,
 MTLPixelFormatBC5_RGSnorm = 143,
 MTLPixelFormatBC6H_RGBFloat = 150,
 MTLPixelFormatBC6H_RGBUfloat = 151,
 MTLPixelFormatBC7_RGBAUnorm = 152,
 MTLPixelFormatBC7_RGBAUnorm_sRGB = 153,
 MTLPixelFormatPVRTC_RGB_2BPP = 160,
 MTLPixelFormatPVRTC_RGB_2BPP_sRGB = 161,
 MTLPixelFormatPVRTC_RGB_4BPP = 162,
 MTLPixelFormatPVRTC_RGB_4BPP_sRGB = 163,
 MTLPixelFormatPVRTC_RGBA_2BPP = 164,
 MTLPixelFormatPVRTC_RGBA_2BPP_sRGB = 165,
 MTLPixelFormatPVRTC_RGBA_4BPP = 166,
 MTLPixelFormatPVRTC_RGBA_4BPP_sRGB = 167,
 MTLPixelFormatEAC_R11Unorm = 170,
 MTLPixelFormatEAC_R11Snorm = 172,
 MTLPixelFormatEAC_RG11Unorm = 174,
 MTLPixelFormatEAC_RG11Snorm = 176,
 MTLPixelFormatEAC_RGBA8 = 178,
 MTLPixelFormatEAC_RGBA8_sRGB = 179,
 MTLPixelFormatETC2_RGB8 = 180,
 MTLPixelFormatETC2_RGB8_sRGB = 181,
 MTLPixelFormatETC2_RGB8A1 = 182,
 MTLPixelFormatETC2_RGB8A1_sRGB = 183,
 MTLPixelFormatASTC_4x4_sRGB = 186,
 MTLPixelFormatASTC_5x4_sRGB = 187,
 MTLPixelFormatASTC_5x5_sRGB = 188,
 MTLPixelFormatASTC_6x5_sRGB = 189,
 MTLPixelFormatASTC_6x6_sRGB = 190,
 MTLPixelFormatASTC_8x5_sRGB = 192,
 MTLPixelFormatASTC_8x6_sRGB = 193,
 MTLPixelFormatASTC_8x8_sRGB = 194,
 MTLPixelFormatASTC_10x5_sRGB = 195,
 MTLPixelFormatASTC_10x6_sRGB = 196,
 MTLPixelFormatASTC_10x8_sRGB = 197,
 MTLPixelFormatASTC_10x10_sRGB = 198,
 MTLPixelFormatASTC_12x10_sRGB = 199,
 MTLPixelFormatASTC_12x12_sRGB = 200,
 MTLPixelFormatASTC_4x4_LDR = 204,
 MTLPixelFormatASTC_5x4_LDR = 205,
 MTLPixelFormatASTC_5x5_LDR = 206,
 MTLPixelFormatASTC_6x5_LDR = 207,
 MTLPixelFormatASTC_6x6_LDR = 208,
 MTLPixelFormatASTC_8x5_LDR = 210,
 MTLPixelFormatASTC_8x6_LDR = 211,
 MTLPixelFormatASTC_8x8_LDR = 212,
 MTLPixelFormatASTC_10x5_LDR = 213,
 MTLPixelFormatASTC_10x6_LDR = 214,
 MTLPixelFormatASTC_10x8_LDR = 215,
 MTLPixelFormatASTC_10x10_LDR = 216,
 MTLPixelFormatASTC_12x10_LDR = 217,
 MTLPixelFormatASTC_12x12_LDR = 218,
 MTLPixelFormatASTC_4x4_HDR = 222,
 MTLPixelFormatASTC_5x4_HDR = 223,
 MTLPixelFormatASTC_5x5_HDR = 224,
 MTLPixelFormatASTC_6x5_HDR = 225,
 MTLPixelFormatASTC_6x6_HDR = 226,
 MTLPixelFormatASTC_8x5_HDR = 228,
 MTLPixelFormatASTC_8x6_HDR = 229,
 MTLPixelFormatASTC_8x8_HDR = 230,
 MTLPixelFormatASTC_10x5_HDR = 231,
 MTLPixelFormatASTC_10x6_HDR = 232,
 MTLPixelFormatASTC_10x8_HDR = 233,
 MTLPixelFormatASTC_10x10_HDR = 234,
 MTLPixelFormatASTC_12x10_HDR = 235,
 MTLPixelFormatASTC_12x12_HDR = 236,
 MTLPixelFormatGBGR422 = 240,
 MTLPixelFormatBGRG422 = 241,
 MTLPixelFormatDepth16Unorm = 250,
 MTLPixelFormatDepth32Float = 252,
 MTLPixelFormatStencil8 = 253,
 MTLPixelFormatDepth24Unorm_Stencil8 = 255,
 MTLPixelFormatDepth32Float_Stencil8 = 260,
 MTLPixelFormatX32_Stencil8 = 261,
 MTLPixelFormatX24_Stencil8 = 262
};
typedef NS_ENUM(NSUInteger, MTLTextureType) {
 MTLTextureType1D = 0, MTLTextureType1DArray = 1, MTLTextureType2D = 2, MTLTextureType2DArray = 3, MTLTextureType2DMultisample = 4,
 MTLTextureTypeCube = 5, MTLTextureTypeCubeArray = 6, MTLTextureType3D = 7, MTLTextureType2DMultisampleArray = 8, MTLTextureTypeTextureBuffer = 9
};
typedef NS_ENUM(NSUInteger, MTLStorageMode) { MTLStorageModeShared = 0, MTLStorageModeManaged = 1, MTLStorageModePrivate = 2, MTLStorageModeMemoryless = 3 };
typedef NS_ENUM(NSUInteger, MTLCPUCacheMode) { MTLCPUCacheModeDefaultCache = 0, MTLCPUCacheModeWriteCombined = 1 };
typedef NS_ENUM(NSUInteger, MTLHazardTrackingMode) { MTLHazardTrackingModeDefault = 0, MTLHazardTrackingModeUntracked = 1, MTLHazardTrackingModeTracked = 2 };
typedef NS_ENUM(NSUInteger, MTLPurgeableState) { MTLPurgeableStateKeepCurrent = 1, MTLPurgeableStateNonVolatile = 2, MTLPurgeableStateVolatile = 3, MTLPurgeableStateEmpty = 4 };
typedef NS_ENUM(NSUInteger, MTLPrimitiveType) { MTLPrimitiveTypePoint = 0, MTLPrimitiveTypeLine = 1, MTLPrimitiveTypeLineStrip = 2, MTLPrimitiveTypeTriangle = 3, MTLPrimitiveTypeTriangleStrip = 4 };
typedef NS_ENUM(NSUInteger, MTLIndexType) { MTLIndexTypeUInt16 = 0, MTLIndexTypeUInt32 = 1 };
typedef NS_ENUM(NSUInteger, MTLDataType) {
 MTLDataTypeNone = 0, MTLDataTypeStruct = 1, MTLDataTypeArray = 2, MTLDataTypePointer = 3, MTLDataTypeTexture = 58, MTLDataTypeSampler = 59,
 MTLDataTypeChar = 45, MTLDataTypeUChar = 46, MTLDataTypeShort = 47, MTLDataTypeUShort = 48, MTLDataTypeInt = 29, MTLDataTypeUInt = 30,
 MTLDataTypeFloat = 3, MTLDataTypeHalf = 16, MTLDataTypeBool = 53, MTLDataTypeLong = 51, MTLDataTypeULong = 52
};
typedef NS_ENUM(NSUInteger, MTLFunctionType) { MTLFunctionTypeVertex = 1, MTLFunctionTypeFragment = 2, MTLFunctionTypeKernel = 3, MTLFunctionTypeVisible = 5, MTLFunctionTypeIntersection = 6 };
typedef NS_ENUM(NSUInteger, MTLBindingAccess) { MTLBindingAccessReadOnly = 0, MTLBindingAccessReadWrite = 1, MTLBindingAccessWriteOnly = 2 };
typedef NS_ENUM(NSUInteger, MTLResourceUsage) { MTLResourceUsageRead = 1, MTLResourceUsageWrite = 2, MTLResourceUsageSample = 4 };
typedef NS_ENUM(NSUInteger, MTLRenderStages) { MTLRenderStageVertex = 1, MTLRenderStageFragment = 2, MTLRenderStageTile = 4, MTLRenderStageObject = 8, MTLRenderStageMesh = 16 };
typedef NS_ENUM(NSUInteger, MTLPipelineOption) { MTLPipelineOptionNone = 0, MTLPipelineOptionArgumentInfo = 1, MTLPipelineOptionBufferTypeInfo = 2, MTLPipelineOptionFailOnBinaryArchiveMiss = 4 };
typedef NS_ENUM(NSUInteger, MTLCommandBufferStatus) { MTLCommandBufferStatusNotEnqueued = 0, MTLCommandBufferStatusEnqueued = 1, MTLCommandBufferStatusCommitted = 2, MTLCommandBufferStatusScheduled = 3, MTLCommandBufferStatusCompleted = 4, MTLCommandBufferStatusError = 5 };
typedef NS_ENUM(NSUInteger, MTLCommandBufferError) { MTLCommandBufferErrorNone = 0, MTLCommandBufferErrorInternal = 1, MTLCommandBufferErrorTimeout = 2, MTLCommandBufferErrorPageFault = 3, MTLCommandBufferErrorAccessRevoked = 4, MTLCommandBufferErrorNotPermitted = 7, MTLCommandBufferErrorOutOfMemory = 8 };
typedef NS_ENUM(NSUInteger, MTLLoadAction) { MTLLoadActionDontCare = 0, MTLLoadActionLoad = 1, MTLLoadActionClear = 2 };
typedef NS_ENUM(NSUInteger, MTLStoreAction) { MTLStoreActionDontCare = 0, MTLStoreActionStore = 1, MTLStoreActionMultisampleResolve = 2, MTLStoreActionStoreAndMultisampleResolve = 3, MTLStoreActionUnknown = 4 };
typedef NS_ENUM(NSUInteger, MTLCompareFunction) { MTLCompareFunctionNever = 0, MTLCompareFunctionLess = 1, MTLCompareFunctionEqual = 2, MTLCompareFunctionLessEqual = 3, MTLCompareFunctionGreater = 4, MTLCompareFunctionNotEqual = 5, MTLCompareFunctionGreaterEqual = 6, MTLCompareFunctionAlways = 7 };
typedef NS_ENUM(NSUInteger, MTLWinding) { MTLWindingClockwise = 0, MTLWindingCounterClockwise = 1 };
typedef NS_ENUM(NSUInteger, MTLCullMode) { MTLCullModeNone = 0, MTLCullModeFront = 1, MTLCullModeBack = 2 };
typedef NS_ENUM(NSUInteger, MTLTriangleFillMode) { MTLTriangleFillModeFill = 0, MTLTriangleFillModeLines = 1 };
typedef NS_ENUM(NSUInteger, MTLVisibilityResultMode) { MTLVisibilityResultModeDisabled = 0, MTLVisibilityResultModeBoolean = 1, MTLVisibilityResultModeCounting = 2 };
typedef NS_ENUM(NSUInteger, MTLDepthClipMode) { MTLDepthClipModeClip = 0, MTLDepthClipModeClamp = 1 };
typedef NS_ENUM(NSUInteger, MTLStepFunction) {
 MTLVertexStepFunctionConstant = 0, MTLVertexStepFunctionPerVertex = 1, MTLVertexStepFunctionPerInstance = 2, MTLVertexStepFunctionPerPatch = 3, MTLStepFunctionConstant = 0, MTLStepFunctionPerVertex = 1, MTLStepFunctionPerInstance = 2 };
typedef NS_ENUM(NSUInteger, MTLVertexFormat) {
 MTLVertexFormatInvalid = 0, MTLVertexFormatUChar2 = 1, MTLVertexFormatUChar3 = 2, MTLVertexFormatUChar4 = 3, MTLVertexFormatChar = 4,
 MTLVertexFormatChar2 = 5, MTLVertexFormatChar3 = 6, MTLVertexFormatChar4 = 7, MTLVertexFormatUChar = 8, MTLVertexFormatUShort = 9,
 MTLVertexFormatUShort2 = 10, MTLVertexFormatUShort3 = 11, MTLVertexFormatUShort4 = 12, MTLVertexFormatShort = 13, MTLVertexFormatShort2 = 14,
 MTLVertexFormatShort3 = 15, MTLVertexFormatShort4 = 16, MTLVertexFormatUInt = 17, MTLVertexFormatUInt2 = 18, MTLVertexFormatUInt3 = 19,
 MTLVertexFormatUInt4 = 20, MTLVertexFormatInt = 21, MTLVertexFormatInt2 = 22, MTLVertexFormatInt3 = 23, MTLVertexFormatInt4 = 24,
 MTLVertexFormatHalf = 25, MTLVertexFormatHalf2 = 26, MTLVertexFormatHalf3 = 27, MTLVertexFormatHalf4 = 28, MTLVertexFormatFloat = 29,
 MTLVertexFormatFloat2 = 30, MTLVertexFormatFloat3 = 31, MTLVertexFormatFloat4 = 32
};
typedef NS_ENUM(NSUInteger, MTLAttributeFormat) { MTLAttributeFormatInvalid = 0, MTLAttributeFormatUChar2 = 1, MTLAttributeFormatFloat = 29, MTLAttributeFormatFloat2 = 30, MTLAttributeFormatHalf2 = 26 };
typedef NS_ENUM(NSUInteger, MTLLanguageVersion) { MTLLanguageVersion1_0 = 0x10000, MTLLanguageVersion2_0 = 0x20000, MTLLanguageVersion3_0 = 0x30000, MTLLanguageVersion3_1 = 0x30001, MTLLanguageVersion3_2 = 0x30002 };
typedef NS_ENUM(NSUInteger, MTLGPUFamily) { MTLGPUFamilyApple1 = 1001, MTLGPUFamilyApple2 = 1002, MTLGPUFamilyApple3 = 1003, MTLGPUFamilyApple4 = 1004, MTLGPUFamilyApple5 = 1005, MTLGPUFamilyApple6 = 1006, MTLGPUFamilyApple7 = 1007, MTLGPUFamilyApple8 = 1008, MTLGPUFamilyApple9 = 1009, MTLGPUFamilyCommon1 = 3001 };
typedef NS_ENUM(NSUInteger, MTLFeatureSet) { MTLFeatureSet_iOS_GPUFamily1_v1 = 0, MTLFeatureSet_iOS_GPUFamily2_v1 = 1, MTLFeatureSet_iOS_GPUFamily3_v1 = 2, MTLFeatureSet_iOS_GPUFamily4_v1 = 3, MTLFeatureSet_iOS_GPUFamily5_v1 = 4 };
typedef NS_ENUM(NSUInteger, MTLHeapType) { MTLHeapTypeAutomatic = 0, MTLHeapTypePlacement = 1, MTLHeapTypeSparse = 2 };
typedef NS_ENUM(NSUInteger, MTLLibraryType) { MTLLibraryTypeExecutable = 0, MTLLibraryTypeDynamic = 1 };
typedef NS_ENUM(NSUInteger, MTLLibraryOptimizationLevel) { MTLLibraryOptimizationLevelDefault = 0, MTLLibraryOptimizationLevelSize = 1 };
typedef NS_ENUM(NSUInteger, MTLFunctionOptions) { MTLFunctionOptionNone = 0, MTLFunctionOptionStoreFunctionInMetalPipelinesScript = 1 };
typedef NS_ENUM(NSUInteger, MTLBarrierScope) { MTLBarrierScopeBuffers = 1, MTLBarrierScopeTextures = 2, MTLBarrierScopeRenderTargets = 4 };
typedef NS_ENUM(NSUInteger, MTLDispatchType) { MTLDispatchTypeSerial = 0, MTLDispatchTypeConcurrent = 1 };
typedef NS_ENUM(NSUInteger, MTLTextureSwizzle) { MTLTextureSwizzleZero = 0, MTLTextureSwizzleOne = 1, MTLTextureSwizzleRed = 2, MTLTextureSwizzleGreen = 3, MTLTextureSwizzleBlue = 4, MTLTextureSwizzleAlpha = 5 };
typedef NS_ENUM(NSUInteger, MTLPatchType) { MTLPatchTypeNone = 0, MTLPatchTypeTriangle = 1, MTLPatchTypeQuad = 2 };
typedef NS_ENUM(NSUInteger, MTLMathMode) { MTLMathModeFast = 0, MTLMathModeRelaxed = 1, MTLMathModeSafe = 2 };
typedef NS_ENUM(NSUInteger, MTLMathFloatingPointFunctions) { MTLMathFloatingPointFunctionsFast = 0, MTLMathFloatingPointFunctionsPrecise = 1 };
typedef NS_ENUM(NSUInteger, MTLCompileSymbolVisibility) { MTLCompileSymbolVisibilityDefault = 0, MTLCompileSymbolVisibilityHidden = 1 };
typedef NS_OPTIONS(NSUInteger, MTLColorWriteMask) { MTLColorWriteMaskNone = 0, MTLColorWriteMaskRed = 8, MTLColorWriteMaskGreen = 4, MTLColorWriteMaskBlue = 2, MTLColorWriteMaskAlpha = 1, MTLColorWriteMaskAll = 15 };
typedef NS_ENUM(NSUInteger, MTLBlendFactor) { MTLBlendFactorZero = 0, MTLBlendFactorOne = 1, MTLBlendFactorSourceColor = 2, MTLBlendFactorOneMinusSourceColor = 3, MTLBlendFactorSourceAlpha = 4, MTLBlendFactorOneMinusSourceAlpha = 5, MTLBlendFactorDestinationColor = 6, MTLBlendFactorOneMinusDestinationColor = 7, MTLBlendFactorDestinationAlpha = 8, MTLBlendFactorOneMinusDestinationAlpha = 9, MTLBlendFactorSourceAlphaSaturated = 10 };
typedef NS_ENUM(NSUInteger, MTLBlendOperation) { MTLBlendOperationAdd = 0, MTLBlendOperationSubtract = 1, MTLBlendOperationReverseSubtract = 2, MTLBlendOperationMin = 3, MTLBlendOperationMax = 4 };
typedef NS_ENUM(NSUInteger, MTLStencilOperation) { MTLStencilOperationKeep = 0, MTLStencilOperationZero = 1, MTLStencilOperationReplace = 2, MTLStencilOperationIncrementClamp = 3, MTLStencilOperationDecrementClamp = 4 };
typedef NS_ENUM(NSUInteger, MTLSamplerMinMagFilter) { MTLSamplerMinMagFilterNearest = 0, MTLSamplerMinMagFilterLinear = 1 };
typedef NS_ENUM(NSUInteger, MTLSamplerMipFilter) { MTLSamplerMipFilterNotMipmapped = 0, MTLSamplerMipFilterNearest = 1, MTLSamplerMipFilterLinear = 2 };
typedef NS_ENUM(NSUInteger, MTLSamplerAddressMode) { MTLSamplerAddressModeClampToEdge = 0, MTLSamplerAddressModeMirrorClampToEdge = 1, MTLSamplerAddressModeRepeat = 2, MTLSamplerAddressModeMirrorRepeat = 3, MTLSamplerAddressModeClampToZero = 4 };
typedef NS_ENUM(NSUInteger, MTLSamplerBorderColor) { MTLSamplerBorderColorTransparentBlack = 0, MTLSamplerBorderColorOpaqueBlack = 1, MTLSamplerBorderColorOpaqueWhite = 2 };
typedef NS_ENUM(NSUInteger, MTLTriangleFillModeUnused) { MTLTriangleFillModeUnusedFill = 0 };
typedef NS_ENUM(NSUInteger, MTLArgumentType) { MTLArgumentTypeBuffer = 0, MTLArgumentTypeTexture = 1, MTLArgumentTypeSampler = 2, MTLArgumentTypeThreadgroupMemory = 3 };
typedef NS_ENUM(NSUInteger, MTLResourceOptionsBits) { MTLResourceCPUCacheModeDefaultCache = 0, MTLResourceCPUCacheModeWriteCombined = 1, MTLResourceCPUCacheModeMask = 0xf, MTLResourceCPUCacheModeShift = 0,
 MTLResourceStorageModeShared = 0 << 4, MTLResourceStorageModeManaged = 1 << 4, MTLResourceStorageModePrivate = 2 << 4, MTLResourceStorageModeMemoryless = 3 << 4,
 MTLResourceStorageModeMask = 0xf0, MTLResourceStorageModeShift = 4, MTLResourceHazardTrackingModeUntracked = 1 << 8, MTLResourceHazardTrackingModeTracked = 2 << 8,
 MTLResourceHazardTrackingModeMask = 0x300, MTLResourceHazardTrackingModeShift = 8, MTLResourceUsageBitsRead = 1 };
enum { MTLTextureUsageUnknown = 0, MTLTextureUsageShaderRead = 1, MTLTextureUsageShaderWrite = 2, MTLTextureUsageRenderTarget = 4, MTLTextureUsagePixelFormatView = 0x10 };
enum { MTLResourceUninitialized = 0, MTLResourceInitialized = 1 };

@protocol MTLResource <NSObject>
- (NSString *)label; - (void)setLabel:(NSString *)l;
- (MTLCPUCacheMode)cpuCacheMode; - (MTLStorageMode)storageMode; - (MTLHazardTrackingMode)hazardTrackingMode; - (NSUInteger)resourceOptions;
- (NSUInteger)allocatedSize; - (id<MTLHeap>)heap; - (NSUInteger)heapOffset;
- (MTLPurgeableState)setPurgeableState:(MTLPurgeableState)s; - (BOOL)isPurgeable_unused;
@end
@protocol MTLBuffer <MTLResource>
- (NSUInteger)length; - (void *)contents; - (void)didModifyRange:(NSRange)r;
- (id<MTLTexture>)newTextureWithDescriptor:(MTLTextureDescriptor *)d offset:(NSUInteger)o bytesPerRow:(NSUInteger)b;
- (void)addDebugMarker:(NSString *)m range:(NSRange)r; - (void)removeAllDebugMarkers;
- (uint64_t)gpuAddressStorage_unused;
@end
@protocol MTLTexture <MTLResource>
- (NSUInteger)width; - (NSUInteger)height; - (NSUInteger)depth; - (NSUInteger)mipmapLevelCount; - (NSUInteger)sampleCount;
- (MTLPixelFormat)pixelFormat; - (MTLTextureType)textureType; - (MTLTextureUsage)usage; - (NSUInteger)arrayLength;
- (BOOL)isFramebufferOnly; - (BOOL)allowGPUOptimizedContents;
- (void)getBytes:(void *)b bytesPerRow:(NSUInteger)r fromRegion:(MTLRegion)reg mipmapLevel:(NSUInteger)l;
- (void)replaceRegion:(MTLRegion)reg mipmapLevel:(NSUInteger)l withBytes:(const void *)b bytesPerRow:(NSUInteger)r;
- (void)replaceRegion:(MTLRegion)reg mipmapLevel:(NSUInteger)l slice:(NSUInteger)s withBytes:(const void *)b bytesPerRow:(NSUInteger)r bytesPerImage:(NSUInteger)bpi;
- (id<MTLTexture>)newTextureViewWithPixelFormat:(NSUInteger)f;
- (id<MTLTexture>)newTextureViewWithPixelFormat:(NSUInteger)f textureType:(NSUInteger)t levels:(NSRange)lv slices:(NSRange)sl;
- (id<MTLTexture>)newTextureViewWithPixelFormat:(NSUInteger)f textureType:(NSUInteger)t levels:(NSRange)lv slices:(NSRange)sl swizzle:(MTLTextureSwizzleChannels)sw;
- (IOSurfaceRef)iosurface; - (NSUInteger)iosurfacePlane; - (id<MTLBuffer>)buffer; - (NSUInteger)bufferOffset; - (NSUInteger)bufferBytesPerRow;
- (id<MTLTexture>)parentTexture; - (NSUInteger)parentRelativeLevel; - (NSUInteger)parentRelativeSlice;
- (void)setPurgeableState:(NSUInteger)s;
@end
@protocol MTLCommandQueue <NSObject>
- (NSString *)label; - (void)setLabel:(NSString *)l;
- (id<MTLCommandBuffer>)commandBuffer; - (id<MTLCommandBuffer>)commandBufferWithDescriptor:(MTLCommandBufferDescriptor *)d;
- (id<MTLCommandBuffer>)commandBufferWithUnretainedReferences;
- (void)insertDebugCaptureBoundary;
- (id<MTLDevice>)device;
@end
typedef void (^MTLCommandBufferHandler)(id<MTLCommandBuffer>);
typedef void (^MTLNewLibraryCompletionHandler)(id<MTLLibrary>, NSError *);
typedef void (^MTLNewRenderPipelineStateCompletionHandler)(id<MTLRenderPipelineState>, NSError *);
typedef void (^MTLNewRenderPipelineStateWithReflectionCompletionHandler)(id<MTLRenderPipelineState>, MTLRenderPipelineReflection *, NSError *);
typedef void (^MTLNewComputePipelineStateCompletionHandler)(id<MTLComputePipelineState>, NSError *);
typedef void (^MTLNewComputePipelineStateWithReflectionCompletionHandler)(id<MTLComputePipelineState>, MTLComputePipelineReflection *, NSError *);
@protocol MTLCommandBuffer <NSObject>
- (void)enqueue; - (void)commit; - (void)waitUntilCompleted; - (void)waitUntilScheduled;
- (MTLCommandBufferStatus)status; - (NSError *)error; - (NSString *)label; - (void)setLabel:(NSString *)l;
- (double)kernelStartTime; - (double)kernelEndTime;- (id<MTLCommandQueue>)commandQueue; - (BOOL)retainedReferences;
- (id<MTLRenderCommandEncoder>)renderCommandEncoderWithDescriptor:(MTLRenderPassDescriptor *)d;
- (id<MTLComputeCommandEncoder>)computeCommandEncoder; - (id<MTLComputeCommandEncoder>)computeCommandEncoderWithDispatchType:(NSUInteger)t;
- (id<MTLBlitCommandEncoder>)blitCommandEncoder;
- (id<MTLParallelRenderCommandEncoder>)parallelRenderCommandEncoderWithDescriptor:(MTLRenderPassDescriptor *)d;
- (void)presentDrawable:(id<MTLDrawable>)d; - (void)presentDrawable:(id<MTLDrawable>)d atTime:(double)t;
- (void)addCompletedHandler:(MTLCommandBufferHandler)h; - (void)addScheduledHandler:(MTLCommandBufferHandler)h;
- (void)pushDebugGroup:(NSString *)g; - (void)popDebugGroup;
- (void)blitTexture:(id<MTLTexture>)t;
- (void)encodeWaitForEvent:(id<MTLEvent>)e value:(uint64_t)v; - (void)encodeSignalEvent:(id<MTLEvent>)e value:(uint64_t)v;
@end
@protocol MTLCommandEncoder <NSObject>
- (void)endEncoding; - (void)insertDebugSignpost:(NSString *)s; - (void)pushDebugGroup:(NSString *)g; - (void)popDebugGroup;
- (NSString *)label; - (void)setLabel:(NSString *)l; - (id<MTLDevice>)device;
@end
@protocol MTLBlitCommandEncoder <MTLCommandEncoder>
- (void)copyFromTexture:(id<MTLTexture>)src sourceSlice:(NSUInteger)ss sourceLevel:(NSUInteger)sl sourceOrigin:(MTLOrigin)so sourceSize:(MTLSize)sz toTexture:(id<MTLTexture>)dst destinationSlice:(NSUInteger)ds destinationLevel:(NSUInteger)dl destinationOrigin:(MTLOrigin)do_;
- (void)copyFromBuffer:(id<MTLBuffer>)src sourceOffset:(NSUInteger)so toBuffer:(id<MTLBuffer>)dst destinationOffset:(NSUInteger)do_ size:(NSUInteger)sz;
- (void)copyFromBuffer:(id<MTLBuffer>)src sourceOffset:(NSUInteger)so sourceBytesPerRow:(NSUInteger)br sourceBytesPerImage:(NSUInteger)bpi sourceSize:(MTLSize)sz toTexture:(id<MTLTexture>)dst destinationSlice:(NSUInteger)ds destinationLevel:(NSUInteger)dl destinationOrigin:(MTLOrigin)do_;
- (void)copyFromTexture:(id<MTLTexture>)src sourceSlice:(NSUInteger)ss sourceLevel:(NSUInteger)sl sourceOrigin:(MTLOrigin)so sourceSize:(MTLSize)sz toBuffer:(id<MTLBuffer>)dst destinationOffset:(NSUInteger)do_ destinationBytesPerRow:(NSUInteger)br destinationBytesPerImage:(NSUInteger)bpi;
- (void)fillBuffer:(id<MTLBuffer>)b range:(NSRange)r value:(uint8_t)v;
- (void)generateMipmapsForTexture:(id<MTLTexture>)t;
- (void)synchronizeResource:(id<MTLResource>)r; - (void)synchronizeTexture:(id<MTLTexture>)t slice:(NSUInteger)s level:(NSUInteger)l;
- (void)updateFence:(id<MTLFence>)f; - (void)waitForFence:(id<MTLFence>)f;
- (void)optimizeContentsForGPUAccess:(id<MTLTexture>)t; - (void)optimizeContentsForCPUAccess:(id<MTLTexture>)t;
- (void)resetCommandsInBuffer:(id)cb withRange:(NSRange)r;
- (void)encodeWaitForEvent:(id<MTLEvent>)e value:(uint64_t)v; - (void)encodeSignalEvent:(id<MTLEvent>)e value:(uint64_t)v;
- (void)copyIndirectCommandBuffer:(id)src sourceRange:(NSRange)r destination:(id)dst destinationIndex:(NSUInteger)i;
@end
@protocol MTLComputeCommandEncoder <MTLCommandEncoder>
- (void)setComputePipelineState:(id<MTLComputePipelineState>)s;
- (void)setBuffer:(id<MTLBuffer>)b offset:(NSUInteger)o atIndex:(NSUInteger)i;
- (void)setBufferOffset:(NSUInteger)o atIndex:(NSUInteger)i;
- (void)setBytes:(const void *)b length:(NSUInteger)l atIndex:(NSUInteger)i;
- (void)setTexture:(id<MTLTexture>)t atIndex:(NSUInteger)i;
- (void)setSamplerState:(id<MTLSamplerState>)s atIndex:(NSUInteger)i;
- (void)setSamplerState:(id<MTLSamplerState>)s lodMinClamp:(float)mn lodMaxClamp:(float)mx atIndex:(NSUInteger)i;
- (void)dispatchThreadgroups:(MTLSize)tg threadsPerThreadgroup:(MTLSize)t;
- (void)dispatchThreadgroupsWithIndirectBuffer:(id<MTLBuffer>)b indirectBufferOffset:(NSUInteger)o threadsPerThreadgroup:(MTLSize)t;
- (void)dispatchThreads:(MTLSize)t threadsPerThreadgroup:(MTLSize)tg;
- (NSUInteger)dispatchType;
- (void)useResource:(id<MTLResource>)r usage:(NSUInteger)u; - (void)useHeap:(id<MTLHeap>)h;
- (void)updateFence:(id<MTLFence>)f; - (void)waitForFence:(id<MTLFence>)f;
- (void)setVisibleFunctionTable:(id)t atBufferIndex:(NSUInteger)i;
- (void)setIntersectionFunctionTable:(id)t atBufferIndex:(NSUInteger)i;
- (void)setAccelerationStructure:(id)a atBufferIndex:(NSUInteger)i;
- (void)memoryBarrierWithScope:(NSUInteger)s;
@end
@protocol MTLRenderCommandEncoder <MTLCommandEncoder>
- (void)setRenderPipelineState:(id<MTLRenderPipelineState>)s;
- (void)setVertexBuffer:(id<MTLBuffer>)b offset:(NSUInteger)o atIndex:(NSUInteger)i;
- (void)setVertexBufferOffset:(NSUInteger)o atIndex:(NSUInteger)i;
- (void)setVertexBytes:(const void *)b length:(NSUInteger)l atIndex:(NSUInteger)i;
- (void)setVertexTexture:(id<MTLTexture>)t atIndex:(NSUInteger)i;
- (void)setVertexSamplerState:(id<MTLSamplerState>)s atIndex:(NSUInteger)i;
- (void)setFragmentBuffer:(id<MTLBuffer>)b offset:(NSUInteger)o atIndex:(NSUInteger)i;
- (void)setFragmentBufferOffset:(NSUInteger)o atIndex:(NSUInteger)i;
- (void)setFragmentBytes:(const void *)b length:(NSUInteger)l atIndex:(NSUInteger)i;
- (void)setFragmentTexture:(id<MTLTexture>)t atIndex:(NSUInteger)i;
- (void)setFragmentSamplerState:(id<MTLSamplerState>)s atIndex:(NSUInteger)i;
- (void)setTileBuffer:(id<MTLBuffer>)b offset:(NSUInteger)o atIndex:(NSUInteger)i;
- (void)setTileTexture:(id<MTLTexture>)t atIndex:(NSUInteger)i;
- (void)drawPrimitives:(NSUInteger)type vertexStart:(NSUInteger)vs vertexCount:(NSUInteger)vc;
- (void)drawPrimitives:(NSUInteger)type vertexStart:(NSUInteger)vs vertexCount:(NSUInteger)vc instanceCount:(NSUInteger)ic;
- (void)drawPrimitives:(NSUInteger)type vertexStart:(NSUInteger)vs vertexCount:(NSUInteger)vc instanceCount:(NSUInteger)ic baseInstance:(NSUInteger)bi;
- (void)drawIndexedPrimitives:(NSUInteger)type indexCount:(NSUInteger)ic indexType:(NSUInteger)it indexBuffer:(id<MTLBuffer>)ib indexBufferOffset:(NSUInteger)ibo;
- (void)drawIndexedPrimitives:(NSUInteger)type indexCount:(NSUInteger)ic indexType:(NSUInteger)it indexBuffer:(id<MTLBuffer>)ib indexBufferOffset:(NSUInteger)ibo instanceCount:(NSUInteger)n;
- (void)drawIndexedPrimitives:(NSUInteger)type indexCount:(NSUInteger)ic indexType:(NSUInteger)it indexBuffer:(id<MTLBuffer>)ib indexBufferOffset:(NSUInteger)ibo instanceCount:(NSUInteger)n baseVertex:(NSInteger)bv baseInstance:(NSUInteger)bi;
- (void)setViewport:(MTLViewport)v; - (void)setScissorRect:(MTLScissorRect)r;
- (void)setCullMode:(NSUInteger)m; - (void)setFrontFacingWinding:(NSUInteger)w; - (void)setTriangleFillMode:(NSUInteger)m;
- (void)setDepthStencilState:(id<MTLDepthStencilState>)s; - (void)setStencilReferenceValue:(uint32_t)v;
- (void)setBlendColorRed:(float)r green:(float)g blue:(float)b alpha:(float)a;
- (void)setDepthBias:(float)b slopeScale:(float)s clamp:(float)c;
- (void)setVisibilityResultMode:(NSUInteger)m offset:(NSUInteger)o;
- (void)textureBarrier; - (void)memoryBarrierWithScope:(NSUInteger)s; - (void)memoryBarrierWithResources:(const id *)r count:(NSUInteger)c;
- (void)useResource:(id<MTLResource>)r usage:(NSUInteger)u; - (void)useHeap:(id<MTLHeap>)h;
- (void)useResource:(id<MTLResource>)r usage:(NSUInteger)u stages:(NSUInteger)s; - (void)useHeap:(id<MTLHeap>)h stages:(NSUInteger)s;
- (void)updateFence:(id<MTLFence>)f afterStages:(NSUInteger)s; - (void)waitForFence:(id<MTLFence>)f beforeStages:(NSUInteger)s;
- (void)setVertexAmplificationCount:(NSUInteger)c viewMappings:(const void *)m;
- (void)executeCommandsInBuffer:(id)b withRange:(NSRange)r;
- (void)setColorAttachmentMap:(id)m;
@end
@protocol MTLParallelRenderCommandEncoder <MTLCommandEncoder>
- (id<MTLRenderCommandEncoder>)renderCommandEncoder;
@end
@protocol MTLRenderPipelineState <NSObject>
- (NSString *)label; - (id<MTLDevice>)device; - (NSUInteger)maxTotalThreadsPerThreadgroup;
- (NSUInteger)imageblockSampleLength; - (BOOL)threadgroupSizeMatchesTileSize;
- (NSUInteger)imageblockMemoryLengthForDimensions:(MTLSize)d;
@end
@protocol MTLComputePipelineState <NSObject>
- (NSString *)label; - (id<MTLDevice>)device; - (NSUInteger)maxTotalThreadsPerThreadgroup;
- (NSUInteger)threadExecutionWidth; - (NSUInteger)staticThreadgroupMemoryLength;
- (NSUInteger)imageblockMemoryLengthForDimensions:(MTLSize)d;
- (id<MTLFunction>)function;
@end
@protocol MTLLibrary <NSObject>
- (NSString *)label; - (void)setLabel:(NSString *)l; - (id<MTLDevice>)device; - (NSArray *)functionNames;
- (id<MTLFunction>)newFunctionWithName:(NSString *)n;
- (id<MTLFunction>)newFunctionWithName:(NSString *)n constantValues:(MTLFunctionConstantValues *)v error:(NSError **)e;
- (void)newFunctionWithName:(NSString *)n constantValues:(MTLFunctionConstantValues *)v completionHandler:(void (^)(id<MTLFunction>, NSError *))h;
- (id<MTLFunction>)newFunctionWithDescriptor:(MTLFunctionDescriptor *)d error:(NSError **)e;
- (void)newFunctionWithDescriptor:(MTLFunctionDescriptor *)d completionHandler:(void (^)(id<MTLFunction>, NSError *))h;
- (id<MTLFunction>)newIntersectionFunctionWithDescriptor:(MTLFunctionDescriptor *)d error:(NSError **)e;
- (id<MTLFunction>)newExternFunctionWithName:(NSString *)n;
- (NSString *)installName; - (NSUInteger)type;
@end
@protocol MTLFunction <NSObject>
- (NSString *)label; - (void)setLabel:(NSString *)l; - (MTLFunctionType)functionType; - (id<MTLDevice>)device; - (NSString *)name;
- (NSDictionary *)functionConstantsDictionary; - (NSUInteger)patchType; - (NSInteger)patchControlPointCount;
- (NSArray *)vertexAttributes; - (NSArray *)stageInputAttributes; - (NSUInteger)options;
- (id<MTLArgumentEncoder>)newArgumentEncoderWithBufferIndex:(NSUInteger)i;
- (id<MTLArgumentEncoder>)newArgumentEncoderWithBufferIndex:(NSUInteger)i reflection:(id *)r;
@end
@protocol MTLArgumentEncoder <NSObject>
- (NSUInteger)encodedLength; - (NSUInteger)alignment;
- (void)setBuffer:(id<MTLBuffer>)b offset:(NSUInteger)o atIndex:(NSUInteger)i;
- (void)setBytes:(const void *)b length:(NSUInteger)l atIndex:(NSUInteger)i;
- (void)setTexture:(id<MTLTexture>)t atIndex:(NSUInteger)i;
- (void)setSamplerState:(id<MTLSamplerState>)s atIndex:(NSUInteger)i;
- (void *)constantDataAtIndex:(NSUInteger)i;
@end
@protocol MTLBinaryArchive <NSObject>
- (NSString *)label; - (void)setLabel:(NSString *)l; - (id<MTLDevice>)device;
- (BOOL)addComputePipelineFunctionsWithDescriptor:(MTLComputePipelineDescriptor *)d error:(NSError **)e;
- (BOOL)addRenderPipelineFunctionsWithDescriptor:(MTLRenderPipelineDescriptor *)d error:(NSError **)e;
- (BOOL)addTileRenderPipelineFunctionsWithDescriptor:(id)d error:(NSError **)e;
- (BOOL)addFunctionWithDescriptor:(MTLFunctionDescriptor *)d library:(id<MTLLibrary>)l error:(NSError **)e;
- (BOOL)serializeToURL:(NSURL *)u error:(NSError **)e;
@end
@protocol MTLHeap <NSObject>
- (NSUInteger)size; - (NSUInteger)usedSize; - (NSUInteger)currentAllocatedSize; - (NSUInteger)maxAvailableSizeWithAlignment:(NSUInteger)a;
- (NSUInteger)type; - (NSUInteger)storageMode; - (NSUInteger)cpuCacheMode; - (NSUInteger)hazardTrackingMode; - (NSUInteger)resourceOptions;
- (id<MTLBuffer>)newBufferWithLength:(NSUInteger)l options:(NSUInteger)o;
- (id<MTLBuffer>)newBufferWithLength:(NSUInteger)l options:(NSUInteger)o offset:(NSUInteger)off;
- (id<MTLTexture>)newTextureWithDescriptor:(MTLTextureDescriptor *)d;
- (void)setPurgeableState:(NSUInteger)s; - (NSString *)label; - (void)setLabel:(NSString *)l;
@end
@protocol MTLFence <NSObject> - (id<MTLDevice>)device; - (NSString *)label; - (void)setLabel:(NSString *)l; @end
@protocol MTLEvent <NSObject> - (id<MTLDevice>)device; - (NSString *)label; - (void)setLabel:(NSString *)l; @end
typedef void (^MTLSharedEventNotificationBlock)(id<MTLSharedEvent> e, uint64_t v);
@protocol MTLSharedEvent <MTLEvent>
- (uint64_t)signaledValue; - (void)setSignaledValue:(uint64_t)v;
- (id)newSharedEventHandle;
- (void)notifyListener:(MTLSharedEventListener *)l atValue:(uint64_t)v block:(MTLSharedEventNotificationBlock)b;
- (BOOL)waitUntilSignaledValue:(uint64_t)v timeoutMS:(uint64_t)t;
@end
@interface MTLSharedEventListener : NSObject
- (instancetype)init; - (instancetype)initWithDispatchQueue:(id)q; @property (nonatomic, readonly) id dispatchQueue; @end
@protocol MTLDrawable <NSObject> - (void)present; - (void)presentAtTime:(double)t; - (void)presentAfterMinimumDuration:(double)d; - (void)addPresentedHandler:(void (^)(id<MTLDrawable>))h; - (uint64_t)drawableID; @end
@protocol MTLDepthStencilState <NSObject> - (id<MTLDevice>)device; - (NSString *)label; @end
@protocol MTLSamplerState <NSObject> - (id<MTLDevice>)device; - (NSString *)label; @end
@protocol MTLDevice <NSObject>
- (NSString *)name; - (uint64_t)registryID; - (MTLSize)maxThreadsPerThreadgroup; - (BOOL)hasUnifiedMemory;
- (uint64_t)recommendedMaxWorkingSetSize; - (uint64_t)currentAllocatedSize; - (BOOL)isLowPower; - (BOOL)isHeadless; - (BOOL)isRemovable;
- (BOOL)isDepth24Stencil8PixelFormatSupported; - (NSUInteger)readWriteTextureSupport; - (NSUInteger)argumentBuffersSupport;
- (NSUInteger)maxBufferLength; - (BOOL)supportsFamily:(NSUInteger)f; - (BOOL)supportsFeatureSet:(NSUInteger)f;
- (BOOL)supportsTextureSampleCount:(NSUInteger)c; - (NSUInteger)minimumLinearTextureAlignmentForPixelFormat:(MTLPixelFormat)f; - (NSUInteger)minimumTextureBufferAlignmentForPixelFormat:(MTLPixelFormat)f; - (NSUInteger)maxThreadgroupMemoryLength;
- (id<MTLCommandQueue>)newCommandQueue; - (id<MTLCommandQueue>)newCommandQueueWithMaxCommandBufferCount:(NSUInteger)c;
- (id<MTLBuffer>)newBufferWithLength:(NSUInteger)l options:(NSUInteger)o;
- (id<MTLBuffer>)newBufferWithBytes:(const void *)b length:(NSUInteger)l options:(NSUInteger)o;
- (id<MTLBuffer>)newBufferWithBytesNoCopy:(void *)b length:(NSUInteger)l options:(NSUInteger)o deallocator:(void (^)(void *, NSUInteger))d;
- (id<MTLTexture>)newTextureWithDescriptor:(MTLTextureDescriptor *)d;
- (id<MTLTexture>)newTextureWithDescriptor:(MTLTextureDescriptor *)d iosurface:(IOSurfaceRef)s plane:(NSUInteger)p;
- (id<MTLHeap>)newHeapWithDescriptor:(MTLHeapDescriptor *)d;
- (id<MTLLibrary>)newDefaultLibrary;
- (id<MTLLibrary>)newDefaultLibraryWithBundle:(NSBundle *)b error:(NSError **)e;
- (id<MTLLibrary>)newLibraryWithFile:(NSString *)p error:(NSError **)e;
- (id<MTLLibrary>)newLibraryWithURL:(NSURL *)u error:(NSError **)e;
- (id<MTLLibrary>)newLibraryWithData:(dispatch_data_t)d error:(NSError **)e;
- (id<MTLLibrary>)newLibraryWithSource:(NSString *)s options:(MTLCompileOptions *)o error:(NSError **)e;
- (void)newLibraryWithSource:(NSString *)s options:(MTLCompileOptions *)o completionHandler:(void (^)(id<MTLLibrary>, NSError *))h;
- (id<MTLLibrary>)newLibraryWithDescriptor:(id)d error:(NSError **)e;
- (id<MTLLibrary>)newLibraryWithStitchedDescriptor:(MTLStitchedLibraryDescriptor *)d error:(NSError **)e;
- (id<MTLLibrary>)newLibraryWithStitchedDescriptor:(MTLStitchedLibraryDescriptor *)d destinationBinaryArchive:(id<MTLBinaryArchive>)a error:(NSError **)e;
- (id<MTLLibrary>)newDynamicLibrary:(id<MTLLibrary>)l error:(NSError **)e;
- (id<MTLLibrary>)newDynamicLibraryWithURL:(NSURL *)u error:(NSError **)e;
- (id<MTLBinaryArchive>)newBinaryArchiveWithDescriptor:(MTLBinaryArchiveDescriptor *)d error:(NSError **)e;
- (id<MTLComputePipelineState>)newComputePipelineStateWithFunction:(id<MTLFunction>)f error:(NSError **)e;
- (id<MTLComputePipelineState>)newComputePipelineStateWithFunction:(id<MTLFunction>)f options:(NSUInteger)o reflection:(id *)r error:(NSError **)e;
- (id<MTLComputePipelineState>)newComputePipelineStateWithDescriptor:(MTLComputePipelineDescriptor *)d options:(NSUInteger)o reflection:(id *)r error:(NSError **)e;
- (void)newComputePipelineStateWithFunction:(id<MTLFunction>)f completionHandler:(void (^)(id<MTLComputePipelineState>, NSError *))h;
- (id<MTLRenderPipelineState>)newRenderPipelineStateWithDescriptor:(MTLRenderPipelineDescriptor *)d error:(NSError **)e;
- (id<MTLRenderPipelineState>)newRenderPipelineStateWithDescriptor:(MTLRenderPipelineDescriptor *)d options:(NSUInteger)o reflection:(id *)r error:(NSError **)e;
- (id<MTLRenderPipelineState>)newRenderPipelineStateWithTileDescriptor:(MTLTileRenderPipelineDescriptor *)d options:(NSUInteger)o reflection:(id *)r error:(NSError **)e;
- (void)newRenderPipelineStateWithDescriptor:(MTLRenderPipelineDescriptor *)d completionHandler:(void (^)(id<MTLRenderPipelineState>, NSError *))h;
- (id<MTLDepthStencilState>)newDepthStencilStateWithDescriptor:(MTLDepthStencilDescriptor *)d;
- (id<MTLSamplerState>)newSamplerStateWithDescriptor:(MTLSamplerDescriptor *)d;
- (id<MTLFence>)newFence; - (id<MTLEvent>)newEvent;
- (id<MTLSharedEvent>)newSharedEvent; - (id<MTLSharedEvent>)newSharedEventWithHandle:(id)h;
- (id<MTLArgumentEncoder>)newArgumentEncoderWithArguments:(NSArray *)a;
- (id<MTLArgumentEncoder>)newArgumentEncoderWithLayout:(id)l;
- (MTLSizeAndAlign)heapTextureSizeAndAlignWithDescriptor:(MTLTextureDescriptor *)d;
- (MTLSizeAndAlign)heapBufferSizeAndAlignWithLength:(NSUInteger)l options:(NSUInteger)o;
- (id<MTLResourceStateCommandEncoder>)newResourceStateCommandEncoder_unused;
- (void)setShouldMaximizeConcurrentCompilation:(BOOL)b;
@end

@interface MTLBufferLayoutDescriptor : NSObject
@property (nonatomic) NSUInteger stride; @property (nonatomic) NSUInteger stepFunction; @property (nonatomic) NSUInteger stepRate;
@end
@interface MTLAttributeDescriptor : NSObject
@property (nonatomic) NSUInteger format; @property (nonatomic) NSUInteger offset; @property (nonatomic) NSUInteger bufferIndex;
@end
@interface MTLVertexBufferLayoutDescriptor : NSObject
@property (nonatomic) NSUInteger stride; @property (nonatomic) NSUInteger stepFunction; @property (nonatomic) NSUInteger stepRate;
@end
@interface MTLVertexAttribute : NSObject
@property (nonatomic, readonly) NSString *name; @property (nonatomic, readonly) NSUInteger attributeIndex; @property (nonatomic, readonly) MTLDataType attributeType; @property (nonatomic, readonly) MTLVertexFormat format; @property (nonatomic, readonly) NSUInteger offset; @property (nonatomic, readonly, getter=isActive) BOOL active;
@end
@interface MTLVertexAttributeDescriptor : NSObject
@property (nonatomic) NSUInteger format; @property (nonatomic) NSUInteger offset; @property (nonatomic) NSUInteger bufferIndex;
@end
@interface MTLVertexDescriptor : NSObject
+ (instancetype)vertexDescriptor;
@property (nonatomic, readonly) NSMutableArray<MTLVertexAttributeDescriptor *> *attributes; @property (nonatomic, readonly) NSMutableArray<MTLVertexBufferLayoutDescriptor *> *layouts;
- (MTLVertexAttributeDescriptor *)attributeAtIndex:(NSUInteger)i; - (MTLVertexBufferLayoutDescriptor *)layoutAtIndex:(NSUInteger)i; - (void)reset;
@end
@interface MTLStageInputOutputDescriptor : NSObject
+ (instancetype)stageInputOutputDescriptor;
@property (nonatomic, readonly) NSMutableArray<MTLAttributeDescriptor *> *attributes; @property (nonatomic, readonly) NSMutableArray<MTLBufferLayoutDescriptor *> *layouts;
@property (nonatomic) MTLIndexType indexType; @property (nonatomic) NSUInteger indexBufferIndex;
- (MTLVertexAttributeDescriptor *)attributeAtIndex:(NSUInteger)i; - (MTLVertexBufferLayoutDescriptor *)layoutAtIndex:(NSUInteger)i; - (void)reset;
@end
@interface MTLTextureDescriptor : NSObject <NSCopying>
+ (instancetype)texture2DDescriptorWithPixelFormat:(NSUInteger)f width:(NSUInteger)w height:(NSUInteger)h mipmapped:(BOOL)m;
+ (instancetype)textureCubeDescriptorWithPixelFormat:(NSUInteger)f size:(NSUInteger)s mipmapped:(BOOL)m;
+ (instancetype)textureBufferDescriptorWithPixelFormat:(NSUInteger)f width:(NSUInteger)w resourceOptions:(NSUInteger)o;
+ (instancetype)texture2DDescriptorWithPixelFormat:(NSUInteger)f width:(NSUInteger)w height:(NSUInteger)h mipmapped:(BOOL)m;
@property (nonatomic) NSUInteger textureType; @property (nonatomic) NSUInteger pixelFormat;
@property (nonatomic) NSUInteger width; @property (nonatomic) NSUInteger height; @property (nonatomic) NSUInteger depth;
@property (nonatomic) NSUInteger mipmapLevelCount; @property (nonatomic) NSUInteger sampleCount; @property (nonatomic) NSUInteger arrayLength;
@property (nonatomic) NSUInteger resourceOptions; @property (nonatomic) NSUInteger usage; @property (nonatomic) NSUInteger storageMode;
@property (nonatomic) NSUInteger cpuCacheMode; @property (nonatomic) NSUInteger hazardTrackingMode;
@property (nonatomic) BOOL allowGPUOptimizedContents; @property (nonatomic) MTLTextureSwizzleChannels swizzle;
@property (nonatomic) NSUInteger compressionType; @property (nonatomic) BOOL writeable_unused;
@end
@interface MTLRenderPipelineColorAttachmentDescriptor : NSObject <NSCopying>
@property (nonatomic) NSUInteger pixelFormat; @property (nonatomic) BOOL blendingEnabled;
@property (nonatomic) NSUInteger sourceRGBBlendFactor; @property (nonatomic) NSUInteger destinationRGBBlendFactor; @property (nonatomic) NSUInteger rgbBlendOperation;
@property (nonatomic) NSUInteger sourceAlphaBlendFactor; @property (nonatomic) NSUInteger destinationAlphaBlendFactor; @property (nonatomic) NSUInteger alphaBlendOperation;
@property (nonatomic) NSUInteger writeMask;
@end
@interface MTLRenderPipelineDescriptor : NSObject <NSCopying>
@property (nonatomic, copy) NSString *label;
@property (nonatomic, strong) id<MTLFunction> vertexFunction; @property (nonatomic, strong) id<MTLFunction> fragmentFunction;
@property (nonatomic, strong) id<MTLFunction> tileFunction_unused;
@property (nonatomic, strong) MTLVertexDescriptor *vertexDescriptor;
@property (nonatomic) NSUInteger sampleCount; @property (nonatomic) NSUInteger rasterSampleCount;
@property (nonatomic, readonly) MTLRenderPipelineColorAttachmentDescriptorArray *colorAttachments;
@property (nonatomic) MTLPixelFormat depthAttachmentPixelFormat; @property (nonatomic) MTLPixelFormat stencilAttachmentPixelFormat;
@property (nonatomic) MTLPrimitiveType inputPrimitiveTopology; @property (nonatomic) BOOL rasterizationEnabled;
@property (nonatomic) NSUInteger tessellationPartitionMode; @property (nonatomic) NSUInteger tessellationOutputWindingOrder;
@property (nonatomic) NSUInteger tessellationFactorStepFunction; @property (nonatomic) BOOL tessellationFactorScaleEnabled;
@property (nonatomic) NSUInteger tessellationFactorFormat; @property (nonatomic) NSUInteger tessellationControlPointIndexType; @property (nonatomic) NSUInteger maxTessellationFactor;
@property (nonatomic, copy) MTLLinkedFunctions *vertexLinkedFunctions; @property (nonatomic, copy) MTLLinkedFunctions *fragmentLinkedFunctions;
@property (nonatomic, strong) id tileFunction; @property (nonatomic) BOOL supportIndirectCommandBuffers;
@property (nonatomic) NSUInteger maxVertexAmplificationCount; @property (nonatomic, copy) NSArray *binaryArchives;
- (id)colorAttachments_unused; - (void)reset;
@end
@interface MTLRenderPassAttachmentDescriptor : NSObject <NSCopying>
@property (nonatomic, strong) id<MTLTexture> texture; @property (nonatomic) NSUInteger level; @property (nonatomic) NSUInteger slice; @property (nonatomic) NSUInteger depthPlane;
@property (nonatomic, strong) id<MTLTexture> resolveTexture; @property (nonatomic) NSUInteger resolveLevel; @property (nonatomic) NSUInteger resolveSlice; @property (nonatomic) NSUInteger resolveDepthPlane;
@property (nonatomic) NSUInteger loadAction; @property (nonatomic) NSUInteger storeAction; @property (nonatomic) NSUInteger storeActionOptions;
@end
@interface MTLRenderPipelineColorAttachmentDescriptorArray : NSObject
- (MTLRenderPipelineColorAttachmentDescriptor *)objectAtIndexedSubscript:(NSUInteger)i;
- (void)setObject:(MTLRenderPipelineColorAttachmentDescriptor *)o atIndexedSubscript:(NSUInteger)i;
@end
@interface MTLRenderPassColorAttachmentDescriptor : MTLRenderPassAttachmentDescriptor
@property (nonatomic) MTLClearColor clearColor;
@end
@interface MTLRenderPassDepthAttachmentDescriptor : MTLRenderPassAttachmentDescriptor
@property (nonatomic) double clearDepth; @property (nonatomic) NSUInteger depthResolveFilter;
@end
@interface MTLRenderPassStencilAttachmentDescriptor : MTLRenderPassAttachmentDescriptor
@property (nonatomic) uint32_t clearStencil; @property (nonatomic) NSUInteger stencilResolveFilter;
@end
@interface MTLRenderPassColorAttachmentDescriptorArray : NSObject
- (MTLRenderPassColorAttachmentDescriptor *)objectAtIndexedSubscript:(NSUInteger)i;
- (void)setObject:(MTLRenderPassColorAttachmentDescriptor *)o atIndexedSubscript:(NSUInteger)i;
@end
@interface MTLRenderPassDescriptor : NSObject <NSCopying>
+ (instancetype)renderPassDescriptor;
@property (nonatomic, readonly) MTLRenderPassColorAttachmentDescriptorArray *colorAttachments;
@property (nonatomic, copy) MTLRenderPassDepthAttachmentDescriptor *depthAttachment;
@property (nonatomic, copy) MTLRenderPassStencilAttachmentDescriptor *stencilAttachment;
@property (nonatomic, strong) id<MTLBuffer> visibilityResultBuffer;
@property (nonatomic) NSUInteger renderTargetArrayLength; @property (nonatomic) NSUInteger renderTargetWidth; @property (nonatomic) NSUInteger renderTargetHeight;
@property (nonatomic) NSUInteger tileWidth; @property (nonatomic) NSUInteger tileHeight; @property (nonatomic) NSUInteger threadgroupMemoryLength;
@property (nonatomic) NSUInteger defaultRasterSampleCount; @property (nonatomic) NSUInteger imageblockSampleLength;
@end
@interface MTLPipelineBufferDescriptor : NSObject <NSCopying> @property (nonatomic) NSUInteger mutability; @end
@interface MTLComputePipelineDescriptor : NSObject <NSCopying>
@property (nonatomic, copy) NSString *label; @property (nonatomic, strong) id<MTLFunction> computeFunction;
@property (nonatomic) BOOL threadGroupSizeIsMultipleOfThreadExecutionWidth; @property (nonatomic) NSUInteger maxTotalThreadsPerThreadgroup;
@property (nonatomic, copy) MTLStageInputOutputDescriptor *stageInputDescriptor;
@property (nonatomic, readonly) NSMutableArray<MTLPipelineBufferDescriptor *> *buffers; @property (nonatomic, copy) NSArray *binaryArchives;
@property (nonatomic) BOOL supportIndirectCommandBuffers; @property (nonatomic, strong) id linkedFunctions;
@property (nonatomic) NSUInteger maxCallStackDepth; @property (nonatomic) BOOL supportAddingBinaryFunctions; @property (nonatomic, copy) NSArray *preloadedLibraries; @property (nonatomic, copy) NSArray *insertLibraries;
- (void)reset;
@end
@interface MTLHeapDescriptor : NSObject <NSCopying>
@property (nonatomic) NSUInteger size; @property (nonatomic) NSUInteger type; @property (nonatomic) NSUInteger storageMode;
@property (nonatomic) NSUInteger cpuCacheMode; @property (nonatomic) NSUInteger hazardTrackingMode; @property (nonatomic) NSUInteger resourceOptions;
@property (nonatomic) NSUInteger sparsePageSize;
@end
@interface MTLStencilDescriptor : NSObject <NSCopying>
@property (nonatomic) NSUInteger stencilCompareFunction; @property (nonatomic) NSUInteger stencilFailureOperation;
@property (nonatomic) NSUInteger depthFailureOperation; @property (nonatomic) NSUInteger depthStencilPassOperation;
@property (nonatomic) uint32_t readMask; @property (nonatomic) uint32_t writeMask;
@end
@interface MTLDepthStencilDescriptor : NSObject <NSCopying>
@property (nonatomic) NSUInteger depthCompareFunction; @property (nonatomic) BOOL depthWriteEnabled; @property (nonatomic, getter=isDepthWriteEnabled) BOOL depthWriteEnabled2_unused;
@property (nonatomic, copy) MTLStencilDescriptor *frontFaceStencil; @property (nonatomic, copy) MTLStencilDescriptor *backFaceStencil; @property (nonatomic, copy) NSString *label;
@end
@interface MTLSamplerDescriptor : NSObject <NSCopying>
@property (nonatomic) NSUInteger minFilter; @property (nonatomic) NSUInteger magFilter; @property (nonatomic) NSUInteger mipFilter;
@property (nonatomic) NSUInteger maxAnisotropy; @property (nonatomic) NSUInteger sAddressMode; @property (nonatomic) NSUInteger tAddressMode; @property (nonatomic) NSUInteger rAddressMode;
@property (nonatomic) NSUInteger borderColor; @property (nonatomic) BOOL normalizedCoordinates; @property (nonatomic) float lodMinClamp; @property (nonatomic) float lodMaxClamp;
@property (nonatomic) NSUInteger compareFunction; @property (nonatomic) BOOL supportArgumentBuffers; @property (nonatomic) float lodAverage; @property (nonatomic, copy) NSString *label;
@end
@interface MTLFunctionConstant : NSObject
@property (nonatomic, readonly) NSString *name; @property (nonatomic, readonly) MTLDataType type; @property (nonatomic, readonly) NSUInteger index; @property (nonatomic, readonly, getter=isRequired) BOOL required;
@end
@interface MTLFunctionConstantValues : NSObject <NSCopying>
- (void)setConstantValue:(const void *)v type:(NSUInteger)t atIndex:(NSUInteger)i;
- (void)setConstantValue:(const void *)v type:(NSUInteger)t withName:(NSString *)n;
- (void)setConstantValues:(const void *)v type:(NSUInteger)t withRange:(NSRange)r;
- (void)reset;
@end
@interface MTLFunctionDescriptor : NSObject <NSCopying>
+ (instancetype)functionDescriptor; @property (nonatomic, copy) NSString *name; @property (nonatomic, copy) NSString *specializedName;
@property (nonatomic, strong) MTLFunctionConstantValues *constantValues; @property (nonatomic) NSUInteger options;
@property (nonatomic, strong) MTLBinaryArchiveDescriptor *binaryArchives_unused;
@end
@interface MTLFunctionStitchingFunctionNode : NSObject @property (nonatomic, copy) NSString *name; @property (nonatomic, copy) NSArray *arguments; @property (nonatomic, copy) NSArray *controlDependencies; @end
@interface MTLFunctionStitchingGraph : NSObject <NSCopying> @property (nonatomic, copy) NSString *functionName; @property (nonatomic, copy) NSArray<MTLFunctionStitchingFunctionNode *> *nodes; @property (nonatomic, copy) NSArray *outputs; - (instancetype)initWithFunctionName:(NSString *)n nodes:(NSArray *)nodes outputs:(NSArray *)o; @end
@interface MTLStitchedLibraryDescriptor : NSObject <NSCopying> @property (nonatomic, copy) NSArray *functions; @property (nonatomic, copy) NSArray<MTLFunctionStitchingGraph *> *functionGraphs; @property (nonatomic, copy) NSArray *binaryFunctions; @end
@interface MTLTileRenderPipelineDescriptor : NSObject <NSCopying> @property (nonatomic, copy) NSString *label; @property (nonatomic, strong) id<MTLFunction> tileFunction; @property (nonatomic) NSUInteger rasterSampleCount; @property (nonatomic, readonly) MTLRenderPipelineColorAttachmentDescriptorArray *colorAttachments; @property (nonatomic, strong) MTLVertexDescriptor *vertexDescriptor; @property (nonatomic) NSUInteger threadgroupSizeMatchesTileSize; @property (nonatomic) NSUInteger maxTotalThreadsPerThreadgroup; @property (nonatomic) NSUInteger maxCallStackDepth;
@property (nonatomic) BOOL supportAddingBinaryFunctions; @property (nonatomic, readonly) NSMutableArray<MTLPipelineBufferDescriptor *> *tileBuffers; @property (nonatomic, copy) MTLLinkedFunctions *linkedFunctions; @property (nonatomic, copy) NSArray *binaryArchives; - (void)reset; @end
@interface MTLBinaryArchiveDescriptor : NSObject <NSCopying>
@property (nonatomic, copy) NSURL *url;
@end
@interface MTLCompileOptions : NSObject <NSCopying>
@property (nonatomic) NSUInteger languageVersion; @property (nonatomic) BOOL fastMathEnabled; @property (nonatomic) NSUInteger mathMode;
@property (nonatomic) NSUInteger mathFloatingPointFunctions; @property (nonatomic, copy) NSDictionary *preprocessorMacros;
@property (nonatomic, copy) NSArray *libraries; @property (nonatomic, copy) NSString *installName;
@property (nonatomic) NSUInteger libraryType; @property (nonatomic) NSUInteger optimizationLevel; @property (nonatomic) BOOL preserveInvariance;
@property (nonatomic) NSUInteger libraryType_unused;
@end
@interface MTLCommandBufferDescriptor : NSObject <NSCopying>
@property (nonatomic) BOOL retainedReferences; @property (nonatomic) NSUInteger errorOptions;
@end
@interface MTLLinkedFunctions : NSObject <NSCopying>
+ (instancetype)linkedFunctions; @property (nonatomic, copy) NSArray *functions; @property (nonatomic, copy) NSArray *privateFunctions; @property (nonatomic, copy) NSDictionary *groups;
@property (nonatomic, copy) NSArray *binaryFunctions;
@end
@interface MTLArgument : NSObject
@property (nonatomic, readonly) NSString *name; @property (nonatomic, readonly) NSUInteger type; @property (nonatomic, readonly) NSUInteger index;
@property (nonatomic, readonly, getter=isActive) BOOL active; @property (nonatomic, readonly) NSUInteger bufferAlignment; @property (nonatomic, readonly) NSUInteger bufferDataSize;
@property (nonatomic, readonly) NSUInteger bufferDataType; @property (nonatomic, readonly) id bufferStructType; @property (nonatomic, readonly) NSUInteger textureType;
@property (nonatomic, readonly) NSUInteger arrayLength;
@end
@interface MTLStructMember : NSObject
@property (nonatomic, readonly) NSString *name; @property (nonatomic, readonly) NSUInteger offset; @property (nonatomic, readonly) NSUInteger dataType;
@property (nonatomic, readonly) id structType; @property (nonatomic, readonly) id arrayType; @property (nonatomic, readonly) id pointerType; @property (nonatomic, readonly) id textureReferenceType;
@property (nonatomic, readonly) NSUInteger argumentIndex;
@end
@interface MTLStructType : NSObject @property (nonatomic, readonly) NSArray *members; - (id)memberByName:(NSString *)n; @end
@interface MTLArrayType : NSObject @property (nonatomic, readonly) NSUInteger elementType; @property (nonatomic, readonly) NSUInteger arrayLength; @property (nonatomic, readonly) NSUInteger stride;
@property (nonatomic, readonly) id elementStructType; @property (nonatomic, readonly) id elementArrayType; @property (nonatomic, readonly) id elementPointerType; @property (nonatomic, readonly) id elementTextureReferenceType; @end
@interface MTLPointerType : NSObject @property (nonatomic, readonly) NSUInteger elementType; @property (nonatomic, readonly) NSUInteger alignment; @property (nonatomic, readonly) NSUInteger dataSize; @property (nonatomic, readonly) NSUInteger access; @end
@interface MTLTextureReferenceType : NSObject @property (nonatomic, readonly) NSUInteger textureDataType; @property (nonatomic, readonly) NSUInteger textureType; @property (nonatomic, readonly) NSUInteger access; @property (nonatomic, readonly) BOOL isDepthTexture; @end
@interface MTLBinding : NSObject @property (nonatomic, readonly) NSString *name; @property (nonatomic, readonly) NSUInteger type; @property (nonatomic, readonly) NSUInteger index; @property (nonatomic, readonly) NSUInteger access; @property (nonatomic, readonly, getter=isUsed) BOOL used; @property (nonatomic, readonly, getter=isArgument) BOOL argument; @end
@interface MTLComputePipelineReflection : NSObject @property (nonatomic, readonly) NSArray *bindings; @property (nonatomic, readonly) NSArray *arguments; @end
@interface MTLRenderPipelineReflection : NSObject @property (nonatomic, readonly) NSArray *vertexBindings; @property (nonatomic, readonly) NSArray *fragmentBindings; @property (nonatomic, readonly) NSArray *tileBindings; @property (nonatomic, readonly) NSArray *vertexArguments; @property (nonatomic, readonly) NSArray *fragmentArguments; @end
@interface MTLSharedEventHandle : NSObject
@end

#ifdef __cplusplus
}
#endif
