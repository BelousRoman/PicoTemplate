cmake_minimum_required(VERSION 3.13)

FILE(GLOB SOURCES CONFIGURE_DEPENDS
	${PROJECT_DIR}/main.c)

FILE(GLOB HEADERS CONFIGURE_DEPENDS
	${CMAKE_CURRENT_LIST_DIR})

set(LIBS
	pico_stdlib
	hardware_adc
)

if (PICO_CYW43_SUPPORTED)
	list(APPEND HEADERS 
		${PROJECT_DIR}/${LWIP_CFG_PATH})
	
	list(APPEND LIBS 
		pico_cyw43_arch_none)
endif()

# Add headers and sources
add_executable(${PROJECT_NAME}
	# ${PROJECT_DIR}/main.c
	${SOURCES}
)

target_include_directories(${PROJECT_NAME} PRIVATE
	# ${CMAKE_CURRENT_LIST_DIR}
	${HEADERS}
)

# Include config files for FreeRTOS
# if (PICO_CYW43_SUPPORTED)
# 	target_include_directories(${PROJECT_NAME} PRIVATE
# 		${PROJECT_DIR}/${LWIP_CFG_PATH}
# 	)
# endif()

# Add libraries to the build
target_link_libraries(${PROJECT_NAME}
	# pico_stdlib
	# hardware_adc
	${LIBS}
)

# # Link library to project with 'W' postfix
# if (PICO_CYW43_SUPPORTED)
#     target_link_libraries(${PROJECT_NAME} 
#         pico_cyw43_arch_none
#     )
# endif()
