if (!(Test-Path -PathType Container ../out/Debug/bin)) {
    mkdir ../out/Debug/bin
}

New-Item -Path ..\out\Debug\bin\resources -ItemType SymbolicLink -Value ..\..\..\resources


if (!(Test-Path -PathType Container ../out/Release/bin)) {
    mkdir ../out/Release/bin
}

New-Item -Path ..\out\Release\bin\resources -ItemType SymbolicLink -Value ..\..\..\resources
