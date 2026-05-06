cmake_minimum_required(VERSION 3.20)
project(knowledge-desktop VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ─── Output directory ──────────────────────────────────────
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# ─── Platform detection ────────────────────────────────────
if(WIN32)
    add_compile_definitions(_WIN32 WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
    set(PLATFORM_SOURCES src/bridge/platform/win_webview2_bridge.cpp)
endif()

# ─── Source files ──────────────────────────────────────────
set(SRC_FILES
    src/main.cpp
    # Core - Storage
    src/core/storage/database.cpp
    src/core/storage/knowledge_dao.cpp
    src/core/storage/document_dao.cpp
    src/core/storage/folder_dao.cpp
    src/core/storage/tag_dao.cpp
    src/core/storage/link_dao.cpp
    # Core - Indexer (M1 skeleton)
    src/core/indexer/fts_indexer.cpp
    src/core/indexer/vector_indexer.cpp
    src/core/indexer/chunker.cpp
    # Core - Parser (M1 skeleton)
    src/core/parser/base_parser.cpp
    src/core/parser/parser_factory.cpp
    src/core/parser/md_parser.cpp
    src/core/parser/pdf_parser.cpp
    src/core/parser/office_parser.cpp
    src/core/parser/html_parser.cpp
    src/core/parser/code_parser.cpp
    # Core - Search (M1 skeleton)
    src/core/search/search_engine.cpp
    src/core/search/query_parser.cpp
    src/core/search/hybrid_ranker.cpp
    # Core - AI (M1 skeleton)
    src/core/ai/llm_service.cpp
    src/core/ai/embedding_service.cpp
    src/core/ai/rag_pipeline.cpp
    # Core - FS (M1 skeleton)
    src/core/fs/file_manager.cpp
    src/core/fs/file_watcher.cpp
    src/core/fs/backup_manager.cpp
    # Core - Security (M1 skeleton)
    src/core/security/encryptor.cpp
    # Bridge
    src/bridge/js_bridge.cpp
    src/bridge/command_registry.cpp
    # Utils
    src/utils/config.cpp
    src/utils/uuid_generator.cpp
    src/utils/hash_utils.cpp
    ${PLATFORM_SOURCES}
)

set(HEADER_FILES
    src/core/storage/database.h
    src/core/storage/knowledge_dao.h
    src/core/storage/document_dao.h
    src/core/storage/folder_dao.h
    src/core/storage/tag_dao.h
    src/core/storage/link_dao.h
    src/core/indexer/fts_indexer.h
    src/core/indexer/vector_indexer.h
    src/core/indexer/chunker.h
    src/core/parser/base_parser.h
    src/core/parser/parser_factory.h
    src/core/parser/md_parser.h
    src/core/parser/pdf_parser.h
    src/core/parser/office_parser.h
    src/core/parser/html_parser.h
    src/core/parser/code_parser.h
    src/core/search/search_engine.h
    src/core/search/query_parser.h
    src/core/search/hybrid_ranker.h
    src/core/ai/llm_service.h
    src/core/ai/embedding_service.h
    src/core/ai/rag_pipeline.h
    src/core/fs/file_manager.h
    src/core/fs/file_watcher.h
    src/core/fs/backup_manager.h
    src/core/security/encryptor.h
    src/bridge/js_bridge.h
    src/bridge/command_registry.h
    src/utils/logger.h
    src/utils/config.h
    src/utils/uuid_generator.h
    src/utils/hash_utils.h
)

source_group("Source Files" FILES ${SRC_FILES})
source_group("Header Files" FILES ${HEADER_FILES})

# ─── Vendored libraries ────────────────────────────────────
add_subdirectory(third_party/vendor_cmake)

# ─── Executable target ─────────────────────────────────────
add_executable(${PROJECT_NAME} ${SRC_FILES} ${HEADER_FILES})

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/third_party
)

find_package(SQLite3 REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(spdlog CONFIG REQUIRED)

target_link_libraries(${PROJECT_NAME} PRIVATE
    SQLite::SQLite3
    nlohmann_json::nlohmann_json
    spdlog::spdlog
)

if(WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE ole32 shell32 shlwapi user32 gdi32 comctl32)
endif()

option(EMBED_FRONTEND "Embed frontend dist into binary" ON)
if(EMBED_FRONTEND)
    target_compile_definitions(${PROJECT_NAME} PRIVATE EMBED_FRONTEND=1)
endif()
