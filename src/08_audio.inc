#include "08_audio/01_sound_list_and_filters.inc"  // the Sfx list; filter, noise and sine used by all sound code
#include "08_audio/02_foley.inc"  // START-UP: board, body and street one-shots; Wave helpers
#include "08_audio/03_skate_tape.inc"  // START-UP: the 48-bar tape
#include "08_audio/04_speech.inc"  // START-UP and RADIO THREAD: phonemes to speech (Mouth)
#include "08_audio/05_city_noises.inc"  // START-UP: crashes, guns, footsteps, shouts, animals, thunder, job jingles
#include "08_audio/06_engines_horns_sirens.inc"  // AUDIO CALLBACK: vehicles and sirens, live; the ears also read MOTOR
#include "08_audio/07_studio.inc"  // RADIO THREAD: instruments and effects (Studio)
#include "08_audio/08_station_tunes.inc"  // RADIO THREAD: station names; inside struct Band: tunes, talk show
#include "08_audio/09_announcers_and_desk.inc"  // RADIO THREAD: inside struct Band: announcers, mixing desk, clock
#include "08_audio/10_radio_queue.inc"  // RADIO THREAD fills the queue (pump), AUDIO CALLBACK empties it (read)
#include "08_audio/11_mixer.inc"  // AUDIO CALLBACK: Scene hand-over; inside struct Mixer: voices, render, reverb
#include "08_audio/12_live_world_sounds.inc"  // AUDIO CALLBACK: inside struct Mixer: board, city, traffic, radio, one-shots
#include "08_audio/13_sound_diary_and_output.inc"  // MAIN THREAD: play/at, start-up workers, Core Audio; cb is the callback
#include "08_audio/14_ears.inc"  // MAIN THREAD: works out from the Snap what the camera hears
