@echo off

set FILENAME=milkyway.orig-v25.4.png
set MULTIPLY_FILTER=milkyway.orig-v25.4_multiply-filter.tiff

start wish.exe update_milkyway.tcl %FILENAME% %MULTIPLY_FILTER%

