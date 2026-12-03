# DissArea – MSc Dissertation Project

## Project Overview

DissArea is an Unreal Engine project developed as part of an MSc Computer Games Technology dissertation. It investigates the use of real-time Digital Signal Processing (DSP) synthesis to create ambient game soundscapes, comparing procedural audio with sample-based alternatives.

The project contains two environments:

- **Forest environment:** Procedural rainfall, wind and birdsong, alongside environmental sound effects.
- **Space station environment:** Procedural reactor ambience, ventilation, mechanical sounds and generative ambient audio.

The audio systems were developed using C++ and Unreal Engine's audio framework, with custom synthesis components and DSP techniques.

## Requirements

Before opening the project, ensure you have:

- Windows 10 or Windows 11.
- Unreal Engine 5.7.
- Git installed.
- Git LFS (Large File Storage) installed.
- Visual Studio with the required C++ development tools for Unreal Engine, if compiling the project from source.

## Downloading the Project

**Important:** The project uses Git LFS to store large assets. Downloading the repository using GitHub's standard **Download ZIP** option may not retrieve the actual asset files.

To download the complete project:

1. Install [Git](https://git-scm.com/downloads).
2. Install [Git LFS](https://git-lfs.com/).
3. Open Command Prompt or PowerShell.
4. Navigate to the folder where you want to store the project.
5. Clone the repository:

   ```bash
   git clone (https://github.com/charlie445/DissAreaFinal)
   ```

6. Navigate into the downloaded project folder:

   ```bash
   cd DissArea
   ```

7. Initialise Git LFS and download the project assets:

   ```bash
   git lfs install
   git lfs pull
   ```

Allow the download to finish before opening the Unreal project.

## Opening the Project

1. Locate the `.uproject` file in the downloaded project folder.
2. Double-click the file to open it in Unreal Engine 5.7.
3. If prompted, allow Unreal Engine to compile the project modules.
4. If compilation is required, ensure Visual Studio and the relevant C++ development tools are installed.
5. Once the project has loaded, open the relevant environment map through the Content Browser.

## Project Structure

The main project files are organised as follows:

- `Config` – Unreal Engine project configuration.
- `Content` – Environment maps, assets, audio resources and supporting project content.
- `Source` – C++ source code for the custom DSP audio components and related systems.
- `.uproject` – Main Unreal Engine project file.

## Troubleshooting

**Missing assets or maps**

If Unreal Engine reports missing assets or displays errors when loading a map, check that Git LFS has downloaded the actual project files. Run the following command from the repository folder:

```bash
git lfs pull
```

**Project fails to compile**

Check that Unreal Engine 5.7 and the required Visual Studio C++ development tools are installed. If prompted, allow Unreal Engine to rebuild the project modules.

**First launch takes longer**

Unreal Engine may need to compile shaders, generate derived data and prepare project files on the first launch. Allow this process to complete.

## Notes

The complete project source code and assets are maintained in this repository. The project is intended to be opened and examined using Unreal Engine 5.7.
