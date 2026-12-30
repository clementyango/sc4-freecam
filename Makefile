# Use clang-cl and lld-link with the MSVC x86 CRT and Windows SDK prepared
# under vendor/xwin. See docs/DEVELOPMENT.md for the Windows build.
GZ := vendor/gzcom-dll/gzcom-dll
XWIN := vendor/xwin
SOURCES := $(wildcard src/*.cpp) $(GZ)/src/cRZCOMDllDirector.cpp $(GZ)/src/cRZBaseString.cpp

.PHONY: compile
compile:
	mkdir -p out
	clang-cl -target i386-pc-windows-msvc -fuse-ld=lld-link \
		-Wno-inconsistent-missing-override /std:c++20 /EHsc /LD /MT /Gy /Gd /O2 /Oi \
		/DNDEBUG /D_UNICODE /DUNICODE /DNOMINMAX /D_USRDLL /D_WINDLL \
		/imsvc $(XWIN)/crt/include /imsvc $(XWIN)/sdk/include/ucrt \
		/imsvc $(XWIN)/sdk/include/um /imsvc $(XWIN)/sdk/include/shared \
		/I $(GZ)/include /I vendor/wil/include \
		/Feout/SC4FreeCam.dll $(SOURCES) \
		/link /libpath:$(XWIN)/crt/lib/x86 /libpath:$(XWIN)/sdk/lib/um/x86 \
		/libpath:$(XWIN)/sdk/lib/ucrt/x86 version.lib ole32.lib user32.lib comctl32.lib
	cp SC4FreeCam.ini out/
