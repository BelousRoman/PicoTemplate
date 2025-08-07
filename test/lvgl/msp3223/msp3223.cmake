cmake_minimum_required(VERSION 3.13)

if (NOT EXISTS ${DISPLAY_LIB})
    set(DISPLAY_LIB msp3223)
endif()

add_library(${DISPLAY_LIB} STATIC)

FILE(GLOB SOURCES CONFIGURE_DEPENDS
	${CMAKE_CURRENT_LIST_DIR}/msp3223/src/*.c
	${CMAKE_CURRENT_LIST_DIR}/ft6336u/src/*.c
	${CMAKE_CURRENT_LIST_DIR}/ili9341/src/*.c
	${CMAKE_CURRENT_LIST_DIR}/pio/src/*.c)

FILE(GLOB HEADERS CONFIGURE_DEPENDS
	${CMAKE_CURRENT_LIST_DIR}/msp3223/hdr
	${CMAKE_CURRENT_LIST_DIR}/ft6336u/hdr
	${CMAKE_CURRENT_LIST_DIR}/ili9341/hdr
	${CMAKE_CURRENT_LIST_DIR}/pio/hdr)

set(LIBS
	pico_stdlib
	hardware_gpio
    hardware_spi
    hardware_pwm
    hardware_i2c
	# hardware_dma
	hardware_pio
	# ${LVGL_LIB}
	)

if (${INCLUDE_FREERTOS} MATCHES true AND 
	${INCLUDE_FAT} MATCHES true)
	FILE(GLOB SD_SOURCES CONFIGURE_DEPENDS
		${CMAKE_CURRENT_LIST_DIR}/sd/src/*.c)

	FILE(GLOB SD_HEADERS CONFIGURE_DEPENDS
		${CMAKE_CURRENT_LIST_DIR}/sd/hdr)
	
	list(APPEND SOURCES 
		${SD_SOURCES})

	list(APPEND HEADERS 
		${SD_HEADERS}
		${PROJECT_DIR}/${FREERTOS_CFG_PATH}
		${PROJECT_DIR}/${FREERTOS_FAT_CFG_PATH})

	list(APPEND LIBS 
		${FREERTOS_LIB}
		${FREERTOS_FAT_LIB})
endif()

if (PICO_CYW43_SUPPORTED)
	list(APPEND HEADERS 
		${PROJECT_DIR}/${LWIP_CFG_PATH})

	if (${INCLUDE_FREERTOS} MATCHES true)
		list(APPEND LIBS 
			pico_cyw43_arch_lwip_sys_freertos)
	else()
		list(APPEND LIBS 
			pico_cyw43_arch_none)
	endif()
endif()

target_sources(${DISPLAY_LIB} PUBLIC
    ${SOURCES}
)

target_include_directories(${DISPLAY_LIB} PUBLIC
    ${HEADERS}
)

target_link_libraries(${DISPLAY_LIB}
	${LIBS}
)

pico_generate_pio_header(${DISPLAY_LIB} ${CMAKE_CURRENT_LIST_DIR}/spi.pio)

if (${INCLUDE_FREERTOS} MATCHES true AND 
	${INCLUDE_FAT} MATCHES true)
	add_compile_definitions(PICO_FREERTOS_BUILD)

	if (${INCLUDE_FAT} MATCHES true)
	add_compile_definitions(PICO_FAT_BUILD)
endif()
endif()

if(${INCLUDE_LVGL} MATCHES true)
	add_compile_definitions(PICO_LVGL_BUILD)
endif()
