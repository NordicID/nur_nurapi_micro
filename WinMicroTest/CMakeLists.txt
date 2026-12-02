cmake_minimum_required(VERSION 3.20)
project(uAPITest C)

set(SOURCES
    ../src/NurMicroApi.c
    uAPITest/SerialTransport.c
    uAPITest/uAPITest.c
)
set(HEADERS
    ../src/NurApiConfig.h
    ../src/NurMicroApi.h
    ../src/NurProtocol.h
    uAPITest/targetver.h
)
add_executable(uAPITest ${SOURCES} ${HEADERS})
target_include_directories(uAPITest PRIVATE ../src) # relative includes
if(WIN32)
    target_link_libraries(uAPITest ws2_32)
endif()

