idf_component_register(SRCS "main.c" "dashboard.c" "mock_data.c" PRIV_REQUIRES log zengadget_board)
target_compile_definitions(${COMPONENT_LIB} PRIVATE ZENGADGET_BOARD="${ZENGADGET_BOARD}")
