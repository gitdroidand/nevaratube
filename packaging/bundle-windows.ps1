# Creates dist/NevaraTube-<version>-windows-x64.zip: exe + Qt runtime + yt-dlp.exe + ffmpeg.exe
param([string]$BuildDir = "build", [string]$Version = "1.0.0")
$ErrorActionPreference = "Stop"
$out = "dist/NevaraTube"
Remove-Item -Recurse -Force dist -ErrorAction SilentlyContinue
New-Item -ItemType Directory -Force $out | Out-Null
Copy-Item "$BuildDir/nevatube.exe" $out
windeployqt --release --qmldir qml --no-translations --no-system-d3d-compiler "$out/nevatube.exe"

# external tools (downloaded from their official release pages)
Invoke-WebRequest "https://github.com/yt-dlp/yt-dlp/releases/latest/download/yt-dlp.exe" -OutFile "$out/yt-dlp.exe"
Invoke-WebRequest "https://github.com/BtbN/FFmpeg-Builds/releases/download/latest/ffmpeg-master-latest-win64-gpl.zip" -OutFile ffmpeg.zip
Expand-Archive ffmpeg.zip -DestinationPath ffmpeg_tmp
Copy-Item (Get-ChildItem ffmpeg_tmp -Recurse -Filter ffmpeg.exe | Select-Object -First 1).FullName $out
Remove-Item -Recurse -Force ffmpeg_tmp, ffmpeg.zip

Copy-Item LICENSE, README.md $out
Compress-Archive -Path $out -DestinationPath "dist/NevaraTube-$Version-windows-x64.zip"
