cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
project(FooYC20 VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)

include(FetchContent)
FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE GIT_TAG 8.0.14)
FetchContent_MakeAvailable(juce)
FetchContent_Declare(yc20 GIT_REPOSITORY https://github.com/sampov2/foo-yc20 GIT_TAG 00769482ddc0920f642aeea3ea29d3f0795241eb)
FetchContent_MakeAvailable(yc20)

# Tiny stand-ins for the old Faust headers, so Faust need not be installed
set(C ${CMAKE_BINARY_DIR}/compat)
file(WRITE ${C}/faust/audio/dsp.h "#pragma once
#ifndef FAUSTFLOAT
#define FAUSTFLOAT float
#endif
class UI;
class dsp { protected: int fSamplingFreq = 0; public: virtual ~dsp() {} virtual void init(int) = 0;
 virtual void buildUserInterface(UI*) = 0; virtual void compute(int, float**, float**) = 0; };
")
file(WRITE ${C}/faust/gui/UI.h "#pragma once
#ifndef FAUSTFLOAT
#define FAUSTFLOAT float
#endif
class UI { public: virtual ~UI() {}
 virtual void openFrameBox(const char*) = 0;
 virtual void openTabBox(const char*) = 0;
 virtual void openHorizontalBox(const char*) = 0;
 virtual void openVerticalBox(const char*) = 0;
 virtual void closeBox() = 0;
 virtual void declare(float*, const char*, const char*) = 0;
 virtual void addButton(const char*, float*) = 0;
 virtual void addCheckButton(const char*, float*) = 0;
 virtual void addVerticalSlider(const char*, float*, float, float, float, float) = 0;
 virtual void addHorizontalSlider(const char*, float*, float, float, float, float) = 0;
 virtual void addNumEntry(const char*, float*, float, float, float, float) = 0;
 virtual void addHorizontalBargraph(const char*, float*, float, float) = 0;
 virtual void addVerticalBargraph(const char*, float*, float, float) = 0;
};
")
file(WRITE ${C}/faust/gui/meta.h "#pragma once
struct Meta { virtual void declare(const char*, const char*) {} };
")

juce_add_plugin(FooYC20
  PRODUCT_NAME "Foo YC20" COMPANY_NAME "FooYC20"
  PLUGIN_MANUFACTURER_CODE Fooy PLUGIN_CODE Yc20
  FORMATS AU VST3 Standalone
  IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE)
set(S ${yc20_SOURCE_DIR}/src)
file(GLOB ART ${yc20_SOURCE_DIR}/graphics/background-*.png ${yc20_SOURCE_DIR}/graphics/*_[0-3].png
  ${yc20_SOURCE_DIR}/graphics/potentiometer.png ${yc20_SOURCE_DIR}/graphics/license.png)
juce_add_binary_data(Art SOURCES ${ART})
set_target_properties(Art PROPERTIES POSITION_INDEPENDENT_CODE TRUE)
set_source_files_properties(${S}/yc20-precalc.c PROPERTIES LANGUAGE CXX)
# The old engine code relies on headers that Apple's compiler does not include for it
set_source_files_properties(${S}/foo-yc20.cpp ${S}/faust-dsp-plugin.cpp ${S}/yc20-precalc.c
  PROPERTIES COMPILE_OPTIONS "-include;cstddef;-include;cstdlib;-include;cstring;-include;cmath;-include;cstdio")
target_sources(FooYC20 PRIVATE Plugin.cpp ${S}/foo-yc20.cpp ${S}/faust-dsp-plugin.cpp ${S}/yc20-precalc.c)
target_include_directories(FooYC20 PRIVATE ${C} ${yc20_SOURCE_DIR}/include ${S})
target_compile_definitions(FooYC20 PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 __cdecl=)
target_link_libraries(FooYC20 PRIVATE Art juce::juce_audio_utils)
