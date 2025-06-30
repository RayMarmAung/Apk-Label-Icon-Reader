@echo off
setlocal
set NDK=%ANDROID_NDK_ROOT%
%NDK%\ndk-build.cmd NDK_PROJECT_PATH=. APP_BUILD_SCRIPT=.\Android.mk NDK_APPLICATION_MK=.\Application.mk
endlocal
