@echo off
setlocal EnableExtensions
title Tomb Raider: The Last Revelation 日本語化パッチの適用
rem このファイルは Shift_JIS（CP932）と CRLF で保存すること

set "SRC=%~dp0patch"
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
if not exist "%SRC%\dinput.dll" (
  echo patch フォルダが見つかりません。zip を展開したフォルダから実行してください。
  goto :end
)
echo 適用先: %GAME%

rem 日本語化パッチ以外の dinput.dll があれば退避する
if exist "%GAME%\dinput.dll" if not exist "%GAME%\TR4JP\JAPANESE.DAT" if not exist "%GAME%\dinput.dll.tr4jp_backup" (
  move /y "%GAME%\dinput.dll" "%GAME%\dinput.dll.tr4jp_backup" >nul || goto :fail
  echo 既存の dinput.dll を dinput.dll.tr4jp_backup に退避しました。
)

if not exist "%GAME%\TR4JP" mkdir "%GAME%\TR4JP" || goto :fail
copy /y "%SRC%\dinput.dll" "%GAME%\dinput.dll" >nul || goto :fail
copy /y "%SRC%\TR4JP\JAPANESE.DAT" "%GAME%\TR4JP\JAPANESE.DAT" >nul || goto :fail
copy /y "%SRC%\TR4JP\SUBTITLE.TXT" "%GAME%\TR4JP\SUBTITLE.TXT" >nul || goto :fail
rem 設定ファイルは、すでにあれば利用者の設定を残す
if not exist "%GAME%\tr4jp.ini" copy /y "%SRC%\tr4jp.ini" "%GAME%\tr4jp.ini" >nul || goto :fail

rem DDrawCompat（ddraw.dll）を新しい版に入れ替える。GOG 版の v0.4.0 は新しい Windows で起動途中に止まる
if not exist "%SRC%\ddraw.dll" goto :ddraw_done
if exist "%GAME%\ddraw.dll" fc /b "%SRC%\ddraw.dll" "%GAME%\ddraw.dll" >nul 2>&1 && goto :ddraw_done
if exist "%GAME%\ddraw.dll" if not exist "%GAME%\ddraw.dll.tr4jp_backup" (
  move /y "%GAME%\ddraw.dll" "%GAME%\ddraw.dll.tr4jp_backup" >nul || goto :fail
  echo 元の ddraw.dll を ddraw.dll.tr4jp_backup に退避しました。
)
copy /y "%SRC%\ddraw.dll" "%GAME%\ddraw.dll" >nul || goto :fail
echo ddraw.dll を DDrawCompat v0.7.2 に入れ替えました。
:ddraw_done

echo.
echo 日本語化パッチを適用しました。ゲームを起動すると日本語で表示されます。
echo 英語に戻すには tr4jp.ini の Enable=1 を Enable=0 にするか、
echo 「日本語化パッチを元に戻す.bat」を実行してください。
goto :end

:fail
echo.
echo ファイルをコピーできませんでした。
echo ゲームが起動中なら終了してから、もう一度実行してください。
echo Program Files の下にゲームがある場合は、このファイルを右クリックして
echo 「管理者として実行」を選んでください。

:end
echo.
pause
endlocal
