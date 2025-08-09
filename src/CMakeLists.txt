# Only include the files we actually need
find_package(nlohmann_json REQUIRED)
add_executable(market_data_aggregator
    main.cpp
    orderbook.cpp
    exchanges/binance_adapter.cpp
    ui.cpp
    http_server.cpp
    symbol_manager.cpp
)

target_include_directories(market_data_aggregator PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(market_data_aggregator PRIVATE ixwebsocket nlohmann_json::nlohmann_json httplib::httplib)