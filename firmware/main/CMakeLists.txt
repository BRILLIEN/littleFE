idf_component_register(SRCS main.c board.c ble.c ../../core/pet.c ../../core/aim.c ../../core/brain.c ../../core/checkin.c ../../core/growth.c ../../face/cat_face.c ../../face/cat_moods.c
                       INCLUDE_DIRS . ../../face ../../core
                       REQUIRES driver esp_lcd esp_timer esp_psram spi_flash es8311 es7210 bt nvs_flash)
