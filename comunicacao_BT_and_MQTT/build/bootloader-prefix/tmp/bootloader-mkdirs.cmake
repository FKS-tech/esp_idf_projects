# Distributed under the OSI-approved BSD 3-Clause License.  See accompanying
# file Copyright.txt or https://cmake.org/licensing for details.

cmake_minimum_required(VERSION 3.5)

file(MAKE_DIRECTORY
  "/home/f-k-s/esp/esp-idf/components/bootloader/subproject"
  "/home/f-k-s/esp/projetos/comunicacao_BT_and_MQTT/build/bootloader"
  "/home/f-k-s/esp/projetos/comunicacao_BT_and_MQTT/build/bootloader-prefix"
  "/home/f-k-s/esp/projetos/comunicacao_BT_and_MQTT/build/bootloader-prefix/tmp"
  "/home/f-k-s/esp/projetos/comunicacao_BT_and_MQTT/build/bootloader-prefix/src/bootloader-stamp"
  "/home/f-k-s/esp/projetos/comunicacao_BT_and_MQTT/build/bootloader-prefix/src"
  "/home/f-k-s/esp/projetos/comunicacao_BT_and_MQTT/build/bootloader-prefix/src/bootloader-stamp"
)

set(configSubDirs )
foreach(subDir IN LISTS configSubDirs)
    file(MAKE_DIRECTORY "/home/f-k-s/esp/projetos/comunicacao_BT_and_MQTT/build/bootloader-prefix/src/bootloader-stamp/${subDir}")
endforeach()
if(cfgdir)
  file(MAKE_DIRECTORY "/home/f-k-s/esp/projetos/comunicacao_BT_and_MQTT/build/bootloader-prefix/src/bootloader-stamp${cfgdir}") # cfgdir has leading slash
endif()
