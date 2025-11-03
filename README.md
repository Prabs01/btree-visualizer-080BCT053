# B-Tree Visualizer

**Author:** Prabesh Bastola (080BCT053)  

An interactive B-Tree data structure visualizer built with C++ and SFML graphics library.

## Features

- Real-time B-Tree visualization with interactive node insertion
- Pan and zoom controls for exploring large trees
- Automatic tree scaling and layout optimization
- Modern UI with color-coded nodes
- Detailed tree statistics and insertion history

## Project Structure

```
btree-visualizer/
├── btree_visual.cpp    # Main source file
├── CMakeLists.txt      # Build configuration
├── assets/
│   └── ARIAL.TTF       # Font file (required)
└── README.md           # This file
```

## Requirements

- **C++ Compiler:** Supporting C++17 or later (GCC, Clang, MSVC)
- **CMake:** Version 3.20 or higher
- **SFML Library:** Automatically downloaded if not found

## Building and Running

### Method 1: Automatic (Recommended)

The CMakeLists.txt will automatically download SFML if it's not installed on your system.

```bash
# Create build directory
mkdir build
cd build

# Configure and build
cmake ..
cmake --build .

# Run the program
./btree_visual          # Linux/macOS
btree_visual.exe        # Windows
```

### Method 2: With Pre-installed SFML

If SFML is already installed on your system:

#### macOS (Homebrew)
```bash
brew install sfml
mkdir build && cd build
cmake ..
cmake --build .
./btree_visual
```

#### Ubuntu/Debian
```bash
sudo apt-get install libsfml-dev
mkdir build && cd build
cmake ..
cmake --build .
./btree_visual
```

#### Windows (MSVC)
1. Download SFML from https://www.sfml-dev.org/download.php
2. Extract and set SFML_DIR environment variable
3. Use CMake GUI or command line to build

## Usage Instructions

### Controls

| Key/Action | Function |
|------------|----------|
| Type numbers + ENTER | Insert value into B-Tree |
| DELETE | Clear entire tree |
| R | Reset view to default |
| = or ] | Zoom in |
| - or [ | Zoom out |
| Mouse Drag | Pan around the tree |
| Mouse Scroll | Zoom in/out (alternative) |

### Getting Started

1. Launch the program
2. Type a number in the input field (right panel)
3. Press ENTER to insert
4. Watch the B-Tree automatically balance and visualize
5. Use zoom and pan to explore large trees

## Implementation Details

- **B-Tree Degree:** 3 (minimum degree, t=3)
- **Node Capacity:** 2t-1 keys (max 5 keys per node)
- **Split Operation:** Automatic when node is full
- **Visualization:** Real-time with smooth rendering

## Algorithm Complexity

- **Insertion:** O(log n)
- **Search:** O(log n)
- **Space:** O(n)

## Technical Highlights

- Dynamic tree layout algorithm
- Automatic scaling for wide trees
- Interactive camera system with pan/zoom
- Modern C++17 features (smart pointers, optional)
- Cross-platform compatibility

## Troubleshooting

### Font not found error
Make sure the `assets/ARIAL.TTF` file is in the correct location relative to the executable.

### SFML not found
The CMakeLists.txt will automatically download SFML. If it fails:
- Check your internet connection
- Install SFML manually using your package manager
- Verify CMake version is 3.20 or higher

### Build errors on macOS
If you get SDK errors:
```bash
xcode-select --install
```

## Submission Package

This project includes:
1. **btree_visual.cpp** - Complete source code
2. **CMakeLists.txt** - Device-independent build configuration
3. **assets/ARIAL.TTF** - Required font file
4. **README.md** - Documentation

## License

Academic project for educational purposes.

---

**Developed by Prabesh Bastola (080BCT053)**  
