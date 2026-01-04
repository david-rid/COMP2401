#include <stdio.h>
#include "camera.h"
#include "photo.h"

int main(void) {
    // Create your arrays here. Remember to use correct sizes as defined in camera.h
    // And to handle error states in here, as main() handles the control flow.
    // Main shouldn't have any functions other than the main() function and any test / helper functions only needed inside main.

  unsigned char photo[MAX_PHOTO_SIZE];
  unsigned char packed[PACKED_PHOTO_SIZE];
  unsigned char encoded[ENCODED_PHOTO_SIZE];
  int rows = 0;
  int cols = 0;

  int err = 0;

  // get first photo
  int numC = get_next_photo(photo, &rows, &cols);
  if (numC < 0) { printf("Error encountered, exiting."); return err; }
  while (numC > 0) {
    
    // print photo
    err = print_ascii(photo, rows, cols);
    if (err < 0) { printf("Error encountered, exiting."); return err; }

    // pack bits
    err = pack_bits(packed, photo, rows*cols);
    if (err < 0) { printf("Error encountered, exiting."); return err; }

    // print packed bits
    err = print_packed_bits(packed, rows, cols);
    if (err < 0) { printf("Error encountered, exiting."); return err; }

    // encode bits
    err = rle_encode(encoded, packed, rows, cols);
    if (err < 0) { printf("Error encountered, exiting."); return err; }

    // print encoded bits
    err = print_rle(encoded);
    if (err < 0) { printf("Error encountered, exiting."); return err; }

    // get next photo
    numC = get_next_photo(photo, &rows, &cols);
    if (numC < 0) { printf("Error encountered, exiting."); return err; }
  }

  return 0;
}
