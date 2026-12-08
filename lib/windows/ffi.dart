// this one is not a window, its a connection bridge from the libsudoku.so (which conains compiled
// logic_solver.cpp and generator.cpp) to flutter window.
import "dart:ffi";
import "dart:io";

typedef solverNative = Void Function(Pointer<Int32> grid);
typedef solverDart = void Function(Pointer<Int32> grid);

typedef genNative = Int32 Function(Int32 diff, Pointer<Int32> grid);
typedef genDart = int Function(int diff, Pointer<Int32> grid);

class Sudokuffi {
  Sudokuffi._() : _lib = _openLibrary();
  static final Sudokuffi inst = Sudokuffi._();
  final DynamicLibrary _lib;
  late final solverDart solve = _lib.lookupFunction<solverNative, solverDart>(
    'main_solver',
  );
  late final genDart gen = _lib.lookupFunction<genNative, genDart>(
    'main_reader',
  );
  static DynamicLibrary _openLibrary() {
    if (Platform.isLinux) {
      return DynamicLibrary.open('lib/logic/build/libsudoku.so');
    }
    throw UnsupportedError('platform not supported yet :wilted_rose_emoji');
  }
}
