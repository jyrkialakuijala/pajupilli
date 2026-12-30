// What build/midifile_stream.cc (stream.py: src/midifile.cc, rendering for a page) tells of the song as it plays it.
#pragma once
void baroqueNote(double t, int channel, int key, int velocity, double beat);  // every note as it will be played, its end with velocity 0 (s; quarters)
void baroqueReady(double seconds);                                            // the plans and the players are ready; how long the sound is at most
void baroquePart(int channel, const float* left, const float* right, float gain, float gainStep, int frames);  // a part's next sound, 48 kHz, its fader's
                                                                                                             // gain gain + gainStep (i + 1)
void baroqueBlock(int frames);                                                // every part has been told its sound of these frames
