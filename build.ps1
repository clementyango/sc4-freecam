# Run from an x86 Visual Studio Developer PowerShell.
$ErrorActionPreference = 'Stop'
Push-Location $PSScriptRoot
try {
    $gz = 'vendor/gzcom-dll/gzcom-dll'
    New-Item -ItemType Directory -Force out | Out-Null
    $flags = @('/nologo','/std:c++20','/EHsc','/MT','/O2','/W3','/Gy','/MP','/DUNICODE',
               '/D_UNICODE','/DNOMINMAX','/Foout\')
    cl.exe @flags /LD /DNDEBUG /D_USRDLL /D_WINDLL /I"$gz/include" /Ivendor/wil/include /Feout\SC4FreeCam.dll src/*.cpp "$gz/src/cRZCOMDllDirector.cpp" "$gz/src/cRZBaseString.cpp" /link /MACHINE:X86 version.lib ole32.lib user32.lib comctl32.lib
    if ($LASTEXITCODE) { throw 'DLL build failed. Use the x86 compiler and initialise submodules.' }
    cl.exe @flags /Isrc /Feout\CameraTests.exe tests/CameraTests.cpp tests/InputTests.cpp src/Configuration.cpp src/CameraInput.cpp src/Logger.cpp user32.lib comctl32.lib
    if ($LASTEXITCODE) { throw 'Test build failed.' }
    & .\out\CameraTests.exe
    if ($LASTEXITCODE) { throw 'Camera tests failed.' }
    Copy-Item SC4FreeCam.ini out/
    $files = @('out/SC4FreeCam.dll', 'SC4FreeCam.ini', 'README.md', 'LICENSE.txt',
               'Third Party Notices.txt', 'CHANGELOG.md', 'PLAN.md', 'docs')
    Compress-Archive -Path $files -DestinationPath out/SC4FreeCam-preview.zip -Force
} finally {
    Pop-Location
}
