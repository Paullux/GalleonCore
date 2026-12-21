@echo off
rem SPDX-FileCopyrightText: 2026 Paul Woisard
rem SPDX-License-Identifier: GPL-3.0-or-later
rem Launcher that lets "galleon-key-signal" be typed anywhere once this folder is in the PATH. It starts the real tool where it is installed,
rem in ..\bin, so the Qt libraries stay next to it and are not themselves exposed in the PATH.
"%~dp0..\bin\galleon-key-signal.exe" %*
exit /b %ERRORLEVEL%
