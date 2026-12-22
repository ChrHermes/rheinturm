file(STRINGS "${CMAKE_CURRENT_LIST_DIR}/../../VERSION" RHEINTURM_VERSION)
configure_file("../../core/include/rheinturm/version.hpp.in" "${CMAKE_CURRENT_BINARY_DIR}/generated/rheinturm/version.hpp" @ONLY)
idf_component_register(SRCS "main.cpp" "../../core/src/core.cpp" "../../core/src/service.cpp"
 INCLUDE_DIRS "${CMAKE_CURRENT_BINARY_DIR}/generated" "." "../../core/include" "../../third_party" "../board_profiles"
 REQUIRES esp_driver_rmt esp_http_server esp_wifi esp_netif nvs_flash app_update esp_timer esp_event mbedtls esp_driver_gpio bootloader_support)
target_compile_features(${COMPONENT_LIB} PUBLIC cxx_std_17)

set_property(TARGET ${COMPONENT_LIB} PROPERTY CXX_STANDARD 17)

if(CONFIG_IDF_TARGET_ESP32)
  if(NOT RHEINTURM_LED_GPIO MATCHES "^(2|4|5|1[2-9]|2[1-3]|2[5-7]|3[23])$")
    message(FATAL_ERROR "Specify the board's LED output with -D RHEINTURM_LED_GPIO=<gpio>")
  endif()
  target_compile_definitions(${COMPONENT_LIB} PRIVATE RHEINTURM_LED_GPIO=${RHEINTURM_LED_GPIO})
endif()
