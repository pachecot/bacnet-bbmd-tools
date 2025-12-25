# Nmake macros for building Windows 32-Bit apps

NODEBUG=1
TARGETOS=WINNT

SRC_DIR = src
INC_DIR = include
BUILD_DIR = build

!include win32.mak

###########################  Target Programs #######################

all: \
  $(BUILD_DIR) \
  $(BUILD_DIR)\bdtread.exe \
  $(BUILD_DIR)\fdtread.exe \


# Rule to create the build directory if it doesn't exist
# This is a prerequisite for creating object files or the target
$(BUILD_DIR):
	IF NOT EXIST $(BUILD_DIR) MKDIR $(BUILD_DIR)

################################################################

$(BUILD_DIR)\bdtread.exe:$(BUILD_DIR)\bdtread.obj $(INC_DIR)\bvll.h
    link $(conlibs) $(BUILD_DIR)\bdtread.obj /OUT:$(BUILD_DIR)\bdtread.exe


$(BUILD_DIR)\fdtread.exe:$(BUILD_DIR)\fdtread.obj $(INC_DIR)\bvll.h
    link $(conlibs) $(BUILD_DIR)\fdtread.obj /OUT:$(BUILD_DIR)\fdtread.exe
################################################################

{$(BUILD_DIR)}.obj{$(BUILD_DIR)}.exe:
    $(link) $< $(guilibs)

{$(SRC_DIR)}.c{$(BUILD_DIR)}.obj:
    $(cc) $(cdebug) $(cflags) $(cvarsmt) $< /Fo$*.obj /I$(INC_DIR)

# .cpp.obj:
#   $(CPP) -c -GX -Ox src/$*.cpp

###########################  Implicit Rules #######################

# .cpp.obj:
#     $(CPP) $(CPPFLAGS) -c {$? }

# .cpp.i:
#     $(CPP32) $(CPPFLAGS) -c -Sr -Sd {$? }

# .obj.exe:
#     $(CPP) $(CPPFLAGS) $<

################################################################

clean:
   -@if exist $(BUILD_DIR)\*.obj del $(BUILD_DIR)\*.obj                 >nul
   -@if exist $(BUILD_DIR)\*.pdb del $(BUILD_DIR)\*.pdb                 >nul
   -@if exist $(BUILD_DIR)\*.lib del $(BUILD_DIR)\*.lib                 >nul
   -@if exist $(BUILD_DIR)\*.tds del $(BUILD_DIR)\*.tds                 >nul
   -@if exist $(BUILD_DIR)\*.bak del $(BUILD_DIR)\*.bak                 >nul
   -@if exist $(BUILD_DIR)\$(PCHROOT).* del $(BUILD_DIR)\$(PCHROOT).*   >nul

cleanall: clean
   -@if exist $(BUILD_DIR)\*.exe del $(BUILD_DIR)\*.exe                 >nul
   -@if exist $(BUILD_DIR)\*.dll del $(BUILD_DIR)\*.dll                 >nul

runall: all $(ALLEXES)
    & $?
