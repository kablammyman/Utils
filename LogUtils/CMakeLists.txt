
project(LogUtils)
include_directories(../StringUtils)
#for TCPOutput: only a program that uses TCPOutput has to link NetUtils (after LogUtils)
include_directories(../NetUtils)

file(GLOB SOURCES
	${PROJECT_SOURCE_DIR}/*.h
	${PROJECT_SOURCE_DIR}/*.cpp)

if (NOT WIN32)
list(REMOVE_ITEM SOURCES ${PROJECT_SOURCE_DIR}/WindowsEventLogOutput.cpp)
list(REMOVE_ITEM SOURCES ${PROJECT_SOURCE_DIR}/WindowsEventLogOutput.h)
endif()

ADD_LIBRARY(LogUtils ${SOURCES})



