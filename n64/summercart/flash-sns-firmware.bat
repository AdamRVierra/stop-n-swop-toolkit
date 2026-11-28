@echo off
cd /d "%~dp0"
if not exist sc64-firmware-backup.bin sc64deployer.exe firmware backup sc64-firmware-backup.bin
sc64deployer.exe firmware update sc64-firmware-sns.bin
pause
