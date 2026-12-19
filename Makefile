#SRCS specifies which files to compile as part of the project

IMGUI_SRCS = imgui/imgui.cpp imgui/imgui_impl_sdl2.cpp imgui/imgui_impl_opengl3.cpp imgui/imgui_tables.cpp imgui/imgui_widgets.cpp imgui/imgui_draw.cpp imgui/imgui_stdlib.cpp imgui/imgui_demo.cpp
IMGUI_OBJS = imgui.o imgui_impl_sdl2.o imgui_impl_opengl3.o  imgui_tables.o imgui_widgets.o imgui_draw.o imgui_stdlib.o imgui_demo.o

SRCS = main.cpp Initiator.cpp Level.cpp CompoundModel.cpp ShaderProgram.cpp ArtificeShaderProgram.cpp EventController.cpp EditorWebServer.cpp Engine3D.cpp Engine3DEd.cpp Engine3DEdModel.cpp #$(IMGUI_SRCS)
OBJS = main.o Initiator.o Level.o CompoundModel.o ShaderProgram.o ArtificeShaderProgram.o EventController.o EditorWebServer.o Engine3D.o Engine3DEd.o Engine3DEdModel.o #$(IMGUI_OBJS)

#CC specifies which compiler we're using
CC = g++

ifeq ($(OS),Windows_NT)
	#INCLUDE_PATHS specifies the additional include paths we'll need
	INCLUDE_PATHS = -IC:\msys64\mingw64\include

	#LIBRARY_PATHS specifies the additional library paths we'll need
	LIBRARY_PATHS = -LC:\msys64\mingw64\lib

	#COMPILER_FLAGS specifies the additional compilation options we're using
	# -w suppresses all warnings
	# -Wl,-subsystem,windows gets rid of the console window
	COMPILER_FLAGS = -w #-Wl,-subsystem,windows

	#LINKER_FLAGS specifies the libraries we're linking against
	LINKER_FLAGS = -lmingw32 -lSDL2main -lSDL2 -lglew32 -lopengl32
else
	#INCLUDE_PATHS specifies the additional include paths we'll need
	INCLUDE_PATHS = -I/usr/include

	#LIBRARY_PATHS specifies the additional library paths we'll need
	LIBRARY_PATHS = -L/usr/lib

	#COMPILER_FLAGS specifies the additional compilation options we're using
	# -w suppresses all warnings
	# -Wl,-subsystem,windows gets rid of the console window
	COMPILER_FLAGS = -w #-Wl,-subsystem,windows

	#LINKER_FLAGS specifies the libraries we're linking against
	LINKER_FLAGS = -lSDL2 -lGLEW -lGL
endif

#OBJ_NAME specifies the name of our exectuable
OBJ_NAME = artifice

#This is the target that compiles our executable
all : $(SRCS)
	$(CC) $(SRCS) $(INCLUDE_PATHS) $(LIBRARY_PATHS) $(COMPILER_FLAGS) $(LINKER_FLAGS) -o $(OBJ_NAME)

TEST_SRCS = tests/test_main.cpp tests/geometry_tests.cpp tests/lighting_tests.cpp Level.cpp CompoundModel.cpp ShaderProgram.cpp ArtificeShaderProgram.cpp EventController.cpp EditorWebServer.cpp Engine3D.cpp Engine3DEd.cpp Engine3DEdModel.cpp
TEST_OBJ_NAME = artifice_tests
TEST_LINKER_FLAGS = $(LINKER_FLAGS) -lgtest -lgtest_main -lpthread

test : $(TEST_SRCS)
	$(CC) $(TEST_SRCS) $(INCLUDE_PATHS) $(LIBRARY_PATHS) $(COMPILER_FLAGS) $(TEST_LINKER_FLAGS) -o $(TEST_OBJ_NAME)
	./$(TEST_OBJ_NAME)

link :
	$(CC) ${OBJS} $(INCLUDE_PATHS) $(LIBRARY_PATHS) $(LINKER_FLAGS) -o ${OBJ_NAME}

gui :
	$(CC) -c $(IMGUI_SRCS) $(COMPILER_FLAGS)

main :
	$(CC) -c main.cpp $(COMPILER_FLAGS)

init :
	$(CC) -c Initiator.cpp $(COMPILER_FLAGS)

level :
	$(CC) -c Level.cpp $(COMPILER_FLAGS)

model :
	$(CC) -c CompoundModel.cpp $(COMPILER_FLAGS)

shader :
	$(CC) -c ShaderProgram.cpp ArtificeShaderProgram.cpp $(COMPILER_FLAGS)

event :
	$(CC) -c EventController.cpp $(COMPILER_FLAGS)

editorwebserver :
	$(CC) -c EditorWebServer.cpp $(COMPILER_FLAGS)

engine :
	$(CC) -c Engine3D.cpp Engine3DEd.cpp Engine3DEdModel.cpp $(COMPILER_FLAGS)

clean :
	rm *.o *.exe artifice || true

#objs : clean gui main init level model shader event engine
objs : clean main init level model shader event editorwebserver engine

build : objs link


