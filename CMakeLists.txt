cmake_minimum_required(VERSION 3.10)
project(pena C)
add_executable(pena main.c game.c fx.c)
target_link_libraries(pena pspdebug pspdisplay pspge pspctrl pspaudiolib pspaudio)
create_pbp_file(TARGET pena ICON_PATH NULL BACKGROUND_PATH NULL PREVIEW_PATH NULL
  TITLE "Pena dan Abu" BUILD_PRX)
