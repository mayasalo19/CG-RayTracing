workspaceFolder = .

# Detect OS
ifeq ($(OS),Windows_NT) # Windows
    CPPFLAGS = g++ --std=c++17 -fdiagnostics-color=always -Wall -g -I${workspaceFolder}/include -I${workspaceFolder}/src
    all: copy_res_w build
else
    UNAME_S := $(shell uname -s)
    ifeq ($(UNAME_S), Darwin) # macOS
        CPPFLAGS = clang++ -std=c++17 -fcolor-diagnostics -fansi-escape-codes -Wall -g -I${workspaceFolder}/include -I${workspaceFolder}/src
        all: copy_res_m build
    else ifeq ($(UNAME_S), Linux) # Linux
        CPPFLAGS = g++ --std=c++17 -fdiagnostics-color=always -Wall -g -I${workspaceFolder}/include -I${workspaceFolder}/src
        all: copy_res_l build
    else
        $(error Unsupported OS: $(UNAME_S))
    endif
endif

# Source and object files
SRC_FILES = $(wildcard ${workspaceFolder}/src/*.cpp)
OBJ_FILES = $(patsubst ${workspaceFolder}/src/%.cpp, ${workspaceFolder}/bin/%.o, $(SRC_FILES))

# Rule to compile .o files from .cpp files
${workspaceFolder}/bin/%.o: ${workspaceFolder}/src/%.cpp | $(workspaceFolder)/bin
	$(CPPFLAGS) -c $< -o $@

build: $(OBJ_FILES) | $(workspaceFolder)/bin
	$(CPPFLAGS) $(OBJ_FILES) -o ${workspaceFolder}/bin/main

# Copy resources (MacOS)
copy_res_m:
	@echo "Copying resources for MacOS..."
	mkdir -p ${workspaceFolder}/bin/res && cp -rf ${workspaceFolder}/src/res/* ${workspaceFolder}/bin/res

# Copy resources (Windows)
copy_res_w:
	@echo "Copying resources for Windows..."
	cmd /c xcopy /E /I /Y ${workspaceFolder}\src\res ${workspaceFolder}\bin\res

# Copy resources (Linux)
copy_res_l:
	@echo "Copying resources for Linux..."
	mkdir -p ${workspaceFolder}/bin/res && cp -rf ${workspaceFolder}/src/res/* ${workspaceFolder}/bin/res

clean:
	@echo Cleaning build files...
	@if exist ${workspaceFolder}\bin\*.o del /Q ${workspaceFolder}\bin\*.o
	@if exist ${workspaceFolder}\bin\main del /Q ${workspaceFolder}\bin\main
	@if exist ${workspaceFolder}\bin\main.exe del /Q ${workspaceFolder}\bin\main.exe

# Parallel build (add -jN option to run with N jobs)
.PHONY: all copy_res_m copy_res_w copy_res_l clean
