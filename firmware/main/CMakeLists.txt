idf_component_register(SRCS main.c board.c ../../face/cat_face.c ../../face/cat_moods.c
                       INCLUDE_DIRS . ../../face
                       REQUIRES driver esp_lcd esp_timer esp_psram spi_flash es8311 es7210)
