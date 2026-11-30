cmake_minimum_required(VERSION 3.24)
project(vehiqlabs_vci VERSION 0.1.0 LANGUAGES C)

option(VEHIQLABS_VCI_SAMPLE "Build the sample plug-in" ON)

add_library(vehiqlabs_vci INTERFACE)
add_library(vehiqlabs::vci ALIAS vehiqlabs_vci)
target_include_directories(vehiqlabs_vci INTERFACE $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)

if(NOT VEHIQLABS_VCI_SAMPLE)
	return()
endif()

find_package(Threads REQUIRED)

function(vehiqlabs_vci_sample_target target)
	set_target_properties(${target} PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF C_VISIBILITY_PRESET hidden)
	if(MSVC)
		target_compile_options(${target} PRIVATE /W4)
	else()
		target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
	endif()
	target_link_libraries(${target} PRIVATE vehiqlabs::vci)
endfunction()

set(VEHIQLABS_VCI_SAMPLE_SOURCES sample/can.c sample/channel.c sample/lock.c sample/sample.c sample/uart.c)

add_library(vehiqlabs_vci_sample MODULE ${VEHIQLABS_VCI_SAMPLE_SOURCES})
set_target_properties(vehiqlabs_vci_sample PROPERTIES PREFIX "")
if(APPLE)
	set_target_properties(vehiqlabs_vci_sample PROPERTIES SUFFIX ".dylib")
endif()
vehiqlabs_vci_sample_target(vehiqlabs_vci_sample)
target_link_libraries(vehiqlabs_vci_sample PRIVATE $<$<NOT:$<BOOL:${WIN32}>>:Threads::Threads>)
target_link_options(vehiqlabs_vci_sample PRIVATE $<$<BOOL:${MINGW}>:-static>)
if(WIN32)
	target_sources(vehiqlabs_vci_sample PRIVATE sample/vehiqlabs_vci_sample.def)
endif()

add_library(vehiqlabs_vci_sample_static STATIC ${VEHIQLABS_VCI_SAMPLE_SOURCES})
vehiqlabs_vci_sample_target(vehiqlabs_vci_sample_static)
set_target_properties(vehiqlabs_vci_sample_static PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(vehiqlabs_vci_sample_static PUBLIC $<$<NOT:$<BOOL:${WIN32}>>:Threads::Threads>)
target_compile_definitions(vehiqlabs_vci_sample_static PRIVATE vehiqlabs_VCI_STATIC)
