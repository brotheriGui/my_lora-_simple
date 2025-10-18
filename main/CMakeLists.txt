idf_component_register(SRCS  "app_lora.c" 
                            "app_main.c" "board/lora.c" "board/wifi.c" "board/onenet.c" "object/slavelist.c"
                    INCLUDE_DIRS "."  "./board" "./object")
