// Benennt das USB-Geraet um. Teensyduino liest diese Datei beim Kompilieren
// und ueberschreibt damit den voreingestellten Namen "Teensy MIDI".
//
// Muss eine .c-Datei sein, keine .ino: Die Deskriptoren werden als C uebersetzt.
// Nach dem Flashen das Kabel einmal abziehen und wieder anstecken, sonst merkt
// sich das Betriebssystem den alten Namen.

#include "usb_names.h"

#define MIDI_NAME      {'T','r','a','u','m','t','o','n','i','u','m'}
#define MIDI_NAME_LEN  11

struct usb_string_descriptor_struct usb_string_product_name = {
  2 + MIDI_NAME_LEN * 2,
  3,
  MIDI_NAME
};
