@echo off
setlocal EnableExtensions
title Tomb Raider: The Last Revelation 日本語化パッチを元に戻す
rem このファイルは Shift_JIS（CP932）と CRLF で保存すること

set "GAME="
if not "%~1"=="" set "GAME=%~1"
if not defined GAME if exist "%~dp0tomb4.exe" set "GAME=%~dp0."
if not defined GAME if exist "%~dp0..\tomb4.exe" set "GAME=%~dp0.."
if not defined GAME if exist "C:\Program Files (x86)\GOG Galaxy\Games\Tomb Raider 4\tomb4.exe" set "GAME=C:\Program Files (x86)\GOG Galaxy\Games\Tomb Raider 4"
if not defined GAME if exist "C:\GOG Games\Tomb Raider 4\tomb4.exe" set "GAME=C:\GOG Games\Tomb Raider 4"
if defined GAME goto :found

echo ゲームのフォルダ（tomb4.exe があるフォルダ）が見つかりませんでした。
echo フォルダのパスを入力するか、このウィンドウにフォルダをドラッグして Enter を押してください。
set /p "GAME=> "
if not defined GAME goto :end
set "GAME=%GAME:"=%"

:found
if exist "%GAME%\tomb4.exe" goto :exe_ok
echo 「%GAME%」に tomb4.exe がありません。
goto :end
:exe_ok
if exist "%GAME%\TR4JP\JAPANESE.DAT" goto :installed
if exist "%GAME%\tr4jp.ini" goto :installed
echo 「%GAME%」には日本語化パッチが入っていません。
goto :end
:installed
echo 対象: %GAME%

rem TR4JP フォルダがあるときの dinput.dll は日本語化パッチのもの
if not exist "%GAME%\TR4JP\JAPANESE.DAT" goto :skip_dll
if exist "%GAME%\dinput.dll" del /f /q "%GAME%\dinput.dll" 2>nul
if exist "%GAME%\dinput.dll" goto :fail
del /f /q "%GAME%\TR4JP\JAPANESE.DAT" 2>nul
if exist "%GAME%\TR4JP\JAPANESE.DAT" goto :fail
:skip_dll
if exist "%GAME%\TR4JP\SUBTITLE.TXT" del /f /q "%GAME%\TR4JP\SUBTITLE.TXT" 2>nul
if exist "%GAME%\TR4JP\SUBTITLE.TXT" goto :fail
if exist "%GAME%\TR4JP" rd "%GAME%\TR4JP" 2>nul
if exist "%GAME%\tr4jp.ini" del /f /q "%GAME%\tr4jp.ini" 2>nul
if exist "%GAME%\tr4jp.ini" goto :fail

rem 適用時に退避した dinput.dll を戻す
if exist "%GAME%\dinput.dll.tr4jp_backup" if not exist "%GAME%\dinput.dll" (
  move /y "%GAME%\dinput.dll.tr4jp_backup" "%GAME%\dinput.dll" >nul || goto :fail
  echo 退避していた dinput.dll を戻しました。
)

rem 適用時に退避した ddraw.dll（元の DDrawCompat）を戻す
if not exist "%GAME%\ddraw.dll.tr4jp_backup" goto :ddraw_done
if exist "%GAME%\ddraw.dll" del /f /q "%GAME%\ddraw.dll" 2>nul
if exist "%GAME%\ddraw.dll" goto :fail
move /y "%GAME%\ddraw.dll.tr4jp_backup" "%GAME%\ddraw.dll" >nul || goto :fail
echo 退避していた ddraw.dll を戻しました。
echo （元の DDrawCompat v0.4.0 は、新しい Windows では起動の途中で止まることがあります）
:ddraw_done

echo.
echo 日本語化パッチを取り除きました。ゲームは英語で表示されます。
goto :end

:fail
echo.
echo ファイルを削除できませんでした。
echo ゲームが起動中なら終了してから、もう一度実行してください。
echo Program Files の下にゲームがある場合は、このファイルを右クリックして
echo 「管理者として実行」を選んでください。

:end
echo.
pause
endlocal
