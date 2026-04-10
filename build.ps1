$ErrorActionPreference = "Stop"

# Define URLs for minimal required dependencies
# GLM header-only
$glmUrl = "https://github.com/g-truc/glm/releases/download/0.9.9.8/glm-0.9.9.8.zip"
# GLFW MinGW-32 binaries
$glfwUrl = "https://github.com/glfw/glfw/releases/download/3.3.8/glfw-3.3.8.bin.WIN32.zip"

Write-Host "Setting up project dependencies..."

if (-not (Test-Path "include")) { New-Item -ItemType Directory "include" | Out-Null }
if (-not (Test-Path "lib")) { New-Item -ItemType Directory "lib" | Out-Null }
if (-not (Test-Path "glad")) { New-Item -ItemType Directory "glad" | Out-Null }

# 1. Download GLM if missing
if (-not (Test-Path "include/glm")) {
    Write-Host "Downloading GLM..."
    Invoke-WebRequest -Uri $glmUrl -OutFile "glm.zip"
    Expand-Archive "glm.zip" -DestinationPath "." -Force
    Start-Sleep -Seconds 2
    Copy-Item -Path ".\\glm\glm" -Destination ".\\include\\glm" -Recurse -Force
    Remove-Item "glm.zip" -Force
    Remove-Item ".\\glm" -Recurse -Force
}

# 2. Download GLFW if missing
if (-not (Test-Path "lib/libglfw3dll.a")) {
    Write-Host "Downloading GLFW3..."
    Invoke-WebRequest -Uri $glfwUrl -OutFile "glfw.zip"
    Expand-Archive "glfw.zip" -DestinationPath "." -Force
    Copy-Item ".\\glfw-3.3.8.bin.WIN32\\include\\GLFW" ".\\include\\GLFW" -Recurse -Force
    Copy-Item ".\\glfw-3.3.8.bin.WIN32\\lib-mingw\\libglfw3dll.a" ".\\lib\\libglfw3dll.a" -Force
    Copy-Item ".\\glfw-3.3.8.bin.WIN32\\lib-mingw\\glfw3.dll" ".\\glfw3.dll" -Force
    Remove-Item "glfw.zip" -Force
    Remove-Item ".\\glfw-3.3.8.bin.WIN32" -Recurse -Force
}

# 3. Download GLAD files if missing
if (-not (Test-Path "include/glad/glad.h")) {
    Write-Host "Downloading GLAD..."
    if (-not (Test-Path "include/glad")) { New-Item -ItemType Directory "include/glad" | Out-Null }
    if (-not (Test-Path "include/KHR")) { New-Item -ItemType Directory "include/KHR" | Out-Null }
    Invoke-WebRequest -Uri "https://raw.githubusercontent.com/JoeyDeVries/LearnOpenGL/master/src/1.getting_started/1.1.hello_window/glad.c" -OutFile "glad/glad.c"
    Invoke-WebRequest -Uri "https://raw.githubusercontent.com/JoeyDeVries/LearnOpenGL/master/includes/glad/glad.h" -OutFile "include/glad/glad.h"
    Invoke-WebRequest -Uri "https://raw.githubusercontent.com/JoeyDeVries/LearnOpenGL/master/includes/KHR/khrplatform.h" -OutFile "include/KHR/khrplatform.h"
}

Write-Host "Compiling the project..."
# Stop the application if it's already running so the compiler can overwrite it
Stop-Process -Name Spinning3D -Force -ErrorAction SilentlyContinue

# Compile using MinGW GCC and dynamic libraries
g++ main.cpp glad/glad.c -o Spinning3D.exe -Iinclude -Llib -lglfw3dll -lgdi32 -lopengl32 -static-libgcc -static-libstdc++

if ($LASTEXITCODE -eq 0) {
    Write-Host "Build successful! Starting the application..." -ForegroundColor Green
    # Use Start-Process so it opens the app but gives your terminal back immediately
    Start-Process -FilePath ".\Spinning3D.exe"
} else {
    Write-Host "Build failed." -ForegroundColor Red
}
