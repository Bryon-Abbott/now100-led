idf_component_register(SRCS "app_main.cpp" "CtlLed.cpp"
                    INCLUDE_DIRS "."
                    REQUIRES aat_ctlmgr aat_devmgr aat_protobuf aat_util esp-idf-cxx
                    )
