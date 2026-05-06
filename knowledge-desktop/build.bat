@echo off
setlocal EnableDelayedExpansion
set "VCVAR=C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat"
set "BASE=D:\MyAI\studytxt\knowledge-desktop"
set "SRC=%BASE%\src"
set "TP=%BASE%\third_party"
set "OUT=%BASE%\build"
set "CF=/std:c++17 /EHsc /W3 /MD /O2 /DUNICODE /D_UNICODE /DWIN32 /D_WINDOWS /D_WIN64 /utf-8 /I%TP% /I%TP%\sqlite3 /I%TP%\spdlog /I%SRC%"
set "LIBS=user32.lib gdi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib comctl32.lib shlwapi.lib advapi32.lib comdlg32.lib"

if not exist "%OUT%" mkdir "%OUT%"
echo === M2 Build V3.1 ===

call "%VCVAR%" x64 >nul 2>&1
echo [MSVC ready]

cl /c %CF% /DSQLITE_THREADSAFE=1 /DSQLITE_OMIT_LOAD_EXTENSION "%TP%\sqlite3\sqlite3.c" /Fo:"%OUT%\sqlite3.obj" >nul 2>&1
if errorlevel 1 echo [FAIL] sqlite3 && exit /b 1
echo [1] sqlite3.c OK

rc /fo"%OUT%\resource.res" "%SRC%\ui\resource.rc" >nul 2>&1
if errorlevel 1 (
    echo [WARN] rc failed, trying with full path...
    "C:\Program Files (x86)\Windows Kits\10\bin\10.0.22621.0\x64\rc.exe" /fo"%OUT%\resource.res" "%SRC%\ui\resource.rc" >nul 2>&1
    if errorlevel 1 echo [WARN] resource.rc skipped
)
echo [2] resource done

echo.
echo [3] Compiling sources ...
set "OBJS="
set "ERR=0"

cl /c %CF% "%SRC%\main.cpp" /Fo:"%OUT%\main.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL main.cpp & cl /c %CF% "%SRC%\main.cpp" /Fo:"%OUT%\main.obj" & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\main.obj" )

cl /c %CF% "%SRC%\engine\app_core.cpp" /Fo:"%OUT%\app_core.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL app_core.cpp & cl /c %CF% "%SRC%\engine\app_core.cpp" /Fo:"%OUT%\app_core.obj" & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\app_core.obj" )

cl /c %CF% "%SRC%\engine\managers\kb_manager.cpp" /Fo:"%OUT%\kb_manager.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL kb_manager & cl /c %CF% "%SRC%\engine\managers\kb_manager.cpp" /Fo:"%OUT%\kb_manager.obj" & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\kb_manager.obj" )

cl /c %CF% "%SRC%\engine\managers\doc_manager.cpp" /Fo:"%OUT%\doc_manager.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL doc_manager & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\doc_manager.obj" )

cl /c %CF% "%SRC%\engine\managers\folder_manager.cpp" /Fo:"%OUT%\folder_manager.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL folder_manager & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\folder_manager.obj" )

cl /c %CF% "%SRC%\engine\managers\tag_manager.cpp" /Fo:"%OUT%\tag_manager.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL tag_manager & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\tag_manager.obj" )

cl /c %CF% "%SRC%\engine\managers\search_engine.cpp" /Fo:"%OUT%\search_engine.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL search_engine & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\search_engine.obj" )

cl /c %CF% "%SRC%\ui\windows\main_window.cpp" /Fo:"%OUT%\main_window.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL main_window & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\main_window.obj" )

cl /c %CF% "%SRC%\ui\windows\sidebar.cpp" /Fo:"%OUT%\sidebar.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL sidebar & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\sidebar.obj" )

cl /c %CF% "%SRC%\ui\windows\doc_list.cpp" /Fo:"%OUT%\doc_list.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL doc_list_ui & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\doc_list.obj" )

cl /c %CF% "%SRC%\ui\windows\detail_pane.cpp" /Fo:"%OUT%\detail_pane.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL detail_pane & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\detail_pane.obj" )

cl /c %CF% "%SRC%\ui\windows\toolbar.cpp" /Fo:"%OUT%\toolbar.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL toolbar & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\toolbar.obj" )

cl /c %CF% "%SRC%\ui\windows\statusbar.cpp" /Fo:"%OUT%\statusbar.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL statusbar & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\statusbar.obj" )

cl /c %CF% "%SRC%\ui\windows\dialogs\create_kb_dlg.cpp" /Fo:"%OUT%\create_kb_dlg.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL create_kb_dlg & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\create_kb_dlg.obj" )

:: Storage layer
cl /c %CF% "%SRC%\core\storage\database.cpp" /Fo:"%OUT%\database.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL database & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\database.obj" )
cl /c %CF% "%SRC%\core\storage\knowledge_dao.cpp" /Fo:"%OUT%\knowledge_dao.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL knowledge_dao & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\knowledge_dao.obj" )
cl /c %CF% "%SRC%\core\storage\document_dao.cpp" /Fo:"%OUT%\document_dao.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL document_dao & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\document_dao.obj" )
cl /c %CF% "%SRC%\core\storage\folder_dao.cpp" /Fo:"%OUT%\folder_dao.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL folder_dao & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\folder_dao.obj" )
cl /c %CF% "%SRC%\core\storage\tag_dao.cpp" /Fo:"%OUT%\tag_dao.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL tag_dao & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\tag_dao.obj" )
cl /c %CF% "%SRC%\core\storage\link_dao.cpp" /Fo:"%OUT%\link_dao.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL link_dao & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\link_dao.obj" )

:: Bridge + Utils
cl /c %CF% "%SRC%\bridge\command_registry.cpp" /Fo:"%OUT%\command_registry.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL command_registry & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\command_registry.obj" )
cl /c %CF% "%SRC%\utils\config.cpp" /Fo:"%OUT%\config.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL config & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\config.obj" )
cl /c %CF% "%SRC%\utils\hash_utils.cpp" /Fo:"%OUT%\hash_utils.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL hash_utils & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\hash_utils.obj" )
cl /c %CF% "%SRC%\uuid_generator.cpp" /Fo:"%OUT%\uuid_generator.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL uuid_gen & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\uuid_generator.obj" )

:: M1 stubs
cl /c %CF% "%SRC%\core\parser\base_parser.cpp" /Fo:"%OUT%\base_parser.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL base_parser & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\base_parser.obj" )
cl /c %CF% "%SRC%\core\parser\parser_factory.cpp" /Fo:"%OUT%\parser_factory.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL parser_factory & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\parser_factory.obj" )
cl /c %CF% "%SRC%\core\parser\md_parser.cpp" /Fo:"%OUT%\md_parser.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL md_parser & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\md_parser.obj" )
cl /c %CF% "%SRC%\core\parser\pdf_parser.cpp" /Fo:"%OUT%\pdf_parser.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL pdf_parser & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\pdf_parser.obj" )
cl /c %CF% "%SRC%\core\parser\office_parser.cpp" /Fo:"%OUT%\office_parser.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL office_parser & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\office_parser.obj" )
cl /c %CF% "%SRC%\core\parser\html_parser.cpp" /Fo:"%OUT%\html_parser.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL html_parser & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\html_parser.obj" )
cl /c %CF% "%SRC%\core\parser\code_parser.cpp" /Fo:"%OUT%\code_parser.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL code_parser & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\code_parser.obj" )
cl /c %CF% "%SRC%\bridge\js_bridge.cpp" /Fo:"%OUT%\js_bridge.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL js_bridge & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\js_bridge.obj" )
cl /c %CF% "%SRC%\bridge\platform\win_webview2_bridge.cpp" /Fo:"%OUT%\win_webview2_bridge.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL wv_bridge & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\win_webview2_bridge.obj" )
cl /c %CF% "%SRC%\core\indexer\fts_indexer.cpp" /Fo:"%OUT%\fts_indexer.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL fts_indexer & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\fts_indexer.obj" )
cl /c %CF% "%SRC%\core\indexer\vector_indexer.cpp" /Fo:"%OUT%\vector_indexer.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL vector_indexer & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\vector_indexer.obj" )
cl /c %CF% "%SRC%\core\indexer\chunker.cpp" /Fo:"%OUT%\chunker.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL chunker & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\chunker.obj" )
cl /c %CF% "%SRC%\core\search\search_engine.cpp" /Fo:"%OUT%\search_engine_old.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL search_engine_old & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\search_engine_old.obj" )
cl /c %CF% "%SRC%\core\search\query_parser.cpp" /Fo:"%OUT%\query_parser.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL query_parser & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\query_parser.obj" )
cl /c %CF% "%SRC%\core\search\hybrid_ranker.cpp" /Fo:"%OUT%\hybrid_ranker.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL hybrid_ranker & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\hybrid_ranker.obj" )
cl /c %CF% "%SRC%\core\ai\llm_service.cpp" /Fo:"%OUT%\llm_service.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL llm_service & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\llm_service.obj" )
cl /c %CF% "%SRC%\core\ai\embedding_service.cpp" /Fo:"%OUT%\embedding_service.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL embedding_svc & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\embedding_service.obj" )
cl /c %CF% "%SRC%\core\ai\rag_pipeline.cpp" /Fo:"%OUT%\rag_pipeline.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL rag_pipeline & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\rag_pipeline.obj" )
cl /c %CF% "%SRC%\core\fs\file_manager.cpp" /Fo:"%OUT%\file_manager.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL file_manager & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\file_manager.obj" )
cl /c %CF% "%SRC%\core\fs\file_watcher.cpp" /Fo:"%OUT%\file_watcher.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL file_watcher & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\file_watcher.obj" )
cl /c %CF% "%SRC%\core\fs\backup_manager.cpp" /Fo:"%OUT%\backup_manager.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL backup_mgr & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\backup_manager.obj" )
cl /c %CF% "%SRC%\core\security\encryptor.cpp" /Fo:"%OUT%\encryptor.obj" >nul 2>&1
if errorlevel 1 ( echo FAIL encryptor & set ERR=1 ) else ( set "OBJS=!OBJS! %OUT%\encryptor.obj" )

if !ERR!==1 (
    echo.
    echo BUILD FAILED
    exit /b 1
)
echo      All source files OK

echo.
echo [4] Linking ...
set "RES_FILE="
if exist "%OUT%\resource.res" set "RES_FILE=%OUT%\resource.res"
link !OBJS! "%OUT%\sqlite3.obj" !RES_FILE! /OUT:"%OUT%\KnowledgeDesktop.exe" %LIBS% /SUBSYSTEM:WINDOWS /MACHINE:X64 >nul 2>&1
if errorlevel 1 (
    echo [FAIL] LINK ERROR
    link !OBJS! "%OUT%\sqlite3.obj" /OUT:"%OUT%\KnowledgeDesktop.exe" %LIBS% /SUBSYSTEM:WINDOWS /MACHINE:X64
    exit /b 1
)
echo      OK - KnowledgeDesktop.exe
echo.
echo ============================
echo   BUILD SUCCESS!
echo   %OUT%\KnowledgeDesktop.exe
echo ============================
endlocal
