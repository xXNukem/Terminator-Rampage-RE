$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$base = "$PWD/build/distribution"
$build = "$base/win"
$stage = "$base/windows-x64"
$zip = "$base/Terminator-Rampage-RE-0.1.0-beta.2-Windows-x64.zip"
if ((Test-Path $stage) -or (Test-Path $zip)) { throw "Move previous Windows package out of $base first" }
New-Item -ItemType Directory -Force $base | Out-Null
function Get-VerifiedArchive($Name, $Uri, $Digest) {
    $file = "$base/$Name.zip"
    Invoke-WebRequest -Uri $Uri -OutFile $file -MaximumRetryCount 3
    if ((Get-FileHash $file -Algorithm SHA256).Hash -ne $Digest) { throw "Invalid digest for $Name" }
    Expand-Archive -LiteralPath $file -DestinationPath "$base/$Name" -Force
}
Get-VerifiedArchive 'sdl' 'https://github.com/libsdl-org/SDL/releases/download/release-3.4.22/SDL3-devel-3.4.22-VC.zip' '8e2abf2c6a0d91593b1cc9af6da5368f916da7fc8defae1bb1921247ba30954b'
Get-VerifiedArchive 'dxc' 'https://github.com/microsoft/DirectXShaderCompiler/releases/download/v1.10.2611/dxc_2026_11_26.zip' 'c3a3a2ae487b80907671eb2b141749a875fe316f50de228d1bf20eb96374f113'
$sdl = "$base/sdl/SDL3-3.4.22"
cmake -S . -B $build -G 'Visual Studio 17 2022' -A x64 "-DSDL3_DIR=$sdl/cmake" `
    "-DVORTEX_DXC=$base/dxc/bin/x64/dxc.exe" -DVORTEX_ENABLE_GPU=ON `
    -DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded -DBUILD_TESTING=ON
cmake --build $build --config Release --target TerminatorRampageRE tr_tests --parallel 4
ctest --test-dir $build -C Release -R '^(malformed|preferences)$' --no-tests=error --output-on-failure
New-Item -ItemType Directory $stage | Out-Null
Copy-Item "$build/Release/TerminatorRampageRE.exe","$sdl/lib/x64/SDL3.dll",'LICENSE','NOTICE','packaging/START-HERE.txt' $stage
Copy-Item packaging/licenses $stage -Recurse
if (!(Test-Path "$stage/SDL3.dll")) { throw 'Missing SDL3' }
if (Get-ChildItem $stage -Recurse -Include GLOBAL.BSA,GAME.MIF,RAMPAGE.EXE,*.FLC) { throw 'Original game files in package' }
& "$stage/TerminatorRampageRE.exe" --help
if ($LASTEXITCODE -ne 0) { throw 'Windows launch failed' }
Compress-Archive -Path "$stage/*" -DestinationPath $zip
Get-FileHash $zip
