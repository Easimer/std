include(CheckCXXCompilerFlag)
check_cxx_compiler_flag(-msimd128 HAS_WASM128)
check_cxx_compiler_flag(-msse4.2 HAS_SSE42)

# Defines these CMake vars:
# SN_STD_ARCHITECTURE: target CPU architecture; one of: [x64, a64, wasm32]
# SN_STD_PLATFORM_ID: target platform; one of: [win-ARCH, linux-ARCH, android-ARCH, wasm32]
#
# On Android only:
# SN_STD_ANDROID_ABI: target CPU architecture, as it's called by the Android toolchain; one of: [arm64-v8a, x86_64]

if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
  if(CMAKE_SYSTEM_PROCESSOR STREQUAL "ARM64")
    set(SN_STD_ARCHITECTURE "a64")
    set(SN_STD_ARCH 2)
  elseif(CMAKE_SYSTEM_PROCESSOR STREQUAL "AMD64")
    set(SN_STD_ARCHITECTURE "x64")
    set(SN_STD_ARCH 1)
  else()
    message(FATAL_ERROR "Unsupported target processor ${CMAKE_SYSTEM_PROCESSOR}")
  endif()

  set(SN_STD_SYSTEM 1)
  set(SN_STD_PLATFORM_ID "win-${SN_STD_ARCHITECTURE}")
elseif(CMAKE_SYSTEM_NAME STREQUAL "WindowsStore")
  if(CMAKE_SYSTEM_PROCESSOR STREQUAL "ARM64")
    set(SN_STD_ARCHITECTURE "a64")
    set(SN_STD_ARCH 2)
  elseif(CMAKE_SYSTEM_PROCESSOR STREQUAL "AMD64")
    set(SN_STD_ARCHITECTURE "x64")
    set(SN_STD_ARCH 1)
  else()
    message(FATAL_ERROR "Unsupported target processor ${CMAKE_SYSTEM_PROCESSOR}")
  endif()

  set(SN_STD_SYSTEM 2)
  set(SN_STD_PLATFORM_ID "uwp-${SN_STD_ARCHITECTURE}")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  if(CMAKE_SYSTEM_PROCESSOR STREQUAL "aarch64")
    set(SN_STD_ARCHITECTURE "a64")
    set(SN_STD_ARCH 2)
  elseif(CMAKE_SYSTEM_PROCESSOR STREQUAL "x86_64")
    set(SN_STD_ARCHITECTURE "x64")
    set(SN_STD_ARCH 1)
  else()
    message(FATAL_ERROR "Unsupported target processor ${CMAKE_SYSTEM_PROCESSOR}")
  endif()

  set(SN_STD_SYSTEM 3)
  set(SN_STD_PLATFORM_ID "linux-${SN_STD_ARCHITECTURE}")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Android")
  if(CMAKE_SYSTEM_PROCESSOR STREQUAL "aarch64")
    set(SN_STD_ARCHITECTURE "a64")
    set(SN_STD_ANDROID_ABI "arm64-v8a")
    set(SN_STD_ARCH 2)
  elseif(CMAKE_SYSTEM_PROCESSOR STREQUAL "x86_64")
    set(SN_STD_ARCHITECTURE "x64")
    set(SN_STD_ANDROID_ABI "x86_64")
    set(SN_STD_ARCH 1)
  else()
    message(FATAL_ERROR "Unsupported target processor ${CMAKE_SYSTEM_PROCESSOR}")
  endif()

  set(SN_STD_SYSTEM 4)
  set(SN_STD_PLATFORM_ID "android-${SN_STD_ARCHITECTURE}")
elseif(EMSCRIPTEN)
  set(SN_STD_ARCHITECTURE "wasm32")
  set(SN_STD_PLATFORM_ID "wasm32")
  set(SN_STD_SYSTEM 5)
  set(SN_STD_ARCH 3)
else()
  message(FATAL_ERROR "Unsupported target system ${CMAKE_SYSTEM_NAME}")
endif()

add_library(std-static STATIC)
target_sources(std-static
  PRIVATE
    Arena.cpp Arena.hpp
    Array.hpp
    Check.cpp Check.h
    Chronometry.c Chronometry.h
    CommandDecoder.hpp
    CommandEncoder.hpp
    CompilerInfo.h
    Defer.hpp
    FixedRingBuffer.hpp
    Hash.c Hash.h
    KhrTwoCall.hpp
    List.hpp
    log.h
    Modules.h
    Optional.hpp
    Path.cpp Path.hpp
    Pool.hpp
    RadixSort.hpp
    Random.h
    Ranges.hpp
    Result.hpp
    Sanitizer.h
    SegmentArray.hpp
    SignalTree.hpp
    Slice.hpp
    SliceStlString.hpp
    SliceStlVector.hpp
    SliceUtils.hpp
    Sort.hpp
    Strings.hpp
    SwissTable.cpp SwissTable.hpp
    Trie.hpp
    TrieStrKey.hpp
    Types.h
    Utils.cpp
    Uuid.cpp Uuid.hpp
    Vector.hpp
    VectorUtils.hpp
    VU128.c VU128.h
    WorkerPool.cpp WorkerPool.hpp

    # FIXME(danielm): now that these are compiled in std-static (these were
    # previously under a different target), in unity builds the OS headers
    # included by these files might clobber other files with macro definitions
    # like TRUE, far, etc. What was the reason behind the original change?
    os/Thread.cpp os/Thread.hpp
    os/Sync.cpp os/Sync.hpp

    json/Value.hpp
    json/Parser.cpp
    json/Parser.hpp
    json/Utils.hpp

    serializer/SegmentArrayWriter.hpp
    serializer/Serializer2.cpp
    serializer/Serializer2.hpp
    serializer/SliceReader.hpp
    serializer/Optional.hpp
    serializer/SwissTable.hpp

    log/log.c log/log.h
)
target_include_directories(std-static
  PUBLIC
    ..
)
target_wall_werror_SN(std-static)
set_property(TARGET std-static PROPERTY FOLDER "easimer/std")

target_compile_definitions(std-static
  PUBLIC
    SN_STD_ARCH=${SN_STD_ARCH}
    SN_STD_SYSTEM=${SN_STD_SYSTEM}
)

target_precompile_headers(std-static
  PRIVATE
    $<$<COMPILE_LANGUAGE:CXX>:"std/Slice.hpp">
)

if(MSVC)
  target_link_options(std-static PUBLIC "/alternatename:checkFail=checkFailDefault")
endif()

add_library(std-os INTERFACE)
target_link_libraries(std-os INTERFACE std-static)
set_property(TARGET std-os PROPERTY FOLDER "easimer/std")
add_library(std::os ALIAS std-os)

add_library(std-context SHARED)
target_sources(std-context
  PRIVATE
    ArenaTls.cpp
    TestRegistry.c
)
target_compile_definitions(std-context
  PRIVATE SN_STD_BUILDING=1
  INTERFACE SN_STD_BUILDING=0
)
target_wall_werror_SN(std-context)
set_property(TARGET std-context PROPERTY FOLDER "easimer/std")

if(MSVC)
  target_compile_options(std-context PRIVATE /GS-)
  target_link_options(std-context PRIVATE /incremental:no /opt:icf /opt:ref)
endif()

add_library(std INTERFACE)
target_link_libraries(std INTERFACE std-context std-static)
set_property(TARGET std PROPERTY FOLDER "easimer/std")

add_library(std::std ALIAS std)

if(SN_STD_BUILD_TESTS)
  add_executable(std-tests
    tests/entry.cpp
    tests/Arena.cpp
    tests/Array.cpp
    tests/Chronometry.cpp
    tests/CommandCodec.cpp
    tests/FixedRingBuffer.cpp
    tests/Endian.cpp
    tests/Json.cpp
    tests/KhrTwoCall.cpp
    tests/Log.cpp
    tests/Optional.cpp
    tests/Path.cpp
    tests/Pool.cpp
    tests/Random.cpp
    tests/Result.cpp
    tests/SegmentArray.cpp
    tests/Serializer.cpp
    tests/SIMD.cpp
    tests/Slice.cpp
    tests/Sort.cpp
    tests/Strings.cpp
    tests/SwissTable.cpp
    tests/Thread.cpp
    tests/Trie.cpp
    tests/Utils.cpp
    tests/Uuid.cpp
    tests/Vector.cpp
    tests/VU128.cpp

    tests/CompileC.c
  )
  target_link_libraries(std-tests PRIVATE std::test_exe std::os)
  target_wall_werror_SN(std-tests)
  set_property(TARGET std-tests PROPERTY FOLDER "easimer/std")
  set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT std-tests)
  add_test(
    NAME std-tests
    COMMAND $<TARGET_FILE:std-tests>
  )

  target_precompile_headers(std-tests
    PRIVATE
      $<$<COMPILE_LANGUAGE:CXX>:"std/Slice.hpp">
  )

  if(HAS_SSE42)
    target_compile_options(std-tests PRIVATE -msse4.2)
  endif()
  if(HAS_WASM128)
    # Even though the compiler flag checks have failed for `-msse*`, emcc does
    # support them and they need to be supplied to enable SSE emulation
    # TODO: remove -msse4.2 once we support simd128 natively
    target_compile_options(std-tests PRIVATE -msimd128 -msse4.2)
  endif()
endif()

if(SN_STD_BUILD_JSON_TEST_SUITE_RUNNER)
  add_executable(std-json_test_suite json_test_suite/entry.cpp)
  target_link_libraries(std-json_test_suite PRIVATE std-static std-context)
  target_wall_werror_SN(std-json_test_suite)
  set_property(TARGET std-json_test_suite PROPERTY FOLDER "easimer/std")
endif()
