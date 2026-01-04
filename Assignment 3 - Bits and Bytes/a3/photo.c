#include <stdio.h>
#include "camera.h"
#include "photo.h"

/* Your code for the function implementations in photo.h should be place here.*/

/*
 * Function: print_ascii
 * ---------------------
 * Prints the given photo as ASCII art using '*' for black pixels (1)
 * and '.' for white pixels (0). Also handles invalid photo sizes.
 *
 * photo[]: array holding photo bits as characters '0' or '1'
 * rows: number of rows in the photo
 * cols: number of columns in the photo
 *
 * returns: ERR_OK if successful, or an error code if invalid
 */
int print_ascii(const unsigned char photo[], int rows, int cols) {
  // error check
  if (rows <= 0 || cols <= 0) { return ERR_INVALID_PHOTO_SIZE; }
  int idx = 0;
  for (int i = 0; i < rows; i++) {
    for (int j = 0; j < cols; j++) {
      if (photo[i] != '0' && photo[i] != '1') { return ERR_UNKNOWN_CHARACTER; }
      printf("%c", (photo[idx] == '1') ? '*' : '.');
      idx++;
    }
    printf("\n");
  }
  return ERR_OK;
}

/*
 * Function: pack_bits
 * -------------------
 * Packs the 1s and 0s from the photo array into bytes. Each bit is stored
 * MSB first in each byte. Used to compress the photo data.
 *
 * packed[]: output array for packed bits
 * photo[]: input photo array of '0' and '1'
 * num_chars: number of characters in the photo
 *
 * returns: number of bytes written to packed[], or an error code if invalid
 */
int pack_bits(unsigned char packed[], const unsigned char photo[], int num_chars) {

  // check for invalid size
  if (num_chars <= 0 || num_chars > MAX_PHOTO_SIZE) { return ERR_INVALID_PHOTO_SIZE; }
  
  int bytes_to_write = (num_chars + 7) / 8;
  unsigned char byte = 0b00000000;
  int idx = 0;

  for (int i = 0; i < bytes_to_write; i++) {
    byte = 0b00000000;
    for (int j = 7; j >= 0; j--) {
      
      if (idx >= num_chars) { break; } // no more input bits
      
      if (photo[idx] == '1') {
	byte = byte | (1 << j);
      } else if (photo[idx] != '0') {
	// it isnt a 1 or a 0, there is a problem
	return ERR_UNKNOWN_CHARACTER;
      }

      // if we reached this point photo[idx] must be '0' or '1'
      // but we already took care of the case when photo[idx] is '1'
      // and if it was not, that bit in byte is already 0
      // so we just leave it as is and look at the next char in photo[]
      idx++;
    }
    packed[i] = byte;
  }

  return bytes_to_write;
}

/*
 * Function: print_packed_bits
 * ---------------------------
 * Prints out the packed bits from the given array using '+' for 1s
 * and '-' for 0s. Breaks lines according to the number of columns.
 *
 * packed[]: array of packed bits
 * rows: number of rows in the image
 * cols: number of columns per row
 *
 * returns: ERR_OK after printing all bits
 */
int print_packed_bits(const unsigned char photo[], int rows, int cols) {

  int total_bits = (rows * cols);
  int bits_printed = 0;
  unsigned char byte = 0b00000000;
  
  for (int i = 0; i < (total_bits + 7)/8; i++) {
    byte = photo[i];
    for (int j = 7; j >= 0; j--) {
      
      int bit = (byte >> j) & 1; // get 1/0
      printf("%c", bit ? '+' : '-');

      bits_printed++;

      // if we reached end of row go to a new one
      if (bits_printed % cols == 0) {
	printf("\n");
      }

      // if we printed all bit s stop early
      if (bits_printed >= total_bits) {
	return ERR_OK;
      }
    }
  }

  return ERR_OK;
}

/*
 * Function: rle_encode
 * --------------------
 * Encodes the packed bits using run-length encoding (RLE). Starts with black (1)
 * runs and alternates between black and white. Adds row and column info at start.
 *
 * encoded[]: output array for encoded data
 * packed[]: input packed bit array
 * rows: number of rows
 * cols: number of columns
 *
 * returns: number of bytes in encoded data, or an error code if invalid
 */
int rle_encode(unsigned char encoded_result[], const unsigned char packed[], int rows, int cols) {

  // error chec ks
  if (rows <= 0 || rows > 255 || cols <= 0 || cols > 255) { return ERR_INVALID_PHOTO_SIZE; }

  int total_bits = (rows * cols);
  int i = 0;
  int j = 2;
  int count = 0;
  int want = 1; // what we want next

  // set first 2 bytes to rows and cols
  encoded_result[0] = (unsigned char)rows;
  encoded_result[1] = (unsigned char)cols;

  // loop through all the bits
  while (i < total_bits) {
    // find next bit
    int bit = (packed[i/8] >> (7 - (i%8))) & 1;

    if (bit == want) {
      count++;
      // account for values higher than the limit
      if (count == 256) {
	if (j + 2>= ENCODED_PHOTO_SIZE) { return ERR_INVALID_PHOTO_SIZE; }
	encoded_result[j] = 255;
	j++;
	encoded_result[j] = 0;
	j++;
	count = 1;
      }
    } else {
      encoded_result[j] = (unsigned char)count;
      j++;
      count = 1;
      want ^= 1; // switch between 1s and 0s
    }
    i++;
  }

  // fliush final run
  encoded_result[j] = (unsigned char)count;
  j++;
  
  return j; // total bytes written returned
}

/*
 * Function: print_rle
 * -------------------
 * Prints an image using RLE data. Interprets the first two bytes as
 * rows and cols, then reconstructs the pattern of '#' for 1s and ' '
 * for 0s.
 *
 * encoded[]: RLE encoded array to print
 *
 * returns: nothing (void)
 */
int print_rle(const unsigned char rle[]) {
  
    int rows = rle[0];
    int cols = rle[1];
    int total_bits = rows * cols;
    int bit = 1;           // start with 1-bits
    int printed = 0;

    // print  each run
    for (int i = 2; printed < total_bits; i++) {
      
        int count = rle[i];
	
        for (int j = 0; j < count && printed < total_bits; j++) {
	  
            printf("%c", bit ? '#' : ' ');
            printed++;

            if (printed % cols == 0) { printf("\n"); }
        }
	
        bit ^= 1;  // alternate between 1s and 0s
    }

    return 0;
}
