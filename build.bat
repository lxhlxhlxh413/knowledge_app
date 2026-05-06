@echo off
setlocal EnableDelayedExpansion
:: ============================================================
:: Knowledge Desktop — M1 Build Script (MSVC x64)
:: ============================================================

set "PROJECT_DIR=%~dp0"
set "SRC_DIR=%PROJECT_DIR%src"
set "THIRD_PARTY=%PROJECT_DIR%third_party"
set "OUT_DIR=%PROJECT_DIR%build"
set "EXE_NAME=KnowledgeDesktop.exe"

echo ========================================
echo  Knowledge Desktop — M1 Build
echo ========================================
echo.

if not exist "%OUT_DIR%" mkdir "%OUT_DIR%"

:: ---- MSVC 环境 ----
call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat" x64 >nul 2>&1
if errorlevel 1 (
    echo [ERROR] MSVC init failed
    exit /b 1
)
echo [OK] MSVC x64 ready
echo.

:: ---- 编译参数 ----
set "CF=/std:c++17 /EHsc /W3 /MD /O2 /DUNICODE /D_UNICODE /DWIN32 /D_WINDOWS /D_WIN64"
set "CF=%CF% /I%THIRD_PARTY%"
set "CF=%CF% /I%SRC_DIR%"
set "LINK_LIBS=user32.lib gdi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib comctl32.lib shlwapi.lib advapi32.lib"

:: ---- 辅助函数：编译单个文件 ----
set "COMPILE_ERR=0"
set "OBJS="

:compile_file
cl /c %CF% "%~1" /Fo:"%~2" >nul 2>&1
if errorlevel 1 (
    echo       [ERROR] %~1
    cl /c %CF% "%~1" /Fo:"%~2"
    set COMPILE_ERR=1
) else (
    if "%~3"=="" (echo       OK: %~1) else echo       %~3
    set "OBJS=!OBJS! %~2"
)
goto :eof

:: ============================================================
:: Step 1: SQLite3
:: ============================================================
echo [1/4] sqlite3.c ...
cl /c %CF% /DSQLITE_THREADSAFE=1 /DSQLITE_OMIT_LOAD_EXTENSION "%THIRD_PARTY%\sqlite3\sqlite3.c" /Fo:"%OUT_DIR%\sqlite3.obj" >nul 2>&1
if errorlevel 1 (
    echo [ERROR] sqlite3.c failed
    cl /c %CF% /DSQLITE_THREADSAFE=1 /DSQLITE_OMIT_LOAD_EXTENSION "%THIRD_PARTY%\sqlite3\sqlite3.c" /Fo:"%OUT_DIR%\sqlite3.obj"
    exit /b 1
)
echo       -> sqlite3.obj OK

:: ============================================================
:: Step 2: 源文件
:: ============================================================
echo [2/4] Compiling sources...

call :compile_file "%SRC_DIR%\main.cpp"                    "%OUT_DIR%\main.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\uuid_generator.cpp"          "%OUT_DIR%\uuid_generator.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\utils\config.cpp"            "%OUT_DIR%\config.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\utils\hash_utils.cpp"        "%OUT_DIR%\hash_utils.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\core\storage\database.cpp"           "%OUT_DIR%\database.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\core\storage\knowledge_dao.cpp"      "%OUT_DIR%\knowledge_dao.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\core\storage\document_dao.cpp"       "%OUT_DIR%\document_dao.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\core\storage\folder_dao.cpp"         "%OUT_DIR%\folder_dao.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\core\storage\tag_dao.cpp"            "%OUT_DIR%\tag_dao.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\core\storage\link_dao.cpp"           "%OUT_DIR%\link_dao.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\bridge\command_registry.cpp"         "%OUT_DIR%\command_registry.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\bridge\js_bridge.cpp"                "%OUT_DIR%\js_bridge.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\bridge\platform\win_webview2_bridge.cpp" "%OUT_DIR%\win_webview2_bridge.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\core\parser\base_parser.cpp"         "%OUT_DIR%\base_parser.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\core\parser\parser_factory.cpp"      "%OUT_DIR%\parser_factory.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\core\parser\md_parser.cpp"           "%OUT_DIR%\md_parser.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\core\parser\pdf_parser.cpp"          "%OUT_DIR%\pdf_parser.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\core\parser\office_parser.cpp"       "%OUT_DIR%\office_parser.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\core\parser\html_parser.cpp"         "%OUT_DIR%\html_parser.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\core\parser\code_parser.cpp"         "%OUT_DIR%\code_parser.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\core\indexer\fts_indexer.cpp"        "%OUT_DIR%\fts_indexer.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\core\indexer\vector_indexer.cpp"     "%OUT_DIR%\vector_indexer.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\core\indexer\chunker.cpp"            "%OUT_DIR%\chunker.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\core\search\search_engine.cpp"       "%OUT_DIR%\search_engine.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\core\search\query_parser.cpp"        "%OUT_DIR%\query_parser.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\core\search\hybrid_ranker.cpp"       "%OUT_DIR%\hybrid_ranker.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\core\ai\llm_service.cpp"             "%OUT_DIR%\llm_service.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\core\ai\embedding_service.cpp"      "%OUT_DIR%\embedding_service.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\core\ai\rag_pipeline.cpp"           "%OUT_DIR%\rag_pipeline.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\core\fs\file_manager.cpp"           "%OUT_DIR%\file_manager.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\core\fs\file_watcher.cpp"           "%OUT_DIR%\file_watcher.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\core\fs\backup_manager.cpp"         "%OUT_DIR%\backup_manager.obj"
if !COMPILE_ERR!==1 goto :fail

call :compile_file "%SRC_DIR%\core\security\encryptor.cpp"        "%OUT_DIR%\encryptor.obj"
if !COMPILE_ERR!==1 goto :fail

echo.
echo       All sources compiled!

:: ============================================================
:: Step 3: 链接
:: ============================================================
echo [3/4] Linking ...
link %OBJS% "%OUT_DIR%\sqlite3.obj" /OUT:"%OUT_DIR%\%EXE_NAME%" %LINK_LIBS% /SUBSYSTEM:WINDOWS /MACHINE:X64
if errorlevel 1 (
    echo [ERROR] Link failed!
    goto :fail
)
echo       -> %EXE_NAME% OK

:: ============================================================
:: Step 4: 复制资源 + 完成
:: ============================================================
echo [4/4] Copying resources...
xcopy /E /I /Y /Q "%PROJECT_DIR%frontend\dist" "%OUT_DIR%\frontend\" >nul 2>&1

echo.
echo ========================================
echo  BUILD SUCCESS!
echo  Output: %OUT_DIR%\%EXE_NAME%
echo ========================================
goto :end

:fail
echo.
echo ========================================
echo  BUILD FAILED!
echo ========================================
exit /b 1

:end
endlocal
