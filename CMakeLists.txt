cmake_minimum_required(VERSION 3.24)
project(vehiqlabs_vci VERSION 0.2.0 LANGUAGES C)

option(VEHIQLABS_VCI_SAMPLE "Build the C sample plug-in" ${PROJECT_IS_TOP_LEVEL})
option(VEHIQLABS_VCI_CPP_SAMPLE "Build the C++ sample plug-in and the tests of the C++ wrapper" ${PROJECT_IS_TOP_LEVEL})

add_library(vehiqlabs_vci INTERFACE)
add_library(vehiqlabs::vci ALIAS vehiqlabs_vci)
target_include_directories(vehiqlabs_vci INTERFACE $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)

if(NOT VEHIQLABS_VCI_SAMPLE AND NOT VEHIQLABS_VCI_CPP_SAMPLE)
	return()
endif()

find_package(Threads REQUIRED)

function(vehiqlabs_vci_target target)
	set_target_properties(${target} PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF CXX_STANDARD 23 CXX_STANDARD_REQUIRED ON
											   CXX_EXTENSIONS OFF C_VISIBILITY_PRESET hidden CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN ON
											   MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
	if(MSVC)
		target_compile_options(${target} PRIVATE /W4)
	else()
		target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wshadow)
	endif()
	target_link_libraries(${target} PRIVATE vehiqlabs::vci $<$<NOT:$<BOOL:${WIN32}>>:Threads::Threads>)
	target_link_options(${target} PRIVATE $<$<BOOL:${MINGW}>:-static>)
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

if(VEHIQLABS_VCI_SAMPLE)
	set(EXAMPLE_VCI_SOURCES sample/can.c sample/channel.c sample/example_vci.c sample/lock.c sample/uart.c)

	add_library(example_vci MODULE ${EXAMPLE_VCI_SOURCES})
	vehiqlabs_vci_plugin(example_vci)

	add_library(example_vci_static STATIC ${EXAMPLE_VCI_SOURCES})
	vehiqlabs_vci_target(example_vci_static)
	set_target_properties(example_vci_static PROPERTIES POSITION_INDEPENDENT_CODE ON)
	target_compile_definitions(example_vci_static PRIVATE vehiqlabs_VCI_STATIC)
endif()

if(VEHIQLABS_VCI_CPP_SAMPLE)
	enable_language(CXX)
	enable_testing()

	add_library(example_cpp_vci MODULE sample/cpp/example_cpp_vci.cpp)
	vehiqlabs_vci_plugin(example_cpp_vci)
	if(NOT APPLE AND NOT WIN32)
		target_link_options(example_cpp_vci PRIVATE -static-libstdc++ -static-libgcc -Wl,--exclude-libs,ALL)
	endif()

	add_executable(vehiqlabs_vci_wrapper_test tests/wrapper.cpp)
	vehiqlabs_vci_target(vehiqlabs_vci_wrapper_test)
	add_test(NAME vehiqlabs_vci_wrapper COMMAND vehiqlabs_vci_wrapper_test)

	if(VEHIQLABS_VCI_SAMPLE)
		add_executable(vehiqlabs_vci_samples_test tests/samples.cpp)
		vehiqlabs_vci_target(vehiqlabs_vci_samples_test)
		target_link_libraries(vehiqlabs_vci_samples_test PRIVATE ${CMAKE_DL_LIBS})
		add_dependencies(vehiqlabs_vci_samples_test example_vci example_cpp_vci)
		foreach(plugin example_vci example_cpp_vci)
			add_test(NAME ${plugin} COMMAND vehiqlabs_vci_samples_test $<TARGET_FILE:${plugin}> ${plugin})
		endforeach()
	endif()

	add_library(vehiqlabs_vci_accepted OBJECT tests/rejected.cpp)
	vehiqlabs_vci_target(vehiqlabs_vci_accepted)

	set(rejected_cases FLUSH_MISSING FLUSH_UNDECLARED RUNNING_WITHOUT_CAN BIT_WITHOUT_MEMBER MEMBER_WITHOUT_BIT TEXT)
	set(rejected_messages "FLUSH needs flush" "FLUSH is not declared" "CAN_RUNNING needs CAN" "RESET is declared exactly" "RESET is declared exactly"
						  "invalid_text_literal")
	foreach(case message IN ZIP_LISTS rejected_cases rejected_messages)
		string(TOLOWER ${case} name)
		add_library(vehiqlabs_vci_rejected_${name} OBJECT EXCLUDE_FROM_ALL tests/rejected.cpp)
		vehiqlabs_vci_target(vehiqlabs_vci_rejected_${name})
		target_compile_definitions(vehiqlabs_vci_rejected_${name} PRIVATE REJECTED_${case})
		add_test(NAME vehiqlabs_vci_rejected_${name} COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target vehiqlabs_vci_rejected_${name} --config $<CONFIG>)
		set_tests_properties(vehiqlabs_vci_rejected_${name} PROPERTIES PASS_REGULAR_EXPRESSION "${message}")
	endforeach()
endif()
