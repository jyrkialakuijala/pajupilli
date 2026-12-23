// What a piece tells its instruments, kept from the calibration.
#pragma once
namespace pajupilli {
// In the calibration's threads no piece is being played, whatever is: what is learned there is kept for the next run under the
// binary and the knobs alone (calibrate.cc cachePath), so it may not hear the first piece's style. (Until 2026-12-20 a saxophone
// learned as a jazz piece began, through its jazz mouthpiece, kept those lips in every piece after it.)
inline bool& learningBare() {  // (set in the calibration's threads; a saxophone's wall, its growl and its ear read it too)
  static thread_local bool bare = false;
  return bare;
}
template <class T>
T& bareOr(T& piece) {
  if (!learningBare()) return piece;
  static thread_local T none;
  return none = T();
}
}  // namespace pajupilli
