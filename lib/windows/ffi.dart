// this one is not a window, its a connection bridge from the libsudoku.so (which conains compiled
// logic_solver.cpp and generator.cpp) to flutter window.
import "dart:ffi";
import "dart:io";

import 'package:ffi/ffi.dart';

typedef SolverNative = Void Function(Pointer<Int32> grid);
typedef SolverDart = void Function(Pointer<Int32> grid);

typedef GenNative = Int32 Function(Int32 diff, Pointer<Int32> grid);
typedef GenDart = int Function(int diff, Pointer<Int32> grid);

typedef OcrNative = Int32 Function(Pointer<Utf8> imgPath, Pointer<Int32> grid);
typedef OcrDart = int Function(Pointer<Utf8> imgPath, Pointer<Int32> grid);

class Sudokuffi {
  Sudokuffi._() : _lib = _openLibrary();
  static final Sudokuffi inst = Sudokuffi._();
  final DynamicLibrary _lib;
  late final SolverDart solve = _lib.lookupFunction<SolverNative, SolverDart>(
    'main_solver',
  );
  late final GenDart gen = _lib.lookupFunction<GenNative, GenDart>(
    'main_reader',
  );
  late final OcrDart ocr = _lib.lookupFunction<OcrNative, OcrDart>('main_ocr');
  static DynamicLibrary _openLibrary() {
    if (Platform.isLinux) {
      return DynamicLibrary.open('lib/logic/build/libsudoku.so');
    }
    throw UnsupportedError('platform not supported yet :wilted_rose_emoji');
  }
}
