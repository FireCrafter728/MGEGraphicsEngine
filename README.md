# MGE Graphics Engine

## About

- **MGE** is a graphics engine that allows games to use **DirectX11**, **DirectX12**, **OpenGL** or **Vulkan** without the need to write complex code to work with those graphics APIs.
- Additionally MGE allows the game to switch between graphics APIs with a very small amount of code to change, mainly the engine initialization and shader code
- Currently this project is in early developement stages, and probably won't have advanced features, like ray tracing or upscaling or frame generation for a long time
- This is an experimental project and currently it's not intended to be used in big game projects

## Supported APIs

- DirectX11 Feature levels `11_0`, `11_1`, `12_0` and `12_1`
- DirectX12 Feature levels `11_0`, `11_1`, `12_0`, `12_1` and `12_2`
- Vulkan versions from `1.0` to `1.4`
- OpenGL versions `3.0` to `3.3` and `4.0` to `4.6`

## Building

- To build this project you will need **Visual Studio 2026** (for **C++23** support) with the **Game developement using C++** package installed.
- Additionally you will need the **Vulkan SDK** installed on your computer
- In Visual Studio 2026 select the Release or Debug target and run the build(**ctrl + shift + b**), using the **Local Windows Debugger** button will also build the libraries, but it will also launch the testing application
- The final libraries will be inside the output folder inside the project root:
- - The `.dll` is the dynamic library and should be placed next to your game executable
- - The `.lib` is the static import library which links your game against the DLL, and should be linked against in the linker settings
- - The `.exp` file is an intermedetiary file that comes with the `.lib` file, it should be ignored
- - The `.exe` file is the testing application file, you can use it to test out the MGE Graphics engine and configure some options if you know how
- - The `.pdb` files are intermedetiary build files that come with the `.exe` files, it should be ignored
- - For debug builds, the name will have a `-d` prefix next to it's name

## Usage

- To use this library in your project:
1. Build the project, for that follow the `Building` section of this **README**
2. Put the generated DLL inside `output/` next to your game executable
3. Link your game against the generated LIB file to add imports for the DLL
4. Copy the include folder `MGEGraphicsEngine\MGEGraphicsEngine\Include\` to your source code so you could include the library headers

## Disclaimers

- This project is in early-developement, and probably won't have all of the expected features, or there might be bugs. Some stuff might not be finished in developement. To follow the changes, check the `CHANGELOG`
- This project is licensed under the MIT License inside `LICENSE`
- To build this project **C++23** support is required, and it can only be built with **Visual Studio 2026**. If you don't want to build this project yourself, check if there are any releases in the Releases section of github
- This is an experimental project and currently it's not intended to be used in big game projects