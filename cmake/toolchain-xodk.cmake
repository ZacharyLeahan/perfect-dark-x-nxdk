# XODK provides the compiler ABI, CRT, SDL3 and audio. The renderer retains
# GTT's patched pbkit and uses nxdk's companion C libraries.
cmake_minimum_required(VERSION 3.16)
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR i686)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(XBOX TRUE)
set(PD_XODK TRUE)
set(XODK_DIR "$ENV{XODK_DIR}" CACHE PATH "Unpacked XODK SDK")
set(NXDK_DIR "$ENV{NXDK_DIR}" CACHE PATH "Built nxdk checkout")
set(CMAKE_TRY_COMPILE_PLATFORM_VARIABLES XODK_DIR NXDK_DIR)
if(NOT EXISTS "${XODK_DIR}/make/print_flags.mk" OR NOT EXISTS "${NXDK_DIR}/lib/libpbkit.lib")
  message(FATAL_ERROR "Set XODK_DIR to the unpacked SDK and NXDK_DIR to a built nxdk checkout")
endif()
function(xodk_setting name variable)
  execute_process(COMMAND make -s --no-print-directory -f "${XODK_DIR}/make/print_flags.mk" "${name}"
    RESULT_VARIABLE status OUTPUT_VARIABLE value OUTPUT_STRIP_TRAILING_WHITESPACE)
  if(NOT status EQUAL 0)
    message(FATAL_ERROR "Could not query XODK setting ${name}")
  endif()
  set(${variable} "${value}" PARENT_SCOPE)
endfunction()
xodk_setting(cc CMAKE_C_COMPILER)
xodk_setting(cxx CMAKE_CXX_COMPILER)
xodk_setting(archiver CMAKE_AR)
xodk_setting(cflags CMAKE_C_FLAGS_INIT)
xodk_setting(cxxflags CMAKE_CXX_FLAGS_INIT)
xodk_setting(linkflags CMAKE_EXE_LINKER_FLAGS_INIT)
get_filename_component(llvm_bin "${CMAKE_C_COMPILER}" DIRECTORY)
find_program(XODK_LINKER NAMES lld-link HINTS "${llvm_bin}" REQUIRED)
set(CMAKE_CXX_LINK_EXECUTABLE "\"${XODK_LINKER}\" <LINK_FLAGS> -map -stack:65536 -out:<TARGET> <OBJECTS> <LINK_LIBRARIES>")
string(APPEND CMAKE_C_FLAGS_INIT " -fms-extensions -DXBOX=1")
string(APPEND CMAKE_CXX_FLAGS_INIT " -fms-extensions -DXBOX=1 -fno-exceptions -fno-rtti")
set(SDL2_INCLUDE_DIR "${CMAKE_CURRENT_LIST_DIR}/../port/src/xbox/sdl3")
include_directories(SYSTEM "${NXDK_DIR}/lib" "${NXDK_DIR}/lib/winapi" "${NXDK_DIR}/lib/pbkit" "${NXDK_DIR}/lib/xboxrt/vcruntime")
set(EXTRA_LIBRARIES
  "${NXDK_DIR}/lib/libpbkit.lib" "${NXDK_DIR}/lib/libnxdk_hal.lib" "${NXDK_DIR}/lib/libnxdk.lib"
  "${XODK_DIR}/lib/libxodk.a" "${XODK_DIR}/lib/libc++.a" "${XODK_DIR}/lib/libc++abi.a"
  "${XODK_DIR}/lib/libunwind.a" "${XODK_DIR}/lib/libc.a" "${XODK_DIR}/lib/libclang_rt.builtins.a"
  "${NXDK_DIR}/lib/xboxkrnl/libxboxkrnl.lib"
  "${NXDK_DIR}/lib/libxboxrt.lib" "${NXDK_DIR}/lib/libpdclib.lib")
set(CXBE_EXECUTABLE "${XODK_DIR}/bin/cxbe" CACHE FILEPATH "Native XODK cxbe executable")
find_program(XODK_READOBJ llvm-readobj HINTS "${llvm_bin}" REQUIRED)
find_program(XODK_OBJCOPY llvm-objcopy HINTS "${llvm_bin}" REQUIRED)
