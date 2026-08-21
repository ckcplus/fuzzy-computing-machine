cmake_minimum_required(VERSION 3.19)
project(untitled1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Network Sql Concurrent)

qt_standard_project_setup()

qt_add_executable(untitled1
    WIN32 MACOSX_BUNDLE
    main.cpp
    src/ChatMessage.h
    src/ILLMProvider.h
    src/OllamaProvider.h
    src/OllamaProvider.cpp
    src/Database.h
    src/Database.cpp
    src/ChatEngine.h
    src/ChatEngine.cpp
    src/MarkdownRenderer.h
    src/MarkdownRenderer.cpp
    src/CodeHighlighter.h
    src/CodeHighlighter.cpp
    src/MessageBubble.h
    src/MessageBubble.cpp
    src/MessageInput.h
    src/MessageInput.cpp
    src/ChatWidget.h
    src/ChatWidget.cpp
    src/MainWindow.h
    src/MainWindow.cpp
    src/VisionEngine.h
    src/VisionEngine.cpp
    src/DocumentImporter.h
    src/DocumentImporter.cpp
    src/TextChunker.h
    src/TextChunker.cpp
    src/EmbeddingService.h
    src/EmbeddingService.cpp
    src/VectorStore.h
    src/VectorStore.cpp
    src/RagManager.h
    src/RagManager.cpp
    src/ITool.h
    src/ToolRegistry.h
    src/ToolRegistry.cpp
    src/Tools.h
    src/Tools.cpp
    src/AgentRouter.h
    src/AgentRouter.cpp
    src/KnowledgeBaseWidget.h
    src/KnowledgeBaseWidget.cpp
)

target_include_directories(untitled1 PRIVATE src)

if(MSVC)
    target_compile_options(untitled1 PRIVATE /FI stdext_compat.h)
endif()

target_link_libraries(untitled1
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Network
        Qt::Sql
        Qt::Concurrent
)

install(TARGETS untitled1
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET untitled1
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
