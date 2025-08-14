@echo off

set ABIT_SFTP_ADDRESS=109.120.167.4
set ABIT_SFTP_USER=ftp_175794
set ABIT_SFTP_RASSW=*Qnhm825
set ABIT_SFTP_ROOT=/abit.spb.ru/files

echo [ .. ] publish screenshort

pscp.exe -q -pw %ABIT_SFTP_RASSW% test.png %ABIT_SFTP_USER%@%ABIT_SFTP_ADDRESS%:%ABIT_SFTP_ROOT%/upload/screen < n.txt >nul 2>&1
if /i "%stdErrorStatus%" == "%ERRORLEVEL%" (
    goto :putty_err_end
)


:: ok exit
echo [ ok ]
goto :end


:: cannot copy a file to the server (with putty)
:putty_err_end
echo [fail] cannot copy files to the server
echo.
pause
goto :end


::ending
:end
