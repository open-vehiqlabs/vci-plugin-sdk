cmake_minimum_required(VERSION 3.24)
project(vehiqlabs_vci VERSION 0.2.0 LANGUAGES C)

option(vehiqlabs_VCI_SAMPLE "Build the C sample plug-in" ${PROJECT_IS_TOP_LEVEL})
option(vehiqlabs_VCI_CPP_SAMPLE "Build the C++ sample plug-in and the tests of the C++ wrapper" ${PROJECT_IS_TOP_LEVEL})
option(vehiqlabs_VCI_STATIC_RUNTIME "Link the language runtime of the sample plug-ins statically, as a released plug-in does" ON)

add_library(vehiqlabs_vci INTERFACE)
add_library(vehiqlabs::vci ALIAS vehiqlabs_vci)
target_include_directories(vehiqlabs_vci INTERFACE $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)

if(NOT vehiqlabs_VCI_SAMPLE AND NOT vehiqlabs_VCI_CPP_SAMPLE)
	return()
endif()

find_package(Threads REQUIRED)

function(vehiqlabs_vci_target target)
	set_target_properties(${target} PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF CXX_STANDARD 23 CXX_STANDARD_REQUIRED ON
											   CXX_EXTENSIONS OFF C_VISIBILITY_PRESET hidden CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN ON)
	if(vehiqlabs_VCI_STATIC_RUNTIME)
		set_target_properties(${target} PROPERTIES MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
		target_link_options(${target} PRIVATE $<$<BOOL:${MINGW}>:-static>)
	endif()
	if(MSVC)
		target_compile_options(${target} PRIVATE /W4)
	else()
		target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wshadow)
	endif()
	target_link_libraries(${target} PRIVATE vehiqlabs::vci $<$<NOT:$<BOOL:${WIN32}>>:Threads::Threads>)
endfunction()

function(vehiqlabs_vci_plugin target)
	vehiqlabs_vci_target(${target})
	set_target_properties(${target} PROPERTIES PREFIX "")
	if(APPLE)
		set_target_properties(${target} PROPERTIES SUFFIX ".dylib")
	elseif(WIN32)
		target_sources(${target} PRIVATE sample/exports.def)
	endif()
endfunction()

if(vehiqlabs_VCI_SAMPLE)
	set(EXAMPLE_VCI_SOURCES sample/can.c sample/channel.c sample/example_vci.c sample/lock.c sample/uart.c)

	add_library(example_vci MODULE ${EXAMPLE_VCI_SOURCES})
	vehiqlabs_vci_plugin(example_vci)

	add_library(example_vci_static STATIC ${EXAMPLE_VCI_SOURCES})
	vehiqlabs_vci_target(example_vci_static)
	set_target_properties(example_vci_static PROPERTIES POSITION_INDEPENDENT_CODE ON)
	target_compile_definitions(example_vci_static PRIVATE vehiqlabs_VCI_STATIC)
endif()

if(vehiqlabs_VCI_CPP_SAMPLE)
	enable_language(CXX)
	enable_testing()

	add_library(example_cpp_vci MODULE sample/cpp/can.cpp sample/cpp/channel.cpp sample/cpp/example_cpp_vci.cpp)
	vehiqlabs_vci_plugin(example_cpp_vci)
	if(vehiqlabs_VCI_STATIC_RUNTIME AND NOT APPLE AND NOT WIN32)
		target_link_options(example_cpp_vci PRIVATE -static-libstdc++ -static-libgcc -Wl,--exclude-libs,ALL)
	endif()

	add_executable(vehiqlabs_vci_wrapper_test tests/wrapper.cpp tests/wrapper_channels.cpp tests/wrapper_devices.cpp)
	vehiqlabs_vci_target(vehiqlabs_vci_wrapper_test)
	add_test(NAME vehiqlabs_vci_wrapper COMMAND vehiqlabs_vci_wrapper_test)

	if(vehiqlabs_VCI_SAMPLE)
		add_executable(vehiqlabs_vci_samples_test tests/samples.cpp tests/samples_can.cpp tests/samples_can_failures.cpp tests/samples_can_setups.cpp tests/samples_entry.cpp tests/samples_support.cpp tests/samples_uart.cpp tests/samples_uart_patterns.cpp)
		vehiqlabs_vci_target(vehiqlabs_vci_samples_test)
		target_include_directories(vehiqlabs_vci_samples_test PRIVATE sample)
		target_link_libraries(vehiqlabs_vci_samples_test PRIVATE ${CMAKE_DL_LIBS})
		add_dependencies(vehiqlabs_vci_samples_test example_vci example_cpp_vci)
		foreach(plugin example_vci example_cpp_vci)
			add_test(NAME ${plugin} COMMAND vehiqlabs_vci_samples_test $<TARGET_FILE:${plugin}> ${plugin})
		endforeach()
	endif()

	add_library(vehiqlabs_vci_accepted OBJECT tests/rejected.cpp)
	vehiqlabs_vci_target(vehiqlabs_vci_accepted)

	include(tests/rejected.cmake)
endif()
