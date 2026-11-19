# lithedit: the editor uses the SDK's legacy DirectDraw/Direct3D interfaces.
set(CMAKE_MFC_FLAG 2)
add_compile_options(/Zc:forScope- /FS)
add_definitions(-D_AFXDLL -D_MBCS -DBDEFS_MFC -D_SILENCE_STDEXT_HASH_DEPRECATION_WARNINGS)
include_directories(
    ../sdk/inc ../libs/lith ../libs/stdlith ../libs/ltamgr ../libs/dibmgr
    ../libs/dtxmgr ../libs/ltmem ../libs/rezmgr ../libs/genregmgr
    ../libs/ButeMgr ../libs/RegMgr ../libs/CryptMgr DEdit/Lightmap DEdit/draw
    PreProcessor shared/engine shared/engine/sys/win shared/world shared/model shared/packer)

file(GLOB_RECURSE world_sources shared/world/*.cpp)
file(GLOB lta_sources ../libs/ltamgr/*.cpp)
file(GLOB engine_sources shared/engine/*.cpp shared/engine/sys/win/*.cpp)
list(FILTER engine_sources EXCLUDE REGEX "/(dsys_interface|wave|nexus)\\.cpp$")
file(GLOB packer_common shared/packer/Packer*.cpp)
file(GLOB_RECURSE processor_sources PreProcessor/*.cpp)
list(FILTER processor_sources EXCLUDE REGEX "/LightFragmentMaker[.]cpp$")
file(GLOB_RECURSE editor_sources DEdit/*.cpp)
# lithedit: skip superseded dialogs and a file included by Texture.cpp.
list(FILTER editor_sources EXCLUDE REGEX "/(AddObjectDlg|AdvancedSelectPropertyDlg|PropPageOptionsLighting|TextureHelper)[.]cpp$")
# lithedit: editor-side lightmap preview files predate the current brush API.
list(FILTER editor_sources EXCLUDE REGEX "/Lightmap/")
file(GLOB model_sources shared/model/*.cpp)
# lithedit: model exporters and the original optimizer are separate tools.
list(FILTER model_sources EXCLUDE REGEX "/(indexedoptimize|ltaModel|smmempnproc|model_save|ltaSave)[.]cpp$")
file(GLOB dib_sources ../libs/dibmgr/*.cpp)

add_library(lithedit_tool_common STATIC ${lta_sources} ${engine_sources}
    ../sdk/inc/ltquatbase.cpp ../sdk/inc/LTEulerAngles.cpp)
target_link_libraries(lithedit_tool_common PUBLIC Lib_Lith Lib_StdLith winmm
    "${CMAKE_CURRENT_SOURCE_DIR}/shared/world/s3tc.lib")

add_library(PreProcessor SHARED ${processor_sources} ${packer_common} ${world_sources} DEdit/draw/Navigator.cpp)
target_include_directories(PreProcessor PRIVATE PreProcessor PreProcessor/Win PreProcessor/Packer_PC
    PreProcessor/Packer_PC/NvTriStrip)
target_link_libraries(PreProcessor PRIVATE lithedit_tool_common legacy_stdio_definitions "${CMAKE_SOURCE_DIR}/sdk/lib/TdGuard.lib")

add_executable(DEdit WIN32 ${editor_sources} ${model_sources} ${dib_sources} ${world_sources}
    shared/engine/dsys_interface.cpp ../libs/genregmgr/genregmgr.cpp
    ../libs/ButeMgr/butemgr.cpp ../libs/ButeMgr/arange.cpp ../libs/ButeMgr/avector.cpp
    ../libs/RegMgr/regmgr.cpp ../libs/CryptMgr/cryptmgr.cpp ../libs/CryptMgr/blowfish.cpp
    DEdit/dedit.rc)
target_compile_definitions(DEdit PRIVATE DIRECTEDITOR_BUILD DIRECT3D_VERSION=0x0700 DIRECTDRAW_VERSION=0x0700 PRE_FLOAT)
target_compile_options(DEdit PRIVATE
    "$<$<COMPILE_LANGUAGE:CXX>:/FI${CMAKE_CURRENT_SOURCE_DIR}/DEdit/StdAfx.h>"
    "$<$<COMPILE_LANGUAGE:CXX>:/FIbdefs.h>"
    "$<$<COMPILE_LANGUAGE:CXX>:/FIPreprocessorBase.h>"
    /MP4)
target_compile_definitions(PreProcessor PRIVATE PRE_FLOAT)
target_compile_options(PreProcessor PRIVATE /FIbdefs.h /FIPreprocessorBase.h)
get_filename_component(msvc_bin "${CMAKE_CXX_COMPILER}" DIRECTORY)
target_include_directories(DEdit PRIVATE DEdit "${msvc_bin}/../../../atlmfc/src/mfc")
file(GLOB editor_directories LIST_DIRECTORIES true DEdit/*)
foreach(directory IN LISTS editor_directories)
    if(IS_DIRECTORY "${directory}")
        target_include_directories(DEdit PRIVATE "${directory}")
    endif()
endforeach()
target_link_libraries(DEdit PRIVATE lithedit_tool_common Lib_RezMgr ddraw dxguid shlwapi legacy_stdio_definitions
    "${CMAKE_SOURCE_DIR}/sdk/lib/TdGuard.lib")

# lithedit: legacy x86 archives lack SafeSEH metadata and TdGuard requests LIBC.
set_target_properties(DEdit PreProcessor PROPERTIES LINK_FLAGS "/NODEFAULTLIB:LIBC /SAFESEH:NO")

file(GLOB winpacker_sources winpacker/*.cpp)
add_executable(winpacker WIN32 ${winpacker_sources} ${packer_common}
    shared/packer/AssociatePacker.cpp winpacker/winpacker.rc)
target_include_directories(winpacker BEFORE PRIVATE winpacker)
target_link_libraries(winpacker PRIVATE lithedit_tool_common legacy_stdio_definitions
    "${CMAKE_SOURCE_DIR}/sdk/lib/TdGuard.lib")
set_target_properties(winpacker PROPERTIES LINK_FLAGS "/NODEFAULTLIB:LIBC /SAFESEH:NO")
set_target_properties(PreProcessor PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIG>/packers")
add_dependencies(DEdit winpacker PreProcessor)
