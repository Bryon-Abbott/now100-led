idf_component_register(SRCS "app_main.cpp" "CtlLed.cpp"
                    INCLUDE_DIRS "."
                    REQUIRES aat_ctlmgr aat_devmgr esp-idf-cxx
                    )
